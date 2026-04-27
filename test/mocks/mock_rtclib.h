#pragma once
// ---------------------------------------------------------------------------
// mock_rtclib.h
// Minimal RTClib stub for native unit tests.
// Place in test/mocks/
// ---------------------------------------------------------------------------
#include <cstdint>
#include <cstring>

// --- DateTime stub ---
class DateTime 
{
    public:
        DateTime(uint16_t year=2024, uint8_t month=1,  uint8_t day=1,
                uint8_t hour=0,    uint8_t minute=0,  uint8_t second=0)
            : _year(year), _month(month), _day(day)
            , _hour(hour), _minute(minute), _second(second)
            , _dow(1) // Monday default
        {}

        // RTClib compile-time constructor stubs
        DateTime(const char*, const char*) 
            : _year(2024), _month(1), _day(1)
            , _hour(0), _minute(0), _second(0), _dow(1)
        {}

        uint16_t year()          const { return _year; }
        uint8_t  month()         const { return _month; }
        uint8_t  day()           const { return _day; }
        uint8_t  hour()          const { return _hour; }
        uint8_t  minute()        const { return _minute; }
        uint8_t  second()        const { return _second; }
        uint8_t  dayOfTheWeek()  const { return _dow; }

        void setDayOfWeek(uint8_t dow) { _dow = dow; }

    private:
        uint16_t _year;
        uint8_t  _month, _day, _hour, _minute, _second, _dow;
};

// --- Mock RTC state ---
namespace mock_rtc_state {
    inline DateTime& stored() {
        static DateTime dt(2024, 6, 15, 10, 30, 0);
        return dt;
    }
    inline bool& found() {
        static bool v = true;
        return v;
    }
    inline DateTime& adjusted() {
        static DateTime dt;
        return dt;
    }
    inline bool& wasAdjusted() {
        static bool v = false;
        return v;
    }
}

inline void mock_rtc_set(uint16_t year, uint8_t month, uint8_t day,
                          uint8_t hour, uint8_t minute, uint8_t second,
                          uint8_t dow = 1) {
    mock_rtc_state::stored() = DateTime(year, month, day, hour, minute, second);
    mock_rtc_state::stored().setDayOfWeek(dow);
    mock_rtc_state::wasAdjusted() = false;
}

inline void mock_rtc_set_not_found() { mock_rtc_state::found() = false; }
inline void mock_rtc_set_found()     { mock_rtc_state::found() = true;  }

// --- RTC_DS1307 stub ---
class RTC_DS1307 {
public:
    bool begin()              { return mock_rtc_state::found(); }
    DateTime now()            { return mock_rtc_state::stored(); }
    void adjust(const DateTime& dt) {
        mock_rtc_state::stored()     = dt;
        mock_rtc_state::adjusted()   = dt;
        mock_rtc_state::wasAdjusted() = true;
    }
};

// Macro stubs used by RTClib for compile-time date
#ifndef F
#define F(x) (x)
#endif