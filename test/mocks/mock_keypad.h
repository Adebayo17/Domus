#pragma once
// ---------------------------------------------------------------------------
// mock_keypad.h — Keypad library stub for native tests
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>
#include <cstring>

using byte = uint8_t;

// Simulates makeKeymap() — returns the same pointer
template<typename T>
T* makeKeymap(T keys[][4]) { return (T*)keys; }

namespace mock_keypad_state {
    inline char& nextKey() { static char k = 0; return k; }
}

// Inject a key to be returned by the next getKey() call
inline void mock_keypad_press(char key) {
    mock_keypad_state::nextKey() = key;
}

inline void mock_keypad_reset() {
    mock_keypad_state::nextKey() = 0;
}

class Keypad 
{
    public:
        Keypad(char*, uint8_t*, uint8_t*, uint8_t, uint8_t) {}

        char getKey() {
            char k = mock_keypad_state::nextKey();
            mock_keypad_state::nextKey() = 0; // consume
            return k;
        }

        bool isPressed(char) { return false; }
};