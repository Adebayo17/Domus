#ifndef ROOM_H
#define ROOM_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

#include "drivers/Light/Light.h"
#include "drivers/Shutter/Shutter.h"
#include "drivers/Button/Button.h"

// Maximum length for a room name (kept short for OLED display)
static constexpr uint8_t ROOM_NAME_MAX = 16;

class Room 
{
    private:
        char      _name[ROOM_NAME_MAX + 1];
        Light*    _light;
        Shutter*  _shutter;
        Button*   _btnLight;
        Button*   _btnOpen;
        Button*   _btnClose;

    public:
        // name        : displayed on OLED — max ROOM_NAME_MAX chars
        // light       : pointer to the room's Light (RGB or simple)
        // shutter     : pointer to the room's Shutter (nullptr if no shutter)
        // btnLight    : pointer to the wall toggle button (nullptr if none)
        // btnOpen     : pointer to the shutter open button  (nullptr if none)
        // btnClose    : pointer to the shutter close button (nullptr if none)
        Room(const char*  name,
            Light*       light,
            Shutter*     shutter  = nullptr,
            Button*      btnLight = nullptr,
            Button*      btnOpen  = nullptr,
            Button*      btnClose = nullptr);

        // Call once in setup() — inits all hardware in this room
        void init();

        // Call every loop() — reads buttons, drives shutter motor
        void update();

        // --- Light passthrough ---
        void    lightOn();
        void    lightOff();
        void    lightToggle();
        void    setLightBrightness(uint8_t value);
        void    setLightColor(uint8_t r, uint8_t g, uint8_t b);
        bool    isLightOn()    const;
        Light*  getLight()     const;

        // --- Shutter passthrough ---
        void         shutterOpen();
        void         shutterClose();
        void         shutterToggle();
        ShutterState getShutterState() const;
        bool         hasShutter()      const;
        Shutter*     getShutter()      const;

        // --- Identity ---
        const char* getName() const;

};

#endif // ROOM_H