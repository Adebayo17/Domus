#pragma once
// ---------------------------------------------------------------------------
// mock_dht.h
// Stub for the DHT sensor library — native test environment only.
// Place in test/mocks/ alongside mock_arduino.h
// ---------------------------------------------------------------------------
#include <cmath>
#include <cstdint>

namespace mock_dht_state {
    inline float& temp()    { static float v = 20.0f; return v; }
    inline float& hum()     { static float v = 50.0f; return v; }
    inline bool&  invalid() { static bool  v = false; return v; }
}

inline void mock_dht_set(float temp, float hum) {
    mock_dht_state::temp()    = temp;
    mock_dht_state::hum()     = hum;
    mock_dht_state::invalid() = false;
}

inline void mock_dht_set_invalid() {
    mock_dht_state::invalid() = true;
}

// Matches the DHT library interface used in ClimateManager
#define DHT11 11
#define DHT22 22

class DHT {
public:
    DHT(uint8_t, uint8_t) {}
    void  begin() {}
    float readTemperature(bool = false) {
        return mock_dht_state::invalid()
               ? std::numeric_limits<float>::quiet_NaN()
               : mock_dht_state::temp();
    }
    float readHumidity() {
        return mock_dht_state::invalid()
               ? std::numeric_limits<float>::quiet_NaN()
               : mock_dht_state::hum();
    }
};