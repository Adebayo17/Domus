#pragma once
// ---------------------------------------------------------------------------
// mock_servo.h — Arduino Servo library stub for native tests
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>

namespace mock_servo_state {
    inline uint8_t& angle()    { static uint8_t v = 0;     return v; }
    inline uint8_t& pin()      { static uint8_t v = 0;     return v; }
    inline bool&    attached() { static bool    v = false;  return v; }
}

class Servo {
public:
    void attach(uint8_t pin) {
        mock_servo_state::pin()      = pin;
        mock_servo_state::attached() = true;
    }
    void detach() { mock_servo_state::attached() = false; }
    void write(uint8_t angle) {
        mock_servo_state::angle() = angle;
    }
    uint8_t read()     const { return mock_servo_state::angle(); }
    bool    attached() const { return mock_servo_state::attached(); }
};

inline void mock_servo_reset() {
    mock_servo_state::angle()    = 0;
    mock_servo_state::pin()      = 0;
    mock_servo_state::attached() = false;
}