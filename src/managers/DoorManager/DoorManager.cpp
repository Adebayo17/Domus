#include "DoorManager.h"

DoorManager::DoorManager(uint8_t servoPin)
    : _pin(servoPin)
    , _state(DoorState::CLOSED)
    , _openTime(0)
{}

void DoorManager::init() 
{
    _servo.attach(_pin);
    _setAngle(DOOR_CLOSED_ANGLE);
    _state = DoorState::CLOSED;
}

void DoorManager::update() 
{
    if (_state != DoorState::AUTO_CLOSING) return;

    if ((millis() - _openTime) >= DOOR_AUTO_CLOSE_MS) {
        close();
    }
}

void DoorManager::open() 
{
    if (_state == DoorState::OPEN ||
        _state == DoorState::AUTO_CLOSING) return;

    _setAngle(DOOR_OPEN_ANGLE);
    _state    = DoorState::AUTO_CLOSING;
    _openTime = millis();
}

void DoorManager::close() 
{
    _setAngle(DOOR_CLOSED_ANGLE);
    _state = DoorState::CLOSED;
}

void DoorManager::toggle() 
{
    if (_state == DoorState::CLOSED) open();
    else                              close();
}

DoorState DoorManager::getState() const { return _state; }
bool      DoorManager::isOpen()   const { return _state != DoorState::CLOSED; }

unsigned long DoorManager::remainingMs() const 
{
    if (_state != DoorState::AUTO_CLOSING) return 0;
    unsigned long elapsed = millis() - _openTime;
    if (elapsed >= DOOR_AUTO_CLOSE_MS) return 0;
    return DOOR_AUTO_CLOSE_MS - elapsed;
}

void DoorManager::_setAngle(uint8_t angle) 
{
    _servo.write(angle);
}