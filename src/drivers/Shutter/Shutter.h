#ifndef SHUTTER_H
#define SHUTTER_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

// Number of steps to open/close the shutter.
// Tune this value based on your specific hardware and requirements.
#ifdef DOMUS_DEBUG
    static constexpr uint16_t SHUTTER_STEPS_PER_ACTION = 64;
#else
    static constexpr uint16_t SHUTTER_STEPS_PER_ACTION = 512;
#endif

// Delay between each step in microseconds (no-blocking: uses micros()).
// 28BYJ-48 minimum reliable step period ~= 1000 µs (1 ms).
#ifdef DOMUS_DEBUG
    static constexpr uint16_t SHUTTER_STEP_DELAY_US = 10000;  // 5ms en simulation
#else
    static constexpr uint16_t SHUTTER_STEP_DELAY_US = 1200;  // 1.2ms sur vrai hardware
#endif

// Logical position of the shutter
enum class ShutterState : uint8_t {
    SHUTTER_CLOSED  = 0,
    SHUTTER_OPEN    = 1,
    SHUTTER_MOVING  = 2
};


class Shutter {
    private:
        static constexpr uint8_t STEP_COUNT = 8;
        static const uint8_t _stepSequence[STEP_COUNT][4];

        uint8_t _pins[4];

        // State Machine
        ShutterState    _state;
        bool            _movingForward;     // true: opening, false: closing
        uint16_t        _stepsRemaining;
        uint8_t         _currentStep;
        unsigned long   _lastStepTime;      // micros() timestamp of the last step taken

        void _applyStep();
        void _releaseCoils();               // de-energize all coils when done
        void _startMove(bool forward);
    
    public:
        Shutter(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4);

        // Call once in setup()
        void init();

        // Call every loop() iteration - drives the stepper non-blocking
        void update();

        // --- Commands ---
        // Ignored if already in the target state or currently moving.
        void open();
        void close();
        void toggle();

        // Immediate stop - leaves motor energized at current position
        void stop();

        ShutterState getState() const;

        // True while the motor is physically moving
        bool isMoving() const;
};


#endif // SHUTTER_H