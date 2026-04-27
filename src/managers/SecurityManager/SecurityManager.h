#ifndef SECURITYMANAGER_H
#define SECURITYMANAGER_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif

// ---------------------------------------------------------------------------
// Note structure
// ---------------------------------------------------------------------------

struct Note {
    uint16_t frequency;  // Hz — 0 = silence
    uint16_t duration;   // ms
    bool     isTie;      // true = no silence gap after this note
};

// ---------------------------------------------------------------------------
// Melody IDs
// ---------------------------------------------------------------------------

enum class MelodyId : uint8_t {
    NONE      = 0,
    DOORBELL  = 1,   // short friendly chime
    CUSTOM    = 2,   // personalized melody 
    ALARM     = 3    // intrusion alert — repeating urgent beeps
};


// ---------------------------------------------------------------------------
// SecurityManager
// ---------------------------------------------------------------------------

class SecurityManager 
{
    private:
        uint8_t   _pin;
        MelodyId  _currentId;
        bool      _playing;
        bool      _waitingSilence;    // true = in inter-note gap (50ms)
        uint16_t  _noteIndex;
        unsigned long _noteStartTime;

        // Melody tables — stored in Flash (PROGMEM on AVR)
        static const Note _doorbell[];
        static const Note _custom[];
        static const Note _alarm[];

        static const uint16_t _doorbellLen;
        static const uint16_t _customLen;
        static const uint16_t _alarmLen;

        // Returns pointer + length for the active melody
        const Note* _getMelody(uint16_t& outLen) const;
    
    public:
        explicit SecurityManager(uint8_t buzzerPin);

        // Call once in setup()
        void init();

        // Call every loop() — drives melody playback non-blocking
        void update();

        // Start playing a melody — interrupts any currently playing melody
        void play(MelodyId id);

        // Stop immediately
        void stop();

        bool isPlaying()      const;
        MelodyId currentMelody() const;
};

// ---------------------------------------------------------------------------
// Note frequency constants
// ---------------------------------------------------------------------------

static constexpr uint16_t NOTE_C4  = 262;
static constexpr uint16_t NOTE_D4  = 294;
static constexpr uint16_t NOTE_E4  = 330;
static constexpr uint16_t NOTE_F4  = 349;
static constexpr uint16_t NOTE_FS4 = 370;
static constexpr uint16_t NOTE_G4  = 392;
static constexpr uint16_t NOTE_A4  = 440;
static constexpr uint16_t NOTE_B4  = 494;
static constexpr uint16_t NOTE_C5  = 523;
static constexpr uint16_t NOTE_D5  = 587;
static constexpr uint16_t NOTE_E5  = 659;
static constexpr uint16_t NOTE_G5  = 784;
static constexpr uint16_t NOTE_REST = 0;

#endif // SECURITYMANAGER_H