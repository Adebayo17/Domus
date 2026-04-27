#include "UIManager.h"
#include "managers/EEPROMManager/EEPROMManager.h"

// ---------------------------------------------------------------------------
// Keypad layout
// ---------------------------------------------------------------------------
static const byte KB_ROWS = 4;
static const byte KB_COLS = 4;
static char _keys[KB_ROWS][KB_COLS] = {
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}
};
static uint8_t _kbRowPins[KB_ROWS] = {HMI_KB_R1,HMI_KB_R2,HMI_KB_R3,HMI_KB_R4};
static uint8_t _kbColPins[KB_COLS] = {HMI_KB_C1,HMI_KB_C2,HMI_KB_C3,HMI_KB_C4};


// ---------------------------------------------------------------------------
// Field structure for FieldEditor
// ---------------------------------------------------------------------------
const Field UIManager::_timeFields[6] = {
    {"Heure   (00-23)", 2,    0,   23},
    {"Minutes (00-59)", 2,    0,   59},
    {"Secondes(00-59)", 2,    0,   59},
    {"Jour    (01-31)", 2,    1,   31},
    {"Mois    (01-12)", 2,    1,   12},
    {"Annee   (2024+)", 4, 2024, 2099},
};

const Field UIManager::_schedFields[4] = {
    {"Jour 1=Lun 7=Dim", 1,  1,   7},
    {"Heure   (00-23)",  2,  0,  23},
    {"Minutes (00-59)",  2,  0,  59},
    {"Temp    (05-30)",  2,  5,  30},
};

// ---------------------------------------------------------------------------
// Singleton
// ---------------------------------------------------------------------------
UIManager* UIManager::_instance = nullptr;

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
UIManager::UIManager(TimeManager*     tm,
                     ClimateManager*  cm,
                     SecurityManager* sm,
                     DoorManager*     dm,
                     Room**           rooms,
                     uint8_t          roomCount)
    : _display(HMI_OLED_WIDTH, HMI_OLED_HEIGHT, &Wire, -1)
    , _keypad(nullptr)
    , _time(tm)
    , _climate(cm)
    , _security(sm)
    , _door(dm)
    , _rooms(rooms)
    , _roomCount(roomCount)
    , _state(UIState::IDLE)
    , _stateAfterPin(UIState::IDLE)
    , _activeRoomIdx(0)
    , _lastActivity(0)
    , _lastIdleDraw(0)
    , _pin("1234")   // default PIN — overridable from settings
{
    _instance = this;
    _keypad   = new Keypad(makeKeymap(_keys),
                           _kbRowPins, _kbColPins, KB_ROWS, KB_COLS);
}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------
void UIManager::init() {
    if (!_display.begin(SSD1306_SWITCHCAPVCC, HMI_OLED_ADDR)) {
        #ifdef ARDUINO
            Serial.println(F("[UI] OLED not found"));
        #else
            //std::cerr << "[UI] OLED not found" << std::endl;
            printf("[UI] OLED not found\n");
        #endif
        for(;;);
    }
    _display.clearDisplay();
    _display.display();
    _engine.setDisplay(&_display);
    _resetActivity();

    char pinBuf[PIN_MAX_LENGTH + 1];
    EEPROMManager::loadPin(pinBuf, sizeof(pinBuf));
    _pin = PinEntry(pinBuf);  // Reload with persistent PIN
}

// ---------------------------------------------------------------------------
// update() — call every loop()
// ---------------------------------------------------------------------------
void UIManager::update() {
    char key = _keypad->getKey();
    if (key) {
        _resetActivity();
        _handleKey(key);
    }

    // Timeout → screensaver
    if (_state != UIState::IDLE && _isTimedOut()) {
        _goTo(UIState::IDLE);
    }

    // Refresh display
    if (_state == UIState::IDLE) {
        if ((millis() - _lastIdleDraw) >= 1000UL) {
            _drawIdle();
            _lastIdleDraw = millis();
        }
    } else if (_state == UIState::PIN_ENTRY) {
        _drawPin();
        _display.display();
    } else if (_state == UIState::RGB) {
        _drawRgb();
        _display.display();
    } else if (_state == UIState::CLIMATE) {
        _drawClimate();
        _display.display();
    } else if (_state == UIState::SETTINGS) {
        _drawSettings();
        _display.display();
    } else if (_state == UIState::STATE_DOOR) {
        _door->update();
        _drawDoor();
        _display.display();
        // Auto-back to menu when door is closed automatically
        if (!_door->isOpen())
        {
            _goTo(UIState::MAIN_MENU);
        } 
    } else if (_state == UIState::EDIT_DATETIME) {
        _drawFieldEditor("Regler heure/date");
        _display.display();
    } else if (_state == UIState::SCHEDULE_LIST) {
        _drawScheduleList();
        _display.display();
    } else if (_state == UIState::SCHEDULE_ADD) {
        _drawFieldEditor("Nouveau slot");
        _display.display();
    } else {
        // MAIN_MENU / ROOM — drawn by MenuEngine
        _engine.draw();
        _display.display();
    }
}

// ---------------------------------------------------------------------------
// Key dispatch
// ---------------------------------------------------------------------------
void UIManager::_handleKey(char key) {
    switch (_state) {
        case UIState::IDLE:             _handleIdle(key);           break;
        case UIState::MAIN_MENU:
        case UIState::ROOM:             _handleMenu(key);           break;
        case UIState::RGB:              _handleRgb(key);            break;
        case UIState::CLIMATE:          _handleClimate(key);        break;
        case UIState::SETTINGS:         _handleSettings(key);       break;
        case UIState::PIN_ENTRY:        _handlePin(key);            break;
        case UIState::STATE_DOOR:       _handleDoor(key);           break;
        case UIState::EDIT_DATETIME:    _handleEditDatetime(key);   break;
        case UIState::SCHEDULE_LIST:    _handleScheduleList(key);   break;
        case UIState::SCHEDULE_ADD:     _handleScheduleAdd(key);    break;
        default: break;
    }
}

void UIManager::_handleIdle(char key) {
    if (key == '*') { _goTo(UIState::MAIN_MENU); }
}

void UIManager::_handleMenu(char key) {
    if      (key == 'A') _engine.onUp();
    else if (key == 'B') _engine.onDown();
    else if (key == '#') _engine.onConfirm();
    else if (key == '*') _engine.onBack();
    else if (key >= '1' && key <= '9') {
        // Direct shortcut
        uint8_t idx = key - '1';
        if (idx < _engine.itemCount()) {
            while (_engine.cursor() < idx) _engine.onDown();
            while (_engine.cursor() > idx) _engine.onUp();
            _engine.onConfirm();
        }
    }
}

void UIManager::_handleRgb(char key) {
    Room* r = _rooms[_activeRoomIdx];
    uint8_t red = 0, green = 0, blue = 0;
    if (r->getLight()) r->getLight()->getColor(red, green, blue);

    switch (key) {
        case '1': red   = (red + 51) % 256;   r->setLightColor(red, green, blue); break;        // other : red = min(255, red + 51);
        case '2': green = (green + 51) % 256; r->setLightColor(red, green, blue); break;
        case '3': blue  = (blue  + 51) % 256; r->setLightColor(red, green, blue); break;
        case '4': red=255; green=255; blue=0;   r->setLightColor(red, green, blue); break; // warm white
        case '5': red=255; green=255; blue=255; r->setLightColor(red, green, blue); break; // full white
        case '6': r->lightToggle(); break;
        case '*': _goTo(UIState::ROOM); break;
        default: break;
    }
}

void UIManager::_handleClimate(char key) {
    if      (key == 'A') {
        _climate->setTargetTemp(_climate->getTargetTemp() + 0.5f); 
        EEPROMManager::saveTargetTemp(_climate->getTargetTemp());
    }
    else if (key == 'B') {
        _climate->setTargetTemp(_climate->getTargetTemp() - 0.5f); 
        EEPROMManager::saveTargetTemp(_climate->getTargetTemp());
    }
    else if (key == '1') _climate->setHeaterOverride(!_climate->getHeaterOverride());
    else if (key == '2') _climate->setVmcOverride(!_climate->getVmcOverride());
    else if (key == '*') _goTo(UIState::MAIN_MENU);
}

void UIManager::_handleSettings(char key) {
    if      (key == '1') { _goTo(UIState::EDIT_DATETIME); }
    else if (key == '2') { _goTo(UIState::SCHEDULE_LIST); }
    else if (key == '*') { _goTo(UIState::MAIN_MENU); }
}

void UIManager::_handlePin(char key) {
    PinResult res = _pin.feed(key);
    if (res == PinResult::CORRECT) {
        _goTo(_stateAfterPin);
    } else if (res == PinResult::WRONG || res == PinResult::CANCELLED) {
        _goTo(UIState::MAIN_MENU);
    }
}

void UIManager::_handleDoor(char key) {
    if (key == '*' || key == '#') {
        _door->close();             // Manual closing
        _goTo(UIState::MAIN_MENU);
    }
}

void UIManager::_handleEditDatetime(char key) {
    FieldEditorResult r = _fieldEditor.feed(key);
    if (r == FieldEditorResult::CONFIRMED) {
        _time->setDateTime(
            _fieldEditor.getValue(5),   // year
            _fieldEditor.getValue(4),   // month
            _fieldEditor.getValue(3),   // day
            _fieldEditor.getValue(0),   // hour
            _fieldEditor.getValue(1),   // minute
            _fieldEditor.getValue(2)    // second
        );
        _goTo(UIState::SETTINGS);
    } else if (r == FieldEditorResult::CANCELLED) {
        _goTo(UIState::SETTINGS);
    }
}

void UIManager::_handleScheduleList(char key) {
    if      (key == 'A') { _goTo(UIState::SCHEDULE_ADD); }
    else if (key == 'D') {
        // Supprimer dernier slot actif
        Schedule& s = _climate->getSchedule();
        for (int8_t i = SCHEDULE_MAX_SLOTS - 1; i >= 0; i--) {
            if (s.getSlot(i).active) { s.removeSlot(i); break; }
        }
    }
    else if (key == '*') { _goTo(UIState::SETTINGS); }
}

void UIManager::_handleScheduleAdd(char key) {
    FieldEditorResult r = _fieldEditor.feed(key);
    if (r == FieldEditorResult::CONFIRMED) {
        // DOW: 1=Lun→DAY_MON ... 7=Dim→DAY_SUN
        // RTClib: 0=Sun,1=Mon... notre bitmask: DAY_MON=0x01...DAY_SUN=0x40
        static const uint8_t dowMap[8] = {
            0, DAY_MON, DAY_TUE, DAY_WED,
            DAY_THU, DAY_FRI, DAY_SAT, DAY_SUN
        };
        uint8_t dowIdx = _fieldEditor.getValue(0);
        if (dowIdx > 7) dowIdx = 7;
        uint8_t dayMask = dowMap[dowIdx];

        _climate->getSchedule().addSlot(
            _fieldEditor.getValue(1),          // hour
            _fieldEditor.getValue(2),          // minute
            static_cast<float>(_fieldEditor.getValue(3)), // temp
            dayMask
        );
        EEPROMManager::saveSchedule(
            _climate->getSchedule(),
            nullptr     // dayMasks = nullptr → tous sauvés avec DAY_ALL
                        // amélioration future : exposer dayMasks dans Schedule
        );
        _goTo(UIState::SCHEDULE_LIST);
    } else if (r == FieldEditorResult::CANCELLED) {
        _goTo(UIState::SCHEDULE_LIST);
    }
}


// ---------------------------------------------------------------------------
// Screen renderers
// ---------------------------------------------------------------------------
void UIManager::_drawIdle() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);

    char buf[12];

    // Time — large
    _display.setTextSize(2);
    _time->getTimeString(buf, sizeof(buf));
    uint8_t tw = strlen(buf) * 12;
    _display.setCursor((128 - tw) / 2, 0);
    _display.print(buf);

    // Date — small
    _display.setTextSize(1);
    _time->getDateString(buf, sizeof(buf));
    tw = strlen(buf) * 6;
    _display.setCursor((128 - tw) / 2, 20);
    _display.print(buf);

    // Temp / humidity
    _display.setCursor(0, 34);
    _display.print(F("T:"));
    _display.print(_climate->getTemperature(), 1);
    _display.print(F("C  H:"));
    _display.print(_climate->getHumidity(), 0);
    _display.print(F("%"));

    // Hint
    _display.setCursor(20, 56);
    _display.print(F("* pour menu"));

    _display.display();
    _lastIdleDraw = millis();
}

void UIManager::_drawPin() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);

    _display.setCursor(28, 5);
    _display.print(F("Code PIN requis"));
    _display.drawFastHLine(0, 16, 128, SSD1306_WHITE);

    // Masked dots
    uint8_t n = _pin.digitCount();
    for (uint8_t i = 0; i < PIN_MAX_LENGTH; i++) {
        uint8_t x = 40 + i * 14;
        if (i < n) _display.fillCircle(x, 38, 4, SSD1306_WHITE);
        else       _display.drawCircle(x, 38, 4, SSD1306_WHITE);
    }

    _display.setCursor(18, 54);
    _display.print(F("* annuler  # valider"));
}

void UIManager::_drawRgb() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);

    Room* r = _rooms[_activeRoomIdx];
    uint8_t red = 0, green = 0, blue = 0;
    if (r->getLight()) r->getLight()->getColor(red, green, blue);

    _display.setCursor(0, 0);
    _display.print(F("RGB - ")); _display.print(r->getName());
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    _display.setCursor(0, 14);
    _display.print(F("1:R+ 2:G+ 3:B+"));
    _display.setCursor(0, 24);
    _display.print(F("4:Chaud 5:Blanc 6:On/Off"));
    _display.setCursor(0, 36);
    _display.print(F("R:")); _display.print(red);
    _display.print(F(" G:")); _display.print(green);
    _display.print(F(" B:")); _display.print(blue);
    _display.setCursor(0, 48);
    _display.print(r->isLightOn() ? F("Etat: ON") : F("Etat: OFF"));
    _display.setCursor(0, 58);
    _display.print(F("* retour"));
}

void UIManager::_drawClimate() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);

    _display.setCursor(0, 0); _display.print(F("Climat"));
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    _display.setCursor(0, 14);
    _display.print(F("T:"));
    _display.print(_climate->getTemperature(), 1);
    _display.print(F("C  Cible:"));
    _display.print(_climate->getTargetTemp(), 1);
    _display.print(F("C"));

    _display.setCursor(0, 26);
    _display.print(F("H:"));
    _display.print(_climate->getHumidity(), 0);
    _display.print(F("%"));

    _display.setCursor(0, 38);
    _display.print(F("A/B: temp +/-"));
    _display.setCursor(0, 48);
    _display.print(F("1:Chauf "));
    _display.print(_climate->getHeaterOverride() ? F("[FORCE]") : F("[AUTO] "));
    _display.setCursor(0, 58);
    _display.print(F("2:VMC   "));
    _display.print(_climate->getVmcOverride() ? F("[FORCE]") : F("[AUTO] "));
}

void UIManager::_drawSettings() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.setCursor(0, 0); _display.print(F("Reglages"));
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    _display.setCursor(0, 14); _display.print(F("1. Regler heure/date"));
    _display.setCursor(0, 26); _display.print(F("2. Plages horaires"));
    _display.setCursor(0, 56); _display.print(F("* retour"));
}

void UIManager::_drawDoor() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);

    _display.setCursor(30, 0);
    _display.print(F("Porte"));
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (_door->isOpen()) {
        _display.setTextSize(2);
        _display.setCursor(20, 18);
        _display.print(F("OUVERTE"));

        // Compte à rebours
        _display.setTextSize(1);
        unsigned long rem = _door->remainingMs() / 1000UL + 1;
        _display.setCursor(10, 42);
        _display.print(F("Fermeture dans "));
        _display.print(rem);
        _display.print(F("s"));
    } else {
        _display.setTextSize(2);
        _display.setCursor(16, 18);
        _display.print(F("FERMEE"));
    }

    _display.setTextSize(1);
    _display.setCursor(0, 56);
    _display.print(F("* ou # pour fermer"));
}

void UIManager::_drawScheduleList() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.setCursor(0, 0); _display.print(F("Plages horaires"));
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    Schedule& s = _climate->getSchedule();
    uint8_t n = 0;
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS && n < 4; i++) {
        TimeSlot slot = s.getSlot(i);
        if (!slot.active) continue;
        char buf[22];
        snprintf(buf, sizeof(buf), "%d. %02d:%02d → %d°C",
                 n + 1,
                 slot.startHour,
                 slot.startMinute,
                 (int)slot.targetTemp);
        _display.setCursor(0, 14 + n * 10);
        _display.print(buf);
        n++;
    }
    if (n == 0) {
        _display.setCursor(0, 24);
        _display.print(F("Aucun slot"));
    }
    _display.setCursor(0, 56);
    _display.print(F("A:ajouter D:suppr *:ret"));
}

void UIManager::_drawFieldEditor(const char* title) {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.setCursor(0, 0); _display.print(title);
    _display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    uint8_t fi = _fieldEditor.currentField();
    // Field label
    // Note: Field::label is a const char* stored in PROGMEM-friendly way
    _display.setCursor(0, 14);
    _display.print(_fieldEditor.currentField() < FIELDEDITOR_MAX_FIELDS
                   ? "Saisir :" : "");

    // Show current partial value with cursor
    _display.setCursor(0, 26);
    char buf[12];
    snprintf(buf, sizeof(buf), "> %u_", _fieldEditor.currentPartialValue());
    _display.print(buf);

    // Progress: field N of M
    _display.setCursor(0, 42);
    _display.print(F("Champ "));
    _display.print(fi + 1);
    _display.print(F("/"));
    _display.print(_fieldEditor.currentField() < FIELDEDITOR_MAX_FIELDS
                   ? FIELDEDITOR_MAX_FIELDS : fi + 1);

    _display.setCursor(0, 56);
    _display.print(F("# retour  * annuler"));
}

// ---------------------------------------------------------------------------
// Menu builders
// ---------------------------------------------------------------------------
void UIManager::_loadMainMenu() {
    static MenuItem items[MENU_MAX_ITEMS];
    uint8_t n = 0;

    // One entry per room
    static void (*roomCbs[])() = { _cbRoom0, _cbRoom1 };
    for (uint8_t i = 0; i < _roomCount && n < MENU_MAX_ITEMS - 2; i++) {
        items[n++] = { _rooms[i]->getName(), roomCbs[i], nullptr };
    }
    items[n++] = { "Climat",        _cbClimate,  nullptr };
    items[n++] = { "Reglages",      _cbSettings, nullptr };
    items[n++] = { "Ouvrir porte",  _cbDoorOpen, nullptr };

    _engine.load("-- DOMUS --", items, n, nullptr);
}

void UIManager::_loadRoomMenu(uint8_t idx) {
    static MenuItem items[MENU_MAX_ITEMS];
    uint8_t n = 0;
    Room* r = _rooms[idx];

    items[n++] = { "Lumiere",      _cbLightToggle, _getLightState };
    if (r->getLight() && r->getLight()->getType() == LightType::RGB)
        items[n++] = { "Couleur RGB",  _cbRgb,         nullptr };
    if (r->hasShutter()) {
        items[n++] = { "Volet ouvrir", _cbShutterOpen,  _getShutterState };
        items[n++] = { "Volet fermer", _cbShutterClose, nullptr };
    }
    items[n++] = { "< Retour",    _cbBack,         nullptr };

    _engine.load(r->getName(), items, n, _cbBack);
}

void UIManager::_loadClimateMenu() {
    // Climate uses custom draw — just switch state
    _goTo(UIState::CLIMATE);
}

void UIManager::_loadSettingsMenu() {
    _requirePin(UIState::SETTINGS);
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
void UIManager::_goTo(UIState s) {
    _state = s;
    switch (s) {
        case UIState::MAIN_MENU:        _loadMainMenu();                    break;
        case UIState::ROOM:             _loadRoomMenu(_activeRoomIdx);      break;
        case UIState::PIN_ENTRY:        _pin.reset();                       break;
        case UIState::STATE_DOOR:       _door->open();                      break;
        case UIState::EDIT_DATETIME:    _fieldEditor.load(_timeFields, 6);  break;
        case UIState::SCHEDULE_ADD:     _fieldEditor.load(_schedFields, 4); break;
        case UIState::SCHEDULE_LIST:    /* reset cursor */                  break;
        default: break;
    }
}

void UIManager::_requirePin(UIState target) {
    _stateAfterPin = target;
    _goTo(UIState::PIN_ENTRY);
}

void UIManager::_resetActivity() { _lastActivity = millis(); }

bool UIManager::_isTimedOut() const {
    return (millis() - _lastActivity) >= SCREEN_TIMEOUT_MS;
}

// ---------------------------------------------------------------------------
// Static callbacks
// ---------------------------------------------------------------------------
void UIManager::_cbRoom0()       
{
    _instance->_activeRoomIdx=0; 
    _instance->_goTo(UIState::ROOM); 
}

void UIManager::_cbRoom1()       
{ 
    _instance->_activeRoomIdx=1; 
    _instance->_goTo(UIState::ROOM); 
}

void UIManager::_cbClimate()     
{ 
    _instance->_goTo(UIState::CLIMATE); 
}
void UIManager::_cbSettings()    
{ 
    _instance->_loadSettingsMenu(); 
}
void UIManager::_cbLightToggle() 
{ 
    _instance->_rooms[_instance->_activeRoomIdx]->lightToggle(); 
}

void UIManager::_cbShutterOpen() 
{ 
    _instance->_rooms[_instance->_activeRoomIdx]->shutterOpen();
}

void UIManager::_cbShutterClose()
{ 
    _instance->_rooms[_instance->_activeRoomIdx]->shutterClose(); 
}
void UIManager::_cbRgb()         
{ 
    _instance->_goTo(UIState::RGB); 
}

void UIManager::_cbTempUp()      
{ 
    _instance->_climate->setTargetTemp(_instance->_climate->getTargetTemp()+0.5f); 
}

void UIManager::_cbTempDown()    
{ 
    _instance->_climate->setTargetTemp(_instance->_climate->getTargetTemp()-0.5f); 
}
void UIManager::_cbVmcToggle()   
{ 
    _instance->_climate->setVmcOverride(!_instance->_climate->getVmcOverride()); 
}
void UIManager::_cbHeaterToggle()
{ 
    _instance->_climate->setHeaterOverride(!_instance->_climate->getHeaterOverride()); 
}

void UIManager::_cbDoorOpen()    
{
    _instance->_stateAfterPin = UIState::STATE_DOOR;
    _instance->_goTo(UIState::PIN_ENTRY);
}

void UIManager::_cbBell()        
{ 
    _instance->_security->play(MelodyId::DOORBELL); 
}
void UIManager::_cbBack()        
{ 
    _instance->_goTo(UIState::MAIN_MENU); 
}

// State getters
bool UIManager::_getLightState()   { return _instance->_rooms[_instance->_activeRoomIdx]->isLightOn(); }
bool UIManager::_getShutterState() {
    auto s = _instance->_rooms[_instance->_activeRoomIdx]->getShutterState();
    return s == ShutterState::SHUTTER_OPEN;
}
bool UIManager::_getVmcState()     { return _instance->_climate->isVmcOn(); }
bool UIManager::_getHeaterState()  { return _instance->_climate->isHeaterOn(); }