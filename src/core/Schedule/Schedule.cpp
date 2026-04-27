#include "Schedule.h"

Schedule::Schedule() : _count(0) 
{
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        _slots[i]    = {0, 0, 20.0f, false};
        _dayMasks[i] = DAY_ALL;
    }
}

bool Schedule::addSlot(uint8_t hour, uint8_t minute, float targetTemp, uint8_t days) 
{
    if (_count >= SCHEDULE_MAX_SLOTS) return false;
    _slots[_count]    = {hour, minute, targetTemp, true};
    _dayMasks[_count] = days;
    _count++;
    return true;
}

void Schedule::removeSlot(uint8_t index) 
{
    if (index >= SCHEDULE_MAX_SLOTS) return;
    _slots[index].active = false;
}

void Schedule::clear() 
{
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        _slots[i].active = false;
    }
    _count = 0;
}

float Schedule::getCurrentTarget(uint8_t hour, uint8_t minute, uint8_t dayOfWeek, float defaultTemp) const 
{
    uint8_t  nowBit  = _dayBit(dayOfWeek);
    uint16_t nowMins = static_cast<uint16_t>(hour) * 60u + minute;

    float   bestTemp  = defaultTemp;
    int16_t bestStart = -1;

    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        const TimeSlot& s = _slots[i];
        if (!s.active)                 continue;
        if (!(_dayMasks[i] & nowBit))  continue;

        uint16_t slotMins = static_cast<uint16_t>(s.startHour) * 60u
                            + s.startMinute;

        if (slotMins <= nowMins && static_cast<int16_t>(slotMins) > bestStart) {
            bestStart = static_cast<int16_t>(slotMins);
            bestTemp  = s.targetTemp;
        }
    }

    return bestTemp;
}

uint8_t Schedule::slotCount() const {
    uint8_t n = 0;
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        if (_slots[i].active) n++;
    }
    return n;
}

TimeSlot Schedule::getSlot(uint8_t index) const {
    if (index >= SCHEDULE_MAX_SLOTS) return {0, 0, 0.0f, false};
    return _slots[index];
}

uint8_t Schedule::_dayBit(uint8_t rtcDay) {
    // RTClib: 0=Sunday, 1=Monday … 6=Saturday
    static const uint8_t map[7] = {
        DAY_SUN, DAY_MON, DAY_TUE, DAY_WED, DAY_THU, DAY_FRI, DAY_SAT
    };
    return (rtcDay < 7) ? map[rtcDay] : DAY_ALL;
}