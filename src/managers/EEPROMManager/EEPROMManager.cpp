#include "EEPROMManager.h"
#include "Config.h"
#include <string.h>

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

bool EEPROMManager::isInitialized() {
    return (_readByte(EE_ADDR_MAGIC)     == EE_MAGIC_0)
        && (_readByte(EE_ADDR_MAGIC + 1) == EE_MAGIC_1)
        && (_readByte(EE_ADDR_VERSION)   == EE_SCHEMA_VERSION);
}

void EEPROMManager::initDefaults(const char* defaultPin, float defaultTemp) {
    _writeByte(EE_ADDR_MAGIC,     EE_MAGIC_0);
    _writeByte(EE_ADDR_MAGIC + 1, EE_MAGIC_1);
    _writeByte(EE_ADDR_VERSION,   EE_SCHEMA_VERSION);
    savePin(defaultPin);
    saveTargetTemp(defaultTemp);

    // Clear all schedule slots
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        uint16_t addr = EE_ADDR_SCHEDULE + i * sizeof(EESlot);
        EESlot empty = {0, 0, 20, 0, DAY_ALL, 0};
        for (uint8_t b = 0; b < sizeof(EESlot); b++) {
            _writeByte(addr + b,
                       reinterpret_cast<const uint8_t*>(&empty)[b]);
        }
    }
}

// --- PIN ---

void EEPROMManager::savePin(const char* pin) {
    for (uint8_t i = 0; i < PIN_MAX_LENGTH + 1; i++) {
        _writeByte(EE_ADDR_PIN + i,
                   i < PIN_MAX_LENGTH ? (uint8_t)pin[i] : 0);
    }
}

void EEPROMManager::loadPin(char* buf, uint8_t bufLen) {
    uint8_t n = (bufLen < PIN_MAX_LENGTH + 1) ? bufLen : PIN_MAX_LENGTH + 1;
    for (uint8_t i = 0; i < n; i++) {
        buf[i] = static_cast<char>(_readByte(EE_ADDR_PIN + i));
    }
    buf[n - 1] = '\0'; // ensure null-terminated
}

// --- Target temperature ---

void EEPROMManager::saveTargetTemp(float temp) {
    // Store as uint16: e.g. 20.5°C → 205
    uint16_t encoded = static_cast<uint16_t>(temp * 10.0f + 0.5f);
    _writeUint16(EE_ADDR_TARGET_TEMP, encoded);
}

float EEPROMManager::loadTargetTemp() {
    uint16_t encoded = _readUint16(EE_ADDR_TARGET_TEMP);
    return static_cast<float>(encoded) / 10.0f;
}

// --- Schedule ---

void EEPROMManager::saveSchedule(const Schedule& s,
                                  const uint8_t dayMasks[SCHEDULE_MAX_SLOTS]) {
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        TimeSlot slot = s.getSlot(i);
        EESlot ee;
        ee.startHour   = slot.startHour;
        ee.startMinute = slot.startMinute;
        ee.tempInt     = static_cast<uint8_t>(slot.targetTemp);
        ee.tempDec     = static_cast<uint8_t>(
                             (slot.targetTemp - ee.tempInt) * 10.0f + 0.5f);
        ee.dayMask     = dayMasks ? dayMasks[i] : DAY_ALL;
        ee.active      = slot.active ? 1 : 0;

        uint16_t addr = EE_ADDR_SCHEDULE + i * sizeof(EESlot);
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&ee);
        for (uint8_t b = 0; b < sizeof(EESlot); b++) {
            _writeByte(addr + b, p[b]);
        }
    }
}

void EEPROMManager::loadSchedule(Schedule& s) {
    s.clear();
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        uint16_t addr = EE_ADDR_SCHEDULE + i * sizeof(EESlot);
        EESlot ee;
        uint8_t* p = reinterpret_cast<uint8_t*>(&ee);
        for (uint8_t b = 0; b < sizeof(EESlot); b++) {
            p[b] = _readByte(addr + b);
        }

        if (!ee.active) continue;

        float temp = static_cast<float>(ee.tempInt)
                   + static_cast<float>(ee.tempDec) / 10.0f;

        s.addSlot(ee.startHour, ee.startMinute, temp, ee.dayMask);
    }
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

void EEPROMManager::_writeByte(uint16_t addr, uint8_t val) {
    // update() only writes if value changed — avoids wear
    EEPROM.update(addr, val);
}

uint8_t EEPROMManager::_readByte(uint16_t addr) {
    return EEPROM.read(addr);
}

void EEPROMManager::_writeUint16(uint16_t addr, uint16_t val) {
    _writeByte(addr,     static_cast<uint8_t>(val >> 8));
    _writeByte(addr + 1, static_cast<uint8_t>(val & 0xFF));
}

uint16_t EEPROMManager::_readUint16(uint16_t addr) {
    return (static_cast<uint16_t>(_readByte(addr)) << 8)
           | _readByte(addr + 1);
}