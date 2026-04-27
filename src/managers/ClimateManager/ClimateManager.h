#ifndef CLIMATEMANAGER_H
#define CLIMATEMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

#ifdef ARDUINO
    #include <DHT.h>
#else
    #include "mock_dht.h"
#endif


#include "core/Schedule/Schedule.h"
 
#define CLIMATE_DHT_TYPE DHT22
 
// Minimum milliseconds between two DHT11 reads (sensor limitation)
static constexpr uint16_t DHT_READ_INTERVAL_MS = 2000u;

 
class ClimateManager 
{
    private:
        DHT      _dht;
        uint8_t  _heaterPin;
        uint8_t  _vmcEnaPin;
        uint8_t  _vmcIn1Pin;
        uint8_t  _vmcIn2Pin;
    
        float    _currentTemp;
        float    _currentHum;
        float    _targetTemp;
        bool     _sensorValid;
    
        bool     _heaterOn;
        bool     _vmcOn;
    
        bool     _heaterOverride;
        bool     _vmcOverride;
    
        unsigned long _lastReadTime;
    
        Schedule _schedule;
    
        void _applyHeater(bool on);
        void _applyVmc(bool on);
        bool _readSensor();

    public:
        ClimateManager(uint8_t dhtPin,
                    uint8_t heaterPin,
                    uint8_t vmcEnaPin,
                    uint8_t vmcIn1Pin,
                    uint8_t vmcIn2Pin);
    
        // Call once in setup()
        void init();
    
        // Call every loop() — reads DHT11 and applies automatics
        // Requires current time for schedule evaluation
        void update(uint8_t hour, uint8_t minute, uint8_t dayOfWeek);
    
        // --- Temperature target ---
        float getTargetTemp()          const;
        void  setTargetTemp(float t);
    
        // --- Schedule ---
        Schedule& getSchedule();
    
        // --- Overrides (manual control from Hub) ---
        void setHeaterOverride(bool forced);   // true = force ON regardless of temp
        void setVmcOverride(bool forced);      // true = force ON regardless of humidity
        bool getHeaterOverride()       const;
        bool getVmcOverride()          const;
    
        // --- Sensor readings ---
        float getTemperature()  const;
        float getHumidity()     const;
        bool  isSensorValid()   const;  // false if last DHT read failed
    
        // --- Actuator states ---
        bool isHeaterOn()  const;
        bool isVmcOn()     const;
};

#endif // CLIMATEMANAGER_H