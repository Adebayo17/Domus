#ifndef BUTTON_H
#define BUTTON_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

// Debounce delay in milliseconds
// Adjust if you experience false triggers on your hardware
#define BUTTON_DEBOUNCE_MS 20UL

class Button 
{
    public:
        // pin        : digital pin the button is wired to
        // activeLow  : true  → button connects pin to GND (use INPUT_PULLUP)
        //              false → button connects pin to VCC (use INPUT)
        explicit Button(uint8_t pin, bool activeLow = true);

        // Call once in setup()
        void init();

        // Call every loop() iteration — returns true on the rising edge only
        // (one true per physical press, no repeat while held)
        bool update();

        // Raw debounced state — true while button is held
        bool isPressed() const;

    private:
        uint8_t           _pin;
        bool              _activeLow;
        bool              _lastStableState;
        bool              _currentState;
        unsigned long     _lastChangeTime;
};

#endif // BUTTON_H