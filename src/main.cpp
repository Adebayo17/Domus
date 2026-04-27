#ifdef ARDUINO

#include <Arduino.h>
#include "Config.h"

#include "drivers/Light/Light.h"
#include "drivers/Shutter/Shutter.h"
#include "drivers/Button/Button.h"
#include "core/Room/Room.h"
#include "core/Room/Room.h"
#include "managers/ClimateManager/ClimateManager.h"
#include "managers/SecurityManager/SecurityManager.h"
#include "managers/TimeManager/TimeManager.h"
#include "managers/DoorManager/DoorManager.h"
#include "managers/EEPROMManager/EEPROMManager.h"
#include "ui/UIManager/UIManager.h"


// ---------------------------------------------------------------------------
// ISR flag — doorbell on INT4 (pin 2) 
// volatile : modified in ISR, read in loop — prevents compiler optimizations that could break this
// ---------------------------------------------------------------------------
static volatile bool doRing = false;
 
void ISR_doorbell() {
    doRing = true;
}


// ---------------------------------------------------------------------------
// Drivers — Salon
// ---------------------------------------------------------------------------
Light   livingLight(LIVING_LED_R, LIVING_LED_G, LIVING_LED_B);
Shutter livingShutter(LIVING_SHUTTER_IN1, LIVING_SHUTTER_IN2,
                      LIVING_SHUTTER_IN3, LIVING_SHUTTER_IN4);
Button  livingBtnLight(LIVING_BTN_LIGHT);
Button  livingBtnOpen (LIVING_BTN_OPEN);
Button  livingBtnClose(LIVING_BTN_CLOSE);


// ---------------------------------------------------------------------------
// Drivers — Chambre
// ---------------------------------------------------------------------------
Light   bedroomLight(BEDROOM_LED_R, BEDROOM_LED_G, BEDROOM_LED_B);
Shutter bedroomShutter(BEDROOM_SHUTTER_IN1, BEDROOM_SHUTTER_IN2,
                       BEDROOM_SHUTTER_IN3, BEDROOM_SHUTTER_IN4);
Button  bedroomBtnLight(BEDROOM_BTN_LIGHT);
Button  bedroomBtnOpen (BEDROOM_BTN_OPEN);
Button  bedroomBtnClose(BEDROOM_BTN_CLOSE);


// ---------------------------------------------------------------------------
// Room instances
// ---------------------------------------------------------------------------
 
Room livingRoom("Salon",
                &livingLight, &livingShutter,
                &livingBtnLight, &livingBtnOpen, &livingBtnClose);
 
Room bedroom("Chambre",
             &bedroomLight, &bedroomShutter,
             &bedroomBtnLight, &bedroomBtnOpen, &bedroomBtnClose);


// Pointer table — passed to UIManager for dynamic navigation
Room* rooms[] = { &livingRoom, &bedroom };
static constexpr uint8_t ROOM_COUNT = sizeof(rooms) / sizeof(rooms[0]);

// ---------------------------------------------------------------------------
// Managers
// ---------------------------------------------------------------------------
TimeManager     timeManager;
 
ClimateManager  climateManager(CLIMATE_DHT_PIN,
                               CLIMATE_HEAT_PIN,
                               CLIMATE_VMC_ENA,
                               CLIMATE_VMC_IN1,
                               CLIMATE_VMC_IN2);
 
SecurityManager securityManager(SECURITY_BUZZER);
 
DoorManager     doorManager(SECURITY_SERVO);

UIManager       uiManager(&timeManager,
                          &climateManager,
                          &securityManager,
                          &doorManager,
                          rooms,
                          ROOM_COUNT);


// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
 
void setup() 
{
    Serial.begin(115200);
    Serial.println(F("=== Domus v1.0 ==="));
 
    // Rooms (Light + Shutter + Buttons)
    Serial.println(F("[setup] Rooms..."));
    livingRoom.init();
    bedroom.init();
 
    // Managers
    Serial.println(F("[setup] TimeManager..."));
    timeManager.init();
 
    Serial.println(F("[setup] ClimateManager..."));
    climateManager.init();
 
    Serial.println(F("[setup] SecurityManager..."));
    securityManager.init();

    doorManager.init();

    // EEPROM — charger ou initialiser les préférences
    Serial.println(F("[setup] EEPROM..."));
    if (!EEPROMManager::isInitialized()) {
        Serial.println(F("[EEPROM] Premier démarrage — init defaults"));
        EEPROMManager::initDefaults("1234", HEATER_DEFAULT_TEMP);
    } else {
        Serial.println(F("[EEPROM] Chargement des préférences"));

        // Load target temperature
        float savedTemp = EEPROMManager::loadTargetTemp();
        climateManager.setTargetTemp(savedTemp);

        // Load schedule (replaces hardcoded slots)
        EEPROMManager::loadSchedule(climateManager.getSchedule());
    }
 
    // ISR doorbell — INT4, falling edge (active LOW)
    pinMode(SECURITY_BTN_BELL, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(SECURITY_BTN_BELL),
                    ISR_doorbell, FALLING);
 
    // UI last — OLED needs all managers ready
    Serial.println(F("[setup] UIManager..."));
    uiManager.init();
 
    Serial.println(F("[setup] Ready."));
}


// ---------------------------------------------------------------------------
// Loop — golden rule: NO delay() here
// ---------------------------------------------------------------------------
 
void loop() 
{
    // 1. Rooms — buttons + shutter motors
    livingRoom.update();
    bedroom.update();
 
    // 2. Climate — DHT11 read + heater + VMC (non-blocking, 2s interval)
    climateManager.update(
        timeManager.getHour(),
        timeManager.getMinute(),
        timeManager.getDayOfWeek()
    );
 
    // 3. Security — melody playback state machine
    securityManager.update();
 
    // 4. Sonnette — ISR flag consumed here, never in the ISR itself
    if (doRing) {
        doRing = false;
        securityManager.play(MelodyId::DOORBELL);
    }

    // 5. Door — state machine for opening/closing
    doorManager.update();
 
    // 6. UI — keypad + OLED refresh
    uiManager.update();
}


#endif