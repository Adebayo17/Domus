#include <unity.h>
#include "mock_arduino.h"
#include "mock_rtclib.h"
#include "managers/TimeManager/TimeManager.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static void reset_rtc() {
    mock_rtc_set_found();
    mock_rtc_set(2024, 6, 15, 10, 30, 45, 6); // Saturday
    mock_rtc_state::wasAdjusted() = false;
}

// ---------------------------------------------------------------------------
// Init behaviour
// ---------------------------------------------------------------------------

void test_rtc_found_init_ok() {
    reset_rtc();
    TimeManager tm;
    tm.init();
    TEST_ASSERT_TRUE(tm.isRtcFound());
}

void test_rtc_not_found_init_graceful() {
    mock_rtc_set_not_found();
    TimeManager tm;
    tm.init();
    TEST_ASSERT_FALSE(tm.isRtcFound());
    mock_rtc_set_found();
}

void test_invalid_clock_adjusted_to_compile_time() {
    mock_rtc_set_found();
    // Year < 2024 → considered invalid
    mock_rtc_set(2000, 1, 1, 0, 0, 0);
    TimeManager tm;
    tm.init();
    TEST_ASSERT_TRUE(mock_rtc_state::wasAdjusted());
}

void test_valid_clock_not_adjusted() {
    reset_rtc();
    TimeManager tm;
    tm.init();
    TEST_ASSERT_FALSE(mock_rtc_state::wasAdjusted());
}

// ---------------------------------------------------------------------------
// Getters
// ---------------------------------------------------------------------------

void test_get_hour() {
    reset_rtc();
    TimeManager tm; tm.init();
    TEST_ASSERT_EQUAL(10, tm.getHour());
}

void test_get_minute() {
    reset_rtc();
    TimeManager tm; tm.init();
    TEST_ASSERT_EQUAL(30, tm.getMinute());
}

void test_get_second() {
    reset_rtc();
    TimeManager tm; tm.init();
    TEST_ASSERT_EQUAL(45, tm.getSecond());
}

void test_get_day_of_week() {
    reset_rtc();
    TimeManager tm; tm.init();
    TEST_ASSERT_EQUAL(6, tm.getDayOfWeek()); // Saturday
}

// ---------------------------------------------------------------------------
// String formatting
// ---------------------------------------------------------------------------

void test_time_string_format() {
    reset_rtc();
    TimeManager tm; tm.init();
    char buf[10];
    tm.getTimeString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("10:30:45", buf);
}

void test_date_string_format() {
    reset_rtc();
    TimeManager tm; tm.init();
    char buf[12];
    tm.getDateString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("15/06/2024", buf);
}

void test_time_string_fallback_when_no_rtc() {
    mock_rtc_set_not_found();
    TimeManager tm; tm.init();
    char buf[10];
    tm.getTimeString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("--:--:--", buf);
    mock_rtc_set_found();
}

void test_date_string_fallback_when_no_rtc() {
    mock_rtc_set_not_found();
    TimeManager tm; tm.init();
    char buf[12];
    tm.getDateString(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("--/--/----", buf);
    mock_rtc_set_found();
}

// ---------------------------------------------------------------------------
// Setter
// ---------------------------------------------------------------------------

void test_set_datetime_updates_rtc() {
    reset_rtc();
    TimeManager tm; tm.init();
    tm.setDateTime(2025, 3, 20, 8, 0, 0);
    TEST_ASSERT_EQUAL(2025, tm.getYear());
    TEST_ASSERT_EQUAL(3,    tm.getMonth());
    TEST_ASSERT_EQUAL(20,   tm.getDay());
    TEST_ASSERT_EQUAL(8,    tm.getHour());
}

void test_set_datetime_ignored_when_no_rtc() {
    mock_rtc_set_not_found();
    TimeManager tm; tm.init();
    // Must not crash
    tm.setDateTime(2025, 1, 1, 12, 0, 0);
    mock_rtc_set_found();
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_rtc_found_init_ok);
    RUN_TEST(test_rtc_not_found_init_graceful);
    RUN_TEST(test_invalid_clock_adjusted_to_compile_time);
    RUN_TEST(test_valid_clock_not_adjusted);
    RUN_TEST(test_get_hour);
    RUN_TEST(test_get_minute);
    RUN_TEST(test_get_second);
    RUN_TEST(test_get_day_of_week);
    RUN_TEST(test_time_string_format);
    RUN_TEST(test_date_string_format);
    RUN_TEST(test_time_string_fallback_when_no_rtc);
    RUN_TEST(test_date_string_fallback_when_no_rtc);
    RUN_TEST(test_set_datetime_updates_rtc);
    RUN_TEST(test_set_datetime_ignored_when_no_rtc);

    return UNITY_END();
}