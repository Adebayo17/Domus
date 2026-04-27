#include "Button.h"

Button::Button(uint8_t pin, bool activeLow)
    : _pin(pin)
    , _activeLow(activeLow)
    , _lastStableState(false)
    , _currentState(false)
    , _lastChangeTime(0)
{}


void Button::init() 
{
    pinMode(_pin, _activeLow ? INPUT_PULLUP : INPUT);
    // On real hardware INPUT_PULLUP guarantees the pin is HIGH at rest.
    // We set stable state directly to "not pressed" rather than reading
    // the pin — avoids a false trigger on the first update(), both on
    // hardware and in the native test mock where the pin store is empty.
    _lastStableState = false;
    _currentState    = false;
    _lastChangeTime  = millis();
}


bool Button::update() 
{
    bool raw      = (digitalRead(_pin) == HIGH);
    bool pressed  = _activeLow ? !raw : raw;

    // State changed — restart debounce timer
    if (pressed != _currentState) {
        _currentState    = pressed;
        _lastChangeTime  = millis();
    }

    // Debounce settled — update stable state
    if ((millis() - _lastChangeTime) >= BUTTON_DEBOUNCE_MS) {
        bool wasStable       = _lastStableState;
        _lastStableState     = _currentState;

        // Rising edge only → one event per press
        if (_lastStableState && !wasStable) {
            return true;
        }
    }

    return false;
}


bool Button::isPressed() const 
{
    return _lastStableState;
}