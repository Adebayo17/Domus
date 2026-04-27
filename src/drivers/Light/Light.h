#ifndef LIGHT_H
#define LIGHT_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

enum class LightType : uint8_t {
    SIMPLE,     // ON/OFF + PWM dimming (1 pin)
    RGB         // ON/OFF + PWM dimming + RGB color (3 pins)
};


class Light
{
    private:
        uint8_t     _pinR, _pinG, _pinB;
        LightType   _type;
        bool        _isOn;
        uint8_t     _brightness;
        uint8_t     _colorR, _colorG, _colorB;

        // Applies current color x brightness to the PWM pins
        // Called whenever state, brightness or color changs while on.
        void _applyPWM();

        // Computes a single channel value: (channel * brightness) / 255
        // Uses uint16_t intermediate to prevent uint8_t overflow.
        static uint8_t _scale(uint8_t channel, uint8_t brighness);
    

    public:
        // Simple Light (1 PWM pin)
        explicit Light(uint8_t pin);

        // RGB Light (3 PWM pins)
        Light(uint8_t pinR, uint8_t pinG, uint8_t pinB);

        // Call once in setup() - configures pins and ensures light is off
        void init();

        // --- State control ---
        void turnOn();
        void turnOff();
        void toggle();
        bool getState() const;

        // --- Dimming control ---
        void    setBrightness(uint8_t brightness); 
        uint8_t getBrightness() const;

        // --- Color control (RGB only) ---
        void setColor(uint8_t r, uint8_t g, uint8_t b);
        void getColor(uint8_t &r, uint8_t &g, uint8_t &b) const;

        LightType getType() const;
};


#endif // LIGHT_H