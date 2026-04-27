#include <unity.h>
#include "mock_arduino.h"
#include "core/FieldEditor/FieldEditor.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Feed a string of chars one by one
static FieldEditorResult feed_str(FieldEditor& e, const char* s) {
    FieldEditorResult r = FieldEditorResult::EDITING;
    while (*s) r = e.feed(*s++);
    return r;
}

// Fields for time: HH MM SS
static const Field timeFields[] = {
    {"Heure (HH)", 2, 0, 23},
    {"Min   (MM)", 2, 0, 59},
    {"Sec   (SS)", 2, 0, 59},
};

// Fields for date: DD MM YYYY
static const Field dateFields[] = {
    {"Jour  (DD)", 2,  1, 31},
    {"Mois  (MM)", 2,  1, 12},
    {"Annee",      4, 2024, 2099},
};

// Fields for schedule slot: DAY(1-7) HH MM TEMP(int part) TEMP(dec)
static const Field schedFields[] = {
    {"Jour semaine", 1, 1, 7},
    {"Heure (HH)",   2, 0, 23},
    {"Minute (MM)",  2, 0, 59},
    {"Temp entier",  2, 5, 30},
};

// ---------------------------------------------------------------------------
// Basic behaviour
// ---------------------------------------------------------------------------

void test_fe_editing_initially() {
    FieldEditor e;
    e.load(timeFields, 3);
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::EDITING),
                      static_cast<uint8_t>(e.result()));
}

void test_fe_cancel_with_star() {
    FieldEditor e;
    e.load(timeFields, 3);
    e.feed('1');
    FieldEditorResult r = e.feed('*');
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::CANCELLED),
                      static_cast<uint8_t>(r));
}

void test_fe_confirmed_after_all_fields() {
    FieldEditor e;
    e.load(timeFields, 3);
    FieldEditorResult r = feed_str(e, "102345"); // 10:23:45
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::CONFIRMED),
                      static_cast<uint8_t>(r));
}

void test_fe_values_correct() {
    FieldEditor e;
    e.load(timeFields, 3);
    feed_str(e, "102345");
    TEST_ASSERT_EQUAL(10, e.getValue(0)); // HH
    TEST_ASSERT_EQUAL(23, e.getValue(1)); // MM
    TEST_ASSERT_EQUAL(45, e.getValue(2)); // SS
}

void test_fe_value_clamped_to_max() {
    FieldEditor e;
    e.load(timeFields, 3);
    feed_str(e, "99"); // hour > 23 → clamped to 23
    TEST_ASSERT_EQUAL(23, e.getValue(0));
}

void test_fe_value_clamped_to_min() {
    // Date day min=1
    FieldEditor e;
    e.load(dateFields, 3);
    feed_str(e, "00"); // day=0 → clamped to 1
    TEST_ASSERT_EQUAL(1, e.getValue(0));
}

void test_fe_field_advances_on_digit_count() {
    FieldEditor e;
    e.load(timeFields, 3);
    TEST_ASSERT_EQUAL(0, e.currentField());
    e.feed('1'); e.feed('0'); // complete HH=10
    TEST_ASSERT_EQUAL(1, e.currentField()); // now on MM
}

void test_fe_partial_value_visible() {
    FieldEditor e;
    e.load(timeFields, 3);
    e.feed('1');
    TEST_ASSERT_EQUAL(1, e.currentPartialValue());
    TEST_ASSERT_EQUAL(1, e.currentDigitCount());
}

void test_fe_hash_deletes_last_digit() {
    FieldEditor e;
    e.load(timeFields, 3);
    e.feed('1');
    e.feed('#'); // backspace
    TEST_ASSERT_EQUAL(0, e.currentDigitCount());
}

void test_fe_hash_does_nothing_on_empty() {
    FieldEditor e;
    e.load(timeFields, 3);
    e.feed('#'); // nothing to delete
    TEST_ASSERT_EQUAL(0, e.currentDigitCount());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::EDITING),
                      static_cast<uint8_t>(e.result()));
}

void test_fe_reset_clears_state() {
    FieldEditor e;
    e.load(timeFields, 3);
    feed_str(e, "10");
    e.reset();
    TEST_ASSERT_EQUAL(0, e.currentField());
    TEST_ASSERT_EQUAL(0, e.currentDigitCount());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::EDITING),
                      static_cast<uint8_t>(e.result()));
}

void test_fe_4digit_year() {
    FieldEditor e;
    e.load(dateFields, 3);
    feed_str(e, "15"); // day
    feed_str(e, "06"); // month
    feed_str(e, "2025"); // year
    TEST_ASSERT_EQUAL(2025, e.getValue(2));
}

void test_fe_schedule_slot_fields() {
    FieldEditor e;
    e.load(schedFields, 4);
    // Day=1(Mon) HH=08 MM=00 Temp=21
    FieldEditorResult r = feed_str(e, "1080021");
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(FieldEditorResult::CONFIRMED),
                      static_cast<uint8_t>(r));
    TEST_ASSERT_EQUAL(1,  e.getValue(0)); // day
    TEST_ASSERT_EQUAL(8,  e.getValue(1)); // hour
    TEST_ASSERT_EQUAL(0,  e.getValue(2)); // minute
    TEST_ASSERT_EQUAL(21, e.getValue(3)); // temp
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_fe_editing_initially);
    RUN_TEST(test_fe_cancel_with_star);
    RUN_TEST(test_fe_confirmed_after_all_fields);
    RUN_TEST(test_fe_values_correct);
    RUN_TEST(test_fe_value_clamped_to_max);
    RUN_TEST(test_fe_value_clamped_to_min);
    RUN_TEST(test_fe_field_advances_on_digit_count);
    RUN_TEST(test_fe_partial_value_visible);
    RUN_TEST(test_fe_hash_deletes_last_digit);
    RUN_TEST(test_fe_hash_does_nothing_on_empty);
    RUN_TEST(test_fe_reset_clears_state);
    RUN_TEST(test_fe_4digit_year);
    RUN_TEST(test_fe_schedule_slot_fields);
    return UNITY_END();
}