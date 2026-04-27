#include "ClimateManager.h"
#include "Config.h"
#include <math.h>
//#include <limits>

ClimateManager::ClimateManager(uint8_t dhtPin,
                                uint8_t heaterPin,
                                uint8_t vmcEnaPin,
                                uint8_t vmcIn1Pin,
                                uint8_t vmcIn2Pin)
    : _dht(dhtPin, CLIMATE_DHT_TYPE)
    , _heaterPin(heaterPin)
    , _vmcEnaPin(vmcEnaPin)
    , _vmcIn1Pin(vmcIn1Pin)
    , _vmcIn2Pin(vmcIn2Pin)
    , _currentTemp(0.0f)
    , _currentHum(0.0f)
    , _targetTemp(20.0f)
    , _sensorValid(false)
    , _heaterOn(false)
    , _vmcOn(false)
    , _heaterOverride(false)
    , _vmcOverride(false)
    , _lastReadTime(0 - DHT_READ_INTERVAL_MS)
{}

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

void ClimateManager::init() {
    _dht.begin();

    pinMode(_heaterPin, OUTPUT);
    _applyHeater(false);

    pinMode(_vmcEnaPin,  OUTPUT);
    pinMode(_vmcIn1Pin,  OUTPUT);
    pinMode(_vmcIn2Pin,  OUTPUT);
    _applyVmc(false);
}

// ---------------------------------------------------------------------------
// Update — non-blocking, call every loop()
// ---------------------------------------------------------------------------

void ClimateManager::update(uint8_t hour, uint8_t minute, uint8_t dayOfWeek) {
    if ((millis() - _lastReadTime) < DHT_READ_INTERVAL_MS) return;
    _lastReadTime = millis();

    if (!_readSensor()) {
        // Keep previous actuator states — do not flap on a bad read
        return;
    }

    // --- Resolve target temperature ---
    // Schedule takes priority over manual target when a slot is active
    float scheduleTemp = _schedule.getCurrentTarget(
                             hour, minute, dayOfWeek, _targetTemp);

    // --- Heater logic ---
    if (_heaterOverride) {
        _applyHeater(true);
    } else {
        bool shouldHeat = false;
        if (_currentTemp < (scheduleTemp - HEATER_HYSTERESIS)) {
            shouldHeat = true;
        } else if (_currentTemp >= scheduleTemp) {
            shouldHeat = false;
        } else {
            shouldHeat = _heaterOn; // inside hysteresis band — keep current state
        }
        _applyHeater(shouldHeat);
    }

    // --- VMC logic ---
    if (_vmcOverride) {
        _applyVmc(true);
    } else {
        _applyVmc(_currentHum > VMC_HUMIDITY_THRESHOLD);
    }
}

// ---------------------------------------------------------------------------
// Setters / getters
// ---------------------------------------------------------------------------

float ClimateManager::getTargetTemp() const { return _targetTemp; }
void  ClimateManager::setTargetTemp(float t) {
    // Clamp to a safe range
    if (t < 5.0f)  t = 5.0f;
    if (t > 30.0f) t = 30.0f;
    _targetTemp = t;
}

Schedule& ClimateManager::getSchedule() { return _schedule; }

void ClimateManager::setHeaterOverride(bool forced) { _heaterOverride = forced; }
void ClimateManager::setVmcOverride(bool forced)    { _vmcOverride    = forced; }
bool ClimateManager::getHeaterOverride() const      { return _heaterOverride; }
bool ClimateManager::getVmcOverride()    const      { return _vmcOverride; }

float ClimateManager::getTemperature() const { return _currentTemp; }
float ClimateManager::getHumidity()    const { return _currentHum; }
bool  ClimateManager::isSensorValid()  const { return _sensorValid; }
bool  ClimateManager::isHeaterOn()     const { return _heaterOn; }
bool  ClimateManager::isVmcOn()        const { return _vmcOn; }

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

bool ClimateManager::_readSensor() {
    float h = _dht.readHumidity();
    float t = _dht.readTemperature();

    if (isnan(h) || isnan(t) || h < 0.0f || h > 100.0f
                             || t < -10.0f || t > 60.0f) {
        _sensorValid = false;
        return false;
    }

    _currentHum  = h;
    _currentTemp = t;
    _sensorValid = true;
    return true;
}

void ClimateManager::_applyHeater(bool on) {
    _heaterOn = on;
    digitalWrite(_heaterPin, on ? HIGH : LOW);
}

void ClimateManager::_applyVmc(bool on) {
    _vmcOn = on;
    digitalWrite(_vmcEnaPin, HIGH);          // ENA always HIGH
    digitalWrite(_vmcIn1Pin, on ? HIGH : LOW);
    digitalWrite(_vmcIn2Pin, LOW);           // single direction only
}