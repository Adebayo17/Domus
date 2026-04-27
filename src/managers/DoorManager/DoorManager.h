#ifndef DOORMANAGER_H
#define DOORMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
    #include <Servo.h>
#else
    #include "mock_arduino.h"
    #include "mock_servo.h"
#endif

#include "Config.h"

// Auto-close delay in milliseconds
static constexpr unsigned long DOOR_AUTO_CLOSE_MS = 5000UL;

enum class DoorState : uint8_t {
    CLOSED,
    OPEN,
    AUTO_CLOSING  // waiting for auto-close timeout
};

class DoorManager 
{
    private:
        uint8_t       _pin;
        Servo         _servo;
        DoorState     _state;
        unsigned long _openTime;  // millis() when door was opened

        void _setAngle(uint8_t angle);

    public:
        explicit DoorManager(uint8_t servoPin);

        // Call once in setup()
        void init();

        // Call every loop() — handles auto-close timer
        void update();

        // Commands
        void open();   // opens door and starts auto-close timer
        void close();  // immediate manual close
        void toggle();

        DoorState getState()    const;
        bool      isOpen()      const;

        // Remaining ms before auto-close (0 if closed or not timing)
        unsigned long remainingMs() const;
};

#endif // DOORMANAGER_H