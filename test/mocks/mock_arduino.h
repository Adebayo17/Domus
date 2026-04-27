#pragma once
// ---------------------------------------------------------------------------
// mock_arduino.h
// Minimal Arduino API stub for native (PC) unit tests via PlatformIO + Unity.
// Place in test/mocks/ and add the path to platformio.ini test_build_src.
// ---------------------------------------------------------------------------

#include <stdint.h>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <algorithm>
using std::min;
using std::max;

// --- Arduino type aliases ---
using byte = uint8_t;

// --- Pin mode constants ---
static constexpr uint8_t OUTPUT       = 0;
static constexpr uint8_t INPUT        = 1;
static constexpr uint8_t INPUT_PULLUP = 2;

// --- Digital level constants ---
static constexpr int LOW  = 0;
static constexpr int HIGH = 1;

// --- Internal pin state store ---
namespace mock_hw {
    inline std::map<uint8_t, int>& pin_values() {
        static std::map<uint8_t, int> store;
        return store;
    }

    inline unsigned long& millis_counter() {
        static unsigned long t = 0;
        return t;
    }

    inline unsigned long& micros_counter() {
        static unsigned long t = 0;
        return t;
    }
}

// --- Arduino API stubs ---
inline void     pinMode(uint8_t, uint8_t) {}
inline void     digitalWrite(uint8_t pin, int val) { mock_hw::pin_values()[pin] = val; }
inline int      digitalRead(uint8_t pin)            { return mock_hw::pin_values().count(pin) ? mock_hw::pin_values()[pin] : LOW; }
inline void     analogWrite(uint8_t pin, int val)   { mock_hw::pin_values()[pin] = val; }
inline int      analogRead(uint8_t)                 { return 0; }
inline unsigned long millis()                       { return mock_hw::millis_counter(); }
inline unsigned long micros()                       { return mock_hw::micros_counter(); }
inline void     delay(unsigned long)                {}
 
// --- Test helpers ---
inline int mock_pin_value(uint8_t pin) {
    auto& store = mock_hw::pin_values();
    return store.count(pin) ? store[pin] : -1;
}
 
inline void mock_reset() {
    mock_hw::pin_values().clear();
    mock_hw::millis_counter() = 0;
    mock_hw::micros_counter() = 0;
}
 
// Clear pin state without resetting the clock (useful for mid-test assertions)
inline void mock_reset_pins_only() {
    mock_hw::pin_values().clear();
}
 
// Advance the mock millisecond clock
inline void mock_advance_ms(unsigned long ms) {
    mock_hw::millis_counter() += ms;
    mock_hw::micros_counter() += ms * 1000UL;
}
 
// Advance the mock microsecond clock
inline void mock_advance_us(unsigned long us) {
    mock_hw::micros_counter() += us;
    mock_hw::millis_counter()  = mock_hw::micros_counter() / 1000UL;
}