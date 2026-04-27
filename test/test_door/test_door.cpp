#include <unity.h>
#include "mock_arduino.h"
#include "mock_servo.h"
#include "managers/DoorManager/DoorManager.h"

void test_door_closed_by_default() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::CLOSED),
                      static_cast<uint8_t>(d.getState()));
    TEST_ASSERT_FALSE(d.isOpen());
}

void test_door_open_sets_state() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    TEST_ASSERT_TRUE(d.isOpen());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::AUTO_CLOSING),
                      static_cast<uint8_t>(d.getState()));
}

void test_door_open_sets_servo_angle() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    TEST_ASSERT_EQUAL(DOOR_OPEN_ANGLE, mock_servo_state::angle());
}

void test_door_close_sets_closed_state() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    d.close();
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::CLOSED),
                      static_cast<uint8_t>(d.getState()));
    TEST_ASSERT_EQUAL(DOOR_CLOSED_ANGLE, mock_servo_state::angle());
}

void test_door_auto_close_after_timeout() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::AUTO_CLOSING),
                      static_cast<uint8_t>(d.getState()));

    // Advance past auto-close timeout
    mock_advance_ms(DOOR_AUTO_CLOSE_MS + 100);
    d.update();

    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::CLOSED),
                      static_cast<uint8_t>(d.getState()));
}

void test_door_no_auto_close_before_timeout() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();

    mock_advance_ms(DOOR_AUTO_CLOSE_MS - 500);
    d.update();

    TEST_ASSERT_TRUE(d.isOpen());
}

void test_door_remaining_ms_decreases() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();

    mock_advance_ms(1000);
    d.update();

    unsigned long rem = d.remainingMs();
    unsigned long expected = DOOR_AUTO_CLOSE_MS - 1000;

    TEST_ASSERT_UINT_WITHIN(50, expected, rem); // ±50ms
    TEST_ASSERT_GREATER_OR_EQUAL(0UL, rem);
}

void test_door_remaining_ms_zero_when_closed() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    TEST_ASSERT_EQUAL(0UL, d.remainingMs());
}

void test_door_toggle_opens_when_closed() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.toggle();
    TEST_ASSERT_TRUE(d.isOpen());
}

void test_door_toggle_closes_when_open() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    d.toggle();
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(DoorState::CLOSED),
                      static_cast<uint8_t>(d.getState()));
}

void test_door_open_ignored_if_already_open() {
    mock_reset(); mock_servo_reset();
    DoorManager d(4);
    d.init();
    d.open();
    mock_advance_ms(2000);
    d.open(); // should be ignored — already AUTO_CLOSING
    // Timer should NOT have reset — remaining should be ~3s not ~5s
    TEST_ASSERT_LESS_THAN(DOOR_AUTO_CLOSE_MS, d.remainingMs() + 100);
    TEST_ASSERT_LESS_OR_EQUAL(DOOR_AUTO_CLOSE_MS - 2000 + 100, d.remainingMs());
}


// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_door_closed_by_default);
    RUN_TEST(test_door_open_sets_state);
    RUN_TEST(test_door_open_sets_servo_angle);
    RUN_TEST(test_door_close_sets_closed_state);
    RUN_TEST(test_door_auto_close_after_timeout);
    RUN_TEST(test_door_no_auto_close_before_timeout);
    RUN_TEST(test_door_remaining_ms_decreases);
    RUN_TEST(test_door_remaining_ms_zero_when_closed);
    RUN_TEST(test_door_toggle_opens_when_closed);
    RUN_TEST(test_door_toggle_closes_when_open);
    RUN_TEST(test_door_open_ignored_if_already_open);
    return UNITY_END();
}