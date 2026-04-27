#ifndef PINENTRY_H
#define PINENTRY_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

#include "Config.h"

// Result of a PIN entry attempt
enum class PinResult : uint8_t {
    PENDING,   // still entering digits
    CORRECT,   // PIN matched
    WRONG,     // PIN did not match after full entry
    CANCELLED  // user pressed '*'
};

class PinEntry 
{
    private:
        const char* _storedPin;
        char        _entered[PIN_MAX_LENGTH + 1];
        uint8_t     _count;
        PinResult   _result;
    
    public:
        // storedPin : the PIN to validate against (from Config or EEPROM)
        explicit PinEntry(const char* storedPin);

        // Reset entry state — call when showing the PIN screen
        void reset();

        // Feed one character from keypad — returns updated result
        PinResult feed(char c);

        // Current entered digits (null-terminated, masked for display)
        uint8_t    digitCount() const;
        PinResult  result()     const;
};

#endif // PINENTRY_H