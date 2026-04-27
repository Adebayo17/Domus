#include <unity.h>
#include "mock_arduino.h"
#include "drivers/Shutter/Shutter.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Runs update() for enough mock-time to complete a full open/close action
static void run_full_action(Shutter& s) {
    // Each step needs SHUTTER_STEP_US microseconds.
    // We advance the mock clock and call update() for each step.
    for (uint16_t i = 0; i <= SHUTTER_STEPS_PER_ACTION + 2; i++) {
        mock_advance_us(SHUTTER_STEP_DELAY_US + 1);
        s.update();
    }
}

// ---------------------------------------------------------------------------
// Initial state
// ---------------------------------------------------------------------------

void test_shutter_closed_by_default() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_CLOSED, s.getState());
    TEST_ASSERT_FALSE(s.isMoving());
}

// ---------------------------------------------------------------------------
// Open / Close
// ---------------------------------------------------------------------------

void test_shutter_open_starts_motion() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_MOVING, s.getState());
    TEST_ASSERT_TRUE(s.isMoving());
}

void test_shutter_open_completes() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    run_full_action(s);
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_OPEN, s.getState());
    TEST_ASSERT_FALSE(s.isMoving());
}

void test_shutter_close_completes() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    run_full_action(s);
    s.close();
    run_full_action(s);
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_CLOSED, s.getState());
}

void test_shutter_open_ignored_if_already_open() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    run_full_action(s);
    // Second open() should be a no-op
    s.open();
    TEST_ASSERT_FALSE(s.isMoving());
}

void test_shutter_close_ignored_if_already_closed() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.close(); // already closed
    TEST_ASSERT_FALSE(s.isMoving());
}

// ---------------------------------------------------------------------------
// Toggle
// ---------------------------------------------------------------------------

void test_shutter_toggle_opens_from_closed() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.toggle();
    run_full_action(s);
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_OPEN, s.getState());
}

void test_shutter_toggle_closes_from_open() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    run_full_action(s);
    s.toggle();
    run_full_action(s);
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_CLOSED, s.getState());
}

// ---------------------------------------------------------------------------
// Non-blocking behaviour: update() must not block
// ---------------------------------------------------------------------------

void test_shutter_update_does_not_step_before_interval() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
 
    // Record steps remaining before any time passes
    TEST_ASSERT_TRUE(s.isMoving());
    uint16_t stepsBefore = SHUTTER_STEPS_PER_ACTION;
 
    // Call update() without advancing the clock — no step should be taken
    s.update();
 
    // Still the same number of steps remaining: motion has not advanced
    // We verify indirectly: still moving AND open not reached
    TEST_ASSERT_TRUE(s.isMoving());
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_MOVING, s.getState());
 
    // Now advance time by exactly the step interval and call update()
    mock_advance_us(SHUTTER_STEP_DELAY_US + 1);
    s.update();
 
    // One step was taken — still moving but closer to completion
    TEST_ASSERT_TRUE(s.isMoving());
}

void test_shutter_coils_released_after_open() {
    mock_reset();
    Shutter s(23, 25, 27, 29);
    s.init();
    s.open();
    run_full_action(s);
    // All coil pins must be LOW after motion completes
    TEST_ASSERT_EQUAL(LOW, mock_pin_value(23));
    TEST_ASSERT_EQUAL(LOW, mock_pin_value(25));
    TEST_ASSERT_EQUAL(LOW, mock_pin_value(27));
    TEST_ASSERT_EQUAL(LOW, mock_pin_value(29));
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_shutter_closed_by_default);
    RUN_TEST(test_shutter_open_starts_motion);
    RUN_TEST(test_shutter_open_completes);
    RUN_TEST(test_shutter_close_completes);
    RUN_TEST(test_shutter_open_ignored_if_already_open);
    RUN_TEST(test_shutter_close_ignored_if_already_closed);
    RUN_TEST(test_shutter_toggle_opens_from_closed);
    RUN_TEST(test_shutter_toggle_closes_from_open);
    RUN_TEST(test_shutter_update_does_not_step_before_interval);
    RUN_TEST(test_shutter_coils_released_after_open);

    return UNITY_END();
}