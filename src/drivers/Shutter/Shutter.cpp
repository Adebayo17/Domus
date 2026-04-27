#include "Shutter.h"

// Half-step sequence for 28BYJ-48 (8 steps, smoother than full-step)
const uint8_t Shutter::_stepSequence[Shutter::STEP_COUNT][4] = {
    {1, 0, 0, 0},
    {1, 1, 0, 0},
    {0, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 1},
    {0, 0, 0, 1},
    {1, 0, 0, 1}
};


// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
 
Shutter::Shutter(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4)
    : _state(ShutterState::SHUTTER_CLOSED)
    , _movingForward(true)
    , _stepsRemaining(0)
    , _currentStep(0)
    , _lastStepTime(0)
{
    _pins[0] = in1;
    _pins[1] = in2;
    _pins[2] = in3;
    _pins[3] = in4;
}


// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------
 
void Shutter::init() 
{
    for (uint8_t i = 0; i < 4; i++) {
        pinMode(_pins[i], OUTPUT);
        digitalWrite(_pins[i], LOW);
    }
    _state          = ShutterState::SHUTTER_CLOSED;
    _stepsRemaining = 0;
    _currentStep    = 0;
}


// ---------------------------------------------------------------------------
// update() — call every loop(), drives the motor one step at a time
// ---------------------------------------------------------------------------
 
void Shutter::update() 
{
    if (_stepsRemaining == 0) return;
 
    // Non-blocking: only advance if enough time has elapsed
    if ((micros() - _lastStepTime) < SHUTTER_STEP_DELAY_US) return;
 
    // Advance one step in the correct direction
    if (_movingForward) {
        _currentStep = (_currentStep + 1) % STEP_COUNT;
    } else {
        _currentStep = (_currentStep + STEP_COUNT - 1) % STEP_COUNT;
    }
 
    _applyStep();
    _lastStepTime = micros();
    _stepsRemaining--;
 
    // Motion complete
    if (_stepsRemaining == 0) {
        _releaseCoils();
        _state = _movingForward ? ShutterState::SHUTTER_OPEN : ShutterState::SHUTTER_CLOSED;
    }
}


// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------
 
void Shutter::open() 
{
    // Already open or already moving in the open direction — ignore
    if (_state == ShutterState::SHUTTER_OPEN) return;
    if (_state == ShutterState::SHUTTER_MOVING && _movingForward) return;
    _startMove(true);
}


void Shutter::close() 
{
    // Already closed or already moving in the close direction — ignore
    if (_state == ShutterState::SHUTTER_CLOSED) return;
    if (_state == ShutterState::SHUTTER_MOVING && !_movingForward) return;
    _startMove(false);
}


void Shutter::toggle() 
{
    // While moving, toggle reverses the direction
    if (_state == ShutterState::SHUTTER_MOVING) {
        _movingForward = !_movingForward;
        return;
    }
    (_state == ShutterState::SHUTTER_OPEN) ? close() : open();
}


void Shutter::stop() 
{
    _stepsRemaining = 0;
    _releaseCoils();
    // Keep _state as SHUTTER_MOVING — position is unknown, caller decides what to do
    // (in practice Room::update() can call close() to re-home)
}


ShutterState Shutter::getState() const 
{
    return _state;
}


bool Shutter::isMoving() const 
{
    return _stepsRemaining > 0;
}


// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------
 
void Shutter::_startMove(bool forward) 
{
    _movingForward  = forward;
    _stepsRemaining = SHUTTER_STEPS_PER_ACTION;
    _state          = ShutterState::SHUTTER_MOVING;
    _lastStepTime   = micros();
}


void Shutter::_applyStep() 
{
    for (uint8_t i = 0; i < 4; i++) {
        digitalWrite(_pins[i], _stepSequence[_currentStep][i] ? HIGH : LOW);
    }
}


void Shutter::_releaseCoils() 
{
    for (uint8_t i = 0; i < 4; i++) {
        digitalWrite(_pins[i], LOW);
    }
}