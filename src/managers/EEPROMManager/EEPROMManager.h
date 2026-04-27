#ifndef EEPROMMANAGER_H
#define EEPROMMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
    #include <EEPROM.h>
#else
    #include "mock_arduino.h"
    #include "mock_eeprom.h"
#endif

#include "core/Schedule/Schedule.h"

// ---------------------------------------------------------------------------
// EEPROM Layout — Mega 2560 has 4096 bytes
// ---------------------------------------------------------------------------
// Addr   Size  Content
// 0x000    2   Magic number (0xD0 0x5B) — detects first boot
// 0x002    1   Version (schema version for future migrations)
// 0x003    5   PIN (4 chars + null terminator)
// 0x008    2   targetTemp * 10 (uint16_t, e.g. 205 = 20.5°C)
// 0x00A   N    Schedule slots (SCHEDULE_MAX_SLOTS * sizeof(EESlot))
// ---------------------------------------------------------------------------

static constexpr uint16_t EE_ADDR_MAGIC      = 0x000;
static constexpr uint16_t EE_ADDR_VERSION    = 0x002;
static constexpr uint16_t EE_ADDR_PIN        = 0x003;
static constexpr uint16_t EE_ADDR_TARGET_TEMP= 0x008;
static constexpr uint16_t EE_ADDR_SCHEDULE   = 0x00A;

static constexpr uint8_t  EE_MAGIC_0         = 0xD0;
static constexpr uint8_t  EE_MAGIC_1         = 0x5B;
static constexpr uint8_t  EE_SCHEMA_VERSION  = 1;

// Compact slot stored in EEPROM (avoids float alignment issues)
struct EESlot 
{
    uint8_t  startHour;
    uint8_t  startMinute;
    uint8_t  tempInt;      // integer part of targetTemp
    uint8_t  tempDec;      // decimal part × 10 (0 or 5 for ±0.5)
    uint8_t  dayMask;
    uint8_t  active;       // 1 = active, 0 = empty
};

static constexpr uint16_t EE_TOTAL_USED =
    EE_ADDR_SCHEDULE + SCHEDULE_MAX_SLOTS * sizeof(EESlot);

// Compile-time check that we fit in 4096 bytes
static_assert(EE_TOTAL_USED <= 4096,
              "EEPROM layout exceeds Mega 2560 capacity");

class EEPROMManager 
{
    private:
        static void    _writeByte(uint16_t addr, uint8_t val);
        static uint8_t _readByte(uint16_t addr);
        static void    _writeUint16(uint16_t addr, uint16_t val);
        static uint16_t _readUint16(uint16_t addr);
        
    public:
        EEPROMManager() = default;

        // Returns true if EEPROM contains valid Domus data
        static bool isInitialized();

        // Write magic + defaults — call on first boot
        static void initDefaults(const char* defaultPin, float defaultTemp);

        // --- PIN ---
        static void    savePin(const char* pin);
        static void    loadPin(char* buf, uint8_t bufLen);

        // --- Target temperature ---
        static void    saveTargetTemp(float temp);
        static float   loadTargetTemp();

        // --- Schedule ---
        static void    saveSchedule(const Schedule& s,
                                    const uint8_t dayMasks[SCHEDULE_MAX_SLOTS]);
        static void    loadSchedule(Schedule& s);
};

#endif // EEPROMMANAGER_H