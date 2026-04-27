#include "SecurityManager.h"
#ifndef ARDUINO
    #include "mock_tone.h"
#endif

// ---------------------------------------------------------------------------
// Melody definitions
// duration unit: ms
// isTie=true → no 50ms silence gap between this note and the next
// ---------------------------------------------------------------------------

// 1. Doorbell — friendly two-tone chime (ding-dong)
const Note SecurityManager::_doorbell[] = {
    {NOTE_G5, 200, false},
    {NOTE_E5, 400, false},
    {NOTE_REST, 150, false},
    {NOTE_E5, 200, false},
    {NOTE_C5, 500, false},
};
const uint16_t SecurityManager::_doorbellLen =
    sizeof(_doorbell) / sizeof(Note);

// 2. Custom melody — from original SUPINFOME project (Baroque-style)
const Note SecurityManager::_custom[] = {
    {NOTE_G4, 300, false}, {NOTE_D4, 100, false},
    {NOTE_G4, 300, false}, {NOTE_D4, 100, false},
    {NOTE_G4, 100, false}, {NOTE_D4, 100, false},
    {NOTE_G4, 100, false}, {NOTE_B4, 100, false},
    {NOTE_D5, 400, false},
    {NOTE_C5, 300, false}, {NOTE_A4, 100, false},
    {NOTE_C5, 300, false}, {NOTE_A4, 100, false},
    {NOTE_C5, 100, false}, {NOTE_A4, 100, false},
    {NOTE_FS4,100, false}, {NOTE_A4, 100, false},
    {NOTE_D4, 400, false},
    {NOTE_G4, 200, false}, {NOTE_G4, 200, true},
    {NOTE_G4, 100, false}, {NOTE_B4, 100, false},
    {NOTE_A4, 100, false}, {NOTE_G4, 100, false},
    {NOTE_G4, 100, false}, {NOTE_FS4,100, false},
    {NOTE_FS4,200, true},  {NOTE_FS4,100, false},
    {NOTE_A4, 100, false}, {NOTE_C5, 100, false},
    {NOTE_FS4,100, false},
};
const uint16_t SecurityManager::_customLen =
    sizeof(_custom) / sizeof(Note);

// 3. Alarm — urgent repeating beeps (3 short + pause, repeats 4 times)
const Note SecurityManager::_alarm[] = {
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 300, false},
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 300, false},
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 80,  false},
    {NOTE_A4, 100, false}, {NOTE_REST, 300, false},
    {NOTE_E5, 600, false}, {NOTE_REST, 400, false},
};
const uint16_t SecurityManager::_alarmLen =
    sizeof(_alarm) / sizeof(Note);

// ---------------------------------------------------------------------------
// Constructor / init
// ---------------------------------------------------------------------------

SecurityManager::SecurityManager(uint8_t buzzerPin)
    : _pin(buzzerPin)
    , _currentId(MelodyId::NONE)
    , _playing(false)
    , _waitingSilence(false)
    , _noteIndex(0)
    , _noteStartTime(0)
{}

void SecurityManager::init() {
    pinMode(_pin, OUTPUT);
    noTone(_pin);
}

// ---------------------------------------------------------------------------
// Control
// ---------------------------------------------------------------------------

void SecurityManager::play(MelodyId id) {
    if (id == MelodyId::NONE) { stop(); return; }
    _currentId       = id;
    _noteIndex       = 0;
    _playing         = true;
    _waitingSilence  = false;
    _noteStartTime   = millis();
}

void SecurityManager::stop() {
    _playing   = false;
    _currentId = MelodyId::NONE;
    noTone(_pin);
}

bool     SecurityManager::isPlaying()       const { return _playing; }
MelodyId SecurityManager::currentMelody()   const { return _currentId; }

// ---------------------------------------------------------------------------
// update() — non-blocking state machine, call every loop()
// ---------------------------------------------------------------------------

void SecurityManager::update() {
    if (!_playing) return;

    uint16_t    melodyLen = 0;
    const Note* melody    = _getMelody(melodyLen);
    if (!melody || _noteIndex >= melodyLen) { stop(); return; }

    unsigned long now     = millis();
    const Note&   current = melody[_noteIndex];

    if (_waitingSilence) {
        // Inter-note gap of 50ms
        if ((now - _noteStartTime) >= 50UL) {
            _waitingSilence = false;
            _noteIndex++;
            _noteStartTime  = millis();
        }
        return;
    }

    // Play the note (or silence)
    if (current.frequency == NOTE_REST) {
        noTone(_pin);
    } else {
        tone(_pin, current.frequency);
    }

    // Check if note duration has elapsed
    if ((now - _noteStartTime) >= current.duration) {
        noTone(_pin);
        if (current.isTie) {
            // Tied note: no gap, advance directly
            _noteIndex++;
            _noteStartTime = millis();
        } else {
            // Normal note: insert 50ms silence
            _waitingSilence = true;
            _noteStartTime  = millis();
        }
    }
}

// ---------------------------------------------------------------------------
// Private
// ---------------------------------------------------------------------------

const Note* SecurityManager::_getMelody(uint16_t& outLen) const {
    switch (_currentId) {
        case MelodyId::DOORBELL: outLen = _doorbellLen; return _doorbell;
        case MelodyId::CUSTOM:   outLen = _customLen;   return _custom;
        case MelodyId::ALARM:    outLen = _alarmLen;    return _alarm;
        default:                 outLen = 0;             return nullptr;
    }
}