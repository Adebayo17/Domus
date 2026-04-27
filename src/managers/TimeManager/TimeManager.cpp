#include "TimeManager.h"
#include <stdio.h>

TimeManager::TimeManager() : _rtcFound(false) {}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

void TimeManager::init() {
    if (!_rtc.begin()) {
        #ifdef ARDUINO
            Serial.println(F("[TimeManager] DS1307 not found on I2C bus"));
        #else
            printf("[TimeManager] DS1307 not found on I2C bus\n");
        #endif
        _rtcFound = false;
        return;
    }

    _rtcFound = true;

    DateTime now = _rtc.now();
    if (_isInvalid(now)) {
        #ifdef ARDUINO
            Serial.println(F("[TimeManager] Clock invalid — setting compile time"));
        #else
            printf("[TimeManager] Clock invalid — setting compile time\n");
        #endif
        _rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    } else {
        #ifdef ARDUINO
            Serial.println(F("[TimeManager] DS1307 OK"));
        #else
            printf("[TimeManager] DS1307 OK\n");
        #endif
    }
}

// ---------------------------------------------------------------------------
// Getters
// ---------------------------------------------------------------------------

uint8_t  TimeManager::getHour()      const { return _now().hour(); }
uint8_t  TimeManager::getMinute()    const { return _now().minute(); }
uint8_t  TimeManager::getSecond()    const { return _now().second(); }
uint8_t  TimeManager::getDay()       const { return _now().day(); }
uint8_t  TimeManager::getMonth()     const { return _now().month(); }
uint16_t TimeManager::getYear()      const { return _now().year(); }
uint8_t  TimeManager::getDayOfWeek() const { return _now().dayOfTheWeek(); }
bool     TimeManager::isRtcFound()   const { return _rtcFound; }

void TimeManager::getTimeString(char* buf, uint8_t bufLen) const {
    if (!_rtcFound) {
        snprintf(buf, bufLen, "--:--:--");
        return;
    }
    DateTime now = _now();
    snprintf(buf, bufLen, "%02u:%02u:%02u",
             now.hour(), now.minute(), now.second());
}

void TimeManager::getDateString(char* buf, uint8_t bufLen) const {
    if (!_rtcFound) {
        snprintf(buf, bufLen, "--/--/----");
        return;
    }
    DateTime now = _now();
    snprintf(buf, bufLen, "%02u/%02u/%04u",
             now.day(), now.month(), now.year());
}

// ---------------------------------------------------------------------------
// Setter — called from UIManager settings menu
// ---------------------------------------------------------------------------

void TimeManager::setDateTime(uint16_t year, uint8_t month,  uint8_t day,
                               uint8_t hour,  uint8_t minute, uint8_t second) {
    if (!_rtcFound) return;
    _rtc.adjust(DateTime(year, month, day, hour, minute, second));
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

DateTime TimeManager::_now() const {
    if (!_rtcFound) return DateTime(2024, 1, 1, 0, 0, 0);
    return _rtc.now();
}

bool TimeManager::_isInvalid(const DateTime& dt) {
    // DS1307 powers up at 2000-01-01 if never set
    return dt.year() < 2024;
}