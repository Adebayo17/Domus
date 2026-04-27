#ifndef TIMEMANAGER_H
#define TIMEMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

#ifdef ARDUINO
    #include <RTClib.h>
#else
    #include "mock_rtclib.h"
#endif

#ifdef ARDUINO
    #include <Wire.h>
#endif


class TimeManager 
{
    private:
        mutable RTC_DS1307 _rtc;
        bool       _rtcFound;

        // Returns a snapshot — avoids multiple I2C reads per frame
        DateTime _now() const;

        // True if the stored date looks uninitialized (year < 2024)
        static bool _isInvalid(const DateTime& dt);

    public:
        TimeManager();

        // Call once in setup() — detects invalid clock and sets compile time if needed
        void init();

        // --- Getters ---
        uint8_t getHour()        const;
        uint8_t getMinute()      const;
        uint8_t getSecond()      const;
        uint8_t getDay()         const;
        uint8_t getMonth()       const;
        uint16_t getYear()       const;
        uint8_t getDayOfWeek()   const;  // RTClib: 0=Sunday … 6=Saturday

        // Formatted strings for OLED display
        // Writes into caller-provided buffer — no String allocation
        void getTimeString(char* buf, uint8_t bufLen) const; // "HH:MM:SS"
        void getDateString(char* buf, uint8_t bufLen) const; // "DD-MM-YYYY"

        // --- Setter (called from UIManager settings menu) ---
        void setDateTime(uint16_t year, uint8_t month,  uint8_t day,
                        uint8_t hour,  uint8_t minute, uint8_t second);

        bool isRtcFound() const;
};

#endif // TIMEMANAGER_H