#include "PinEntry.h"
#include <string.h>

PinEntry::PinEntry(const char* storedPin)
    : _storedPin(storedPin)
    , _count(0)
    , _result(PinResult::PENDING)
{
    memset(_entered, 0, sizeof(_entered));
}

void PinEntry::reset() {
    memset(_entered, 0, sizeof(_entered));
    _count  = 0;
    _result = PinResult::PENDING;
}

PinResult PinEntry::feed(char c) {
    if (_result != PinResult::PENDING) return _result;

    // Cancel
    if (c == '*') {
        _result = PinResult::CANCELLED;
        return _result;
    }

    // Only accept digits
    if (c < '0' || c > '9') return _result;

    // Backspace simulation — '#' before full entry clears last digit
    // (full '#' = confirm, handled below)
    if (_count < PIN_MAX_LENGTH) {
        _entered[_count++] = c;
        _entered[_count]   = '\0';
    }

    // Auto-validate when PIN_MAX_LENGTH digits entered
    if (_count == PIN_MAX_LENGTH) {
        _result = (strncmp(_entered, _storedPin, PIN_MAX_LENGTH) == 0)
                  ? PinResult::CORRECT
                  : PinResult::WRONG;
    }

    return _result;
}

uint8_t   PinEntry::digitCount() const { return _count; }
PinResult PinEntry::result()     const { return _result; }