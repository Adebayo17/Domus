#include "Room.h"
#include <string.h>

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------

Room::Room(const char* name,
           Light*      light,
           Shutter*    shutter,
           Button*     btnLight,
           Button*     btnOpen,
           Button*     btnClose)
    : _light(light)
    , _shutter(shutter)
    , _btnLight(btnLight)
    , _btnOpen(btnOpen)
    , _btnClose(btnClose)
{
    // Safe copy — always null-terminated, no dynamic allocation
    strncpy(_name, name, ROOM_NAME_MAX);
    _name[ROOM_NAME_MAX] = '\0';
}

// ---------------------------------------------------------------------------
// Init — call once in setup()
// ---------------------------------------------------------------------------

void Room::init() 
{
    if (_light)    _light->init();
    if (_shutter)  _shutter->init();
    if (_btnLight) _btnLight->init();
    if (_btnOpen)  _btnOpen->init();
    if (_btnClose) _btnClose->init();
}


// ---------------------------------------------------------------------------
// Update — call every loop()
// ---------------------------------------------------------------------------

void Room::update() 
{
    // 1. Wall button: toggle light on rising edge
    if (_btnLight && _btnLight->update()) {
        _light->toggle();
    }

    // 2. Shutter buttons — only if shutter exists
    if (_shutter) {
        if (_btnOpen && _btnOpen->update()) {
            #ifdef ARDUINO
                Serial.print(getName());
                Serial.println(" : OPEN SHUTTER");
            #endif
            _shutter->open();
        }

        if (_btnClose && _btnClose->update()) {
            #ifdef ARDUINO
                Serial.print(getName());
                Serial.println(" : CLOSE SHUTTER");
            #endif
            _shutter->close();
        }

        // 3. Advance stepper motor — must be called every loop()
        _shutter->update();
    }
}


// ---------------------------------------------------------------------------
// Light passthrough
// ---------------------------------------------------------------------------

void Room::lightOn()  
{ 
    if (_light) _light->turnOn(); 
}

void Room::lightOff() 
{ 
    if (_light) _light->turnOff(); 
}

void Room::lightToggle() 
{
    if (_light) _light->toggle();
}

void Room::setLightBrightness(uint8_t value) 
{
    if (_light) _light->setBrightness(value);
}

void Room::setLightColor(uint8_t r, uint8_t g, uint8_t b) 
{
    if (_light) _light->setColor(r, g, b);
}

bool Room::isLightOn() const 
{
    return _light ? _light->getState() : false;
}

Light* Room::getLight() const 
{
    return _light;
}


// ---------------------------------------------------------------------------
// Shutter passthrough
// ---------------------------------------------------------------------------

void Room::shutterOpen() 
{
    if (_shutter) _shutter->open();
}

void Room::shutterClose() 
{
    if (_shutter) _shutter->close();
}

void Room::shutterToggle() 
{
    if (_shutter) _shutter->toggle();
}

ShutterState Room::getShutterState() const 
{
    return _shutter ? _shutter->getState() : ShutterState::SHUTTER_CLOSED;
}

bool Room::hasShutter() const 
{
    return _shutter != nullptr;
}

Shutter* Room::getShutter() const 
{
    return _shutter;
}

// ---------------------------------------------------------------------------
// Identity
// ---------------------------------------------------------------------------

const char* Room::getName() const {
    return _name;
}