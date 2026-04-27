#include "Light.h"

// ---------------------------------------------------------------------------
// Constructors
// ---------------------------------------------------------------------------

Light::Light(uint8_t pin)
    : _pinR(pin), _pinG(0), _pinB(0)
    , _type(LightType::SIMPLE)
    , _isOn(false)
    , _brightness(255)
    , _colorR(255), _colorG(255), _colorB(255)
{}

Light::Light(uint8_t pinR, uint8_t pinG, uint8_t pinB)
    : _pinR(pinR), _pinG(pinG), _pinB(pinB)
    , _type(LightType::RGB)
    , _isOn(false)
    , _brightness(255)
    , _colorR(255), _colorG(255), _colorB(255)
{}


// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

void Light::init() {
    pinMode(_pinR, OUTPUT);
    analogWrite(_pinR, 0);

    if (_type == LightType::RGB) {
        pinMode(_pinG, OUTPUT);
        pinMode(_pinB, OUTPUT);
        analogWrite(_pinG, 0);
        analogWrite(_pinB, 0);
    }
    
    _isOn = false;
}


// ---------------------------------------------------------------------------
// State control
// ---------------------------------------------------------------------------

void Light::turnOn()
{
    _isOn = true;
    _applyPWM();
}


void Light::turnOff()
{
    _isOn = false;
    analogWrite(_pinR, 0);
    if (_type == LightType::RGB) {
        analogWrite(_pinG, 0);
        analogWrite(_pinB, 0);
    }
}


void Light::toggle()
{
    _isOn ? turnOff() : turnOn();
}


bool Light::getState() const
{
    return _isOn;
}


// ---------------------------------------------------------------------------
// Dimming
// ---------------------------------------------------------------------------
 
void Light::setBrightness(uint8_t value) 
{
    _brightness = value;
    if (_isOn) _applyPWM();
}


uint8_t Light::getBrightness() const 
{
    return _brightness;
}
 

// ---------------------------------------------------------------------------
// Colour (RGB only)
// ---------------------------------------------------------------------------

void Light::setColor(uint8_t r, uint8_t g, uint8_t b) 
{
    if (_type != LightType::RGB) return;
    _colorR = r;
    _colorG = g;
    _colorB = b;
    if (_isOn) _applyPWM();
}


void Light::getColor(uint8_t& r, uint8_t& g, uint8_t& b) const 
{
    if (_type != LightType::RGB) return;
    r = _colorR;
    g = _colorG;
    b = _colorB;
}


LightType Light::getType() const 
{
    return _type;
}


// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

uint8_t Light::_scale(uint8_t channel, uint8_t brightness) 
{
    return static_cast<uint8_t>(
        (static_cast<uint16_t>(channel) * brightness) / 255u
    );
}


void Light::_applyPWM() 
{
    if (_type == LightType::SIMPLE)
    {
        analogWrite(_pinR, _brightness);
    }
    else
    {
        analogWrite(_pinR, _scale(_colorR, _brightness));
        analogWrite(_pinG, _scale(_colorG, _brightness));
        analogWrite(_pinB, _scale(_colorB, _brightness));
    }
}