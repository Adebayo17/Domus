#ifndef UIMANAGER_H
#define UIMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
    #include <Adafruit_SSD1306.h>
    #include <Keypad.h>
#else
    #include "mock_arduino.h"
    #include "mock_ssd1306.h"
    #include "mock_keypad.h"
#endif


#include "Config.h"
#include "ui/MenuEngine/MenuEngine.h"
#include "core/PinEntry/PinEntry.h"
#include "core/Room/Room.h"
#include "core/FieldEditor/FieldEditor.h"
#include "managers/TimeManager/TimeManager.h"
#include "managers/ClimateManager/ClimateManager.h"
#include "managers/SecurityManager/SecurityManager.h"
#include "managers/DoorManager/DoorManager.h"

// UI states
enum class UIState : uint8_t {
    IDLE,           // screensaver
    MAIN_MENU,      // room list + Climat + Reglages
    ROOM,           // room sub-menu (Light / Shutter)
    RGB,            // RGB colour control
    CLIMATE,        // climate sub-menu
    SETTINGS,       // settings sub-menu
    PIN_ENTRY,      // PIN input screen
    ALARM,          // alarm active overlay
    STATE_DOOR,
    EDIT_DATETIME,
    SCHEDULE_LIST,
    SCHEDULE_ADD
};

class UIManager 
{
    private:
        // --- Hardware ---
        Adafruit_SSD1306 _display;
        Keypad*          _keypad;
        MenuEngine       _engine;

        // --- External managers ---
        TimeManager*     _time;
        ClimateManager*  _climate;
        SecurityManager* _security;
        DoorManager*     _door;
        // --- Rooms ---
        Room**   _rooms;
        uint8_t  _roomCount;

        // --- Field Editor ---
        FieldEditor _fieldEditor;

        // --- State ---
        UIState  _state;
        UIState  _stateAfterPin;   // state to enter if PIN succeeds
        uint8_t  _activeRoomIdx;
        unsigned long _lastActivity;
        unsigned long _lastIdleDraw;

        // --- PIN ---
        PinEntry _pin;

        // --- Input dispatch ---
        void _handleKey(char key);
        void _handleIdle(char key);
        void _handleMenu(char key);
        void _handleRoom(char key);
        void _handleRgb(char key);
        void _handleClimate(char key);
        void _handleSettings(char key);
        void _handlePin(char key);
        void _handleDoor(char key);
        void _handleEditDatetime(char key);
        void _handleScheduleList(char key);
        void _handleScheduleAdd(char key);
        // --- Screen renderers ---
        void _drawIdle();
        void _drawPin();
        void _drawRgb();
        void _drawClimate();
        void _drawSettings();
        void _drawDoor();
        void _drawScheduleList();
        void _drawFieldEditor(const char* title);
        // --- Menu builders (load items into MenuEngine) ---
        void _loadMainMenu();
        void _loadRoomMenu(uint8_t roomIdx);
        void _loadClimateMenu();
        void _loadSettingsMenu();

        // --- Helpers ---
        void _goTo(UIState s);
        void _requirePin(UIState target);
        void _resetActivity();
        bool _isTimedOut() const;

        // Static callback trampolines — one per action
        // (needed because MenuItem::onConfirm is a plain function pointer)
        static UIManager* _instance;  // singleton pointer for callbacks

        static void _cbRoom0();  static void _cbRoom1();
        static void _cbClimate();
        static void _cbSettings();
        static void _cbLightToggle();
        static void _cbShutterOpen();
        static void _cbShutterClose();
        static void _cbRgb();
        static void _cbTempUp();   static void _cbTempDown();
        static void _cbVmcToggle();
        static void _cbHeaterToggle();
        static void _cbDoorOpen();
        static void _cbBell();
        static void _cbBack();

        // State getters for [ON]/[OFF] display
        static bool _getLightState();
        static bool _getShutterState();
        static bool _getVmcState();
        static bool _getHeaterState();
    
        static const Field _timeFields[6];  // HH MM SS DD MM YYYY
        static const Field _schedFields[4]; // DAW HH MM TEMP
        
    public:
        UIManager(TimeManager*      tm,
                ClimateManager*     cm,
                SecurityManager*    sm,
                DoorManager*        dm,
                Room**              rooms,
                uint8_t             roomCount);

        void init();
        void update();  // call every loop()
};

#endif // UIMANAGER_H