#pragma once
// ---------------------------------------------------------------------------
// mock_tone.h
// Stubs for tone() / noTone() — native test environment.
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>

namespace mock_tone_state {
    inline uint8_t&  pin()       { static uint8_t  v = 0;     return v; }
    inline uint16_t& frequency() { static uint16_t v = 0;     return v; }
    inline bool&     active()    { static bool     v = false;  return v; }
    inline uint32_t& callCount() { static uint32_t v = 0;     return v; }
}

inline void tone(uint8_t pin, uint16_t freq, unsigned long = 0) {
    mock_tone_state::pin()       = pin;
    mock_tone_state::frequency() = freq;
    mock_tone_state::active()    = true;
    mock_tone_state::callCount()++;
}

inline void noTone(uint8_t pin) {
    mock_tone_state::pin()       = pin;
    mock_tone_state::frequency() = 0;
    mock_tone_state::active()    = false;
}

inline void mock_tone_reset() {
    mock_tone_state::pin()       = 0;
    mock_tone_state::frequency() = 0;
    mock_tone_state::active()    = false;
    mock_tone_state::callCount() = 0;
}