#pragma once
// ---------------------------------------------------------------------------
// mock_eeprom.h — Arduino EEPROM stub for native tests
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>
#include <cstring>
#include <array>

static constexpr uint16_t MOCK_EEPROM_SIZE = 4096;

namespace mock_eeprom_state {
    inline std::array<uint8_t, MOCK_EEPROM_SIZE>& mem() {
        static std::array<uint8_t, MOCK_EEPROM_SIZE> m;
        return m;
    }
}

struct MockEEPROMClass {
    uint8_t read(uint16_t addr) const {
        if (addr >= MOCK_EEPROM_SIZE) return 0xFF;
        return mock_eeprom_state::mem()[addr];
    }

    void write(uint16_t addr, uint8_t val) {
        if (addr >= MOCK_EEPROM_SIZE) return;
        mock_eeprom_state::mem()[addr] = val;
    }

    // update() = write only if different (mirrors Arduino behaviour)
    void update(uint16_t addr, uint8_t val) {
        if (read(addr) != val) write(addr, val);
    }

    uint16_t length() const { return MOCK_EEPROM_SIZE; }
};

static MockEEPROMClass EEPROM;

inline void mock_eeprom_reset() {
    mock_eeprom_state::mem().fill(0xFF); // unprogrammed state
}