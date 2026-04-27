#ifndef SCHEDULE_H
#define SCHEDULE_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

static constexpr uint8_t SCHEDULE_MAX_SLOTS = 8;

struct TimeSlot 
{
    uint8_t startHour;
    uint8_t startMinute;
    float   targetTemp;
    bool    active;
};

static constexpr uint8_t DAY_MON = 0x01;
static constexpr uint8_t DAY_TUE = 0x02;
static constexpr uint8_t DAY_WED = 0x04;
static constexpr uint8_t DAY_THU = 0x08;
static constexpr uint8_t DAY_FRI = 0x10;
static constexpr uint8_t DAY_SAT = 0x20;
static constexpr uint8_t DAY_SUN = 0x40;
static constexpr uint8_t DAY_ALL = 0x7F;
static constexpr uint8_t DAY_WEEKDAYS = DAY_MON|DAY_TUE|DAY_WED|DAY_THU|DAY_FRI;
static constexpr uint8_t DAY_WEEKEND  = DAY_SAT|DAY_SUN;

class Schedule 
{
    private:
        TimeSlot _slots[SCHEDULE_MAX_SLOTS];
        uint8_t  _dayMasks[SCHEDULE_MAX_SLOTS];
        uint8_t  _count;

        static uint8_t _dayBit(uint8_t rtcDay);
    
    public:
        Schedule();

        // Add a slot — returns false if schedule is full
        bool addSlot(uint8_t hour, uint8_t minute,
                    float targetTemp, uint8_t days = DAY_ALL);

        // Remove slot by index
        void removeSlot(uint8_t index);

        // Clear all slots
        void clear();

        // Returns the target temperature active right now.
        // dayOfWeek: RTClib convention — 0=Sunday … 6=Saturday
        // Falls back to defaultTemp if no slot matches.
        float getCurrentTarget(uint8_t hour, uint8_t minute,
                            uint8_t dayOfWeek, float defaultTemp) const;

        uint8_t  slotCount()            const;
        TimeSlot getSlot(uint8_t index) const;

};

#endif // SCHEDULE_H