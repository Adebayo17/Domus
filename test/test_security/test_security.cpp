#include <unity.h>
#include "mock_arduino.h"
#include "mock_tone.h"
#include "managers/SecurityManager/SecurityManager.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Runs update() long enough to finish the entire doorbell melody
static void run_melody_to_end(SecurityManager& sm, uint32_t maxMs = 10000UL) {
    uint32_t elapsed = 0;
    while (sm.isPlaying() && elapsed < maxMs) {
        mock_advance_ms(10);
        elapsed += 10;
        sm.update();
    }
}

// ---------------------------------------------------------------------------
// Initial state
// ---------------------------------------------------------------------------

void test_security_not_playing_initially() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    TEST_ASSERT_FALSE(sm.isPlaying());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(MelodyId::NONE),
                      static_cast<uint8_t>(sm.currentMelody()));
}

// ---------------------------------------------------------------------------
// Play / stop
// ---------------------------------------------------------------------------

void test_security_play_sets_playing() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    TEST_ASSERT_TRUE(sm.isPlaying());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(MelodyId::DOORBELL),
                      static_cast<uint8_t>(sm.currentMelody()));
}

void test_security_stop_clears_state() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    sm.stop();
    TEST_ASSERT_FALSE(sm.isPlaying());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(MelodyId::NONE),
                      static_cast<uint8_t>(sm.currentMelody()));
}

void test_security_play_interrupts_current() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    sm.play(MelodyId::ALARM);
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(MelodyId::ALARM),
                      static_cast<uint8_t>(sm.currentMelody()));
}

// ---------------------------------------------------------------------------
// Non-blocking behaviour
// ---------------------------------------------------------------------------

void test_security_update_does_nothing_when_stopped() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.update(); // must not crash or change state
    TEST_ASSERT_FALSE(sm.isPlaying());
    TEST_ASSERT_EQUAL(0, mock_tone_state::callCount());
}

void test_security_first_note_played_after_update() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    sm.update(); // first update → tone() called
    TEST_ASSERT_TRUE(mock_tone_state::active());
    TEST_ASSERT_GREATER_THAN(0, mock_tone_state::frequency());
}

void test_security_note_does_not_advance_before_duration() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    sm.update();
    uint16_t firstFreq = mock_tone_state::frequency();

    // Advance less than note duration (200ms for first doorbell note)
    mock_advance_ms(100);
    sm.update();
    TEST_ASSERT_EQUAL(firstFreq, mock_tone_state::frequency());
}

void test_security_doorbell_completes_and_stops() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::DOORBELL);
    run_melody_to_end(sm);
    TEST_ASSERT_FALSE(sm.isPlaying());
}

void test_security_alarm_completes_and_stops() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::ALARM);
    run_melody_to_end(sm, 15000UL);
    TEST_ASSERT_FALSE(sm.isPlaying());
}

void test_security_custom_completes_and_stops() {
    mock_reset(); mock_tone_reset();
    SecurityManager sm(6);
    sm.init();
    sm.play(MelodyId::CUSTOM);
    run_melody_to_end(sm, 30000UL);
    TEST_ASSERT_FALSE(sm.isPlaying());
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_security_not_playing_initially);
    RUN_TEST(test_security_play_sets_playing);
    RUN_TEST(test_security_stop_clears_state);
    RUN_TEST(test_security_play_interrupts_current);
    RUN_TEST(test_security_update_does_nothing_when_stopped);
    RUN_TEST(test_security_first_note_played_after_update);
    RUN_TEST(test_security_note_does_not_advance_before_duration);
    RUN_TEST(test_security_doorbell_completes_and_stops);
    RUN_TEST(test_security_alarm_completes_and_stops);
    RUN_TEST(test_security_custom_completes_and_stops);

    return UNITY_END();
}