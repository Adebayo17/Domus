#include <unity.h>
#include "mock_arduino.h"
#include "mock_ssd1306.h"
#include "ui/MenuEngine/MenuEngine.h"
#include "core/PinEntry/PinEntry.h"
#include "Config.h"

// ---------------------------------------------------------------------------
// MenuEngine tests
// ---------------------------------------------------------------------------

static int cb1Called = 0;
static int cb2Called = 0;
static int cb3Called = 0;
static int backCalled = 0;

static void cb1() { cb1Called++; }
static void cb2() { cb2Called++; }
static void cb3() { cb3Called++; }
static void cbBack() { backCalled++; }

static const MenuItem threeItems[] = {
    {"Item 1", cb1, nullptr},
    {"Item 2", cb2, nullptr},
    {"Item 3", cb3, nullptr},
};

static Adafruit_SSD1306 mockDisplay(128, 64, &Wire, -1);

static MenuEngine make_engine() {
    cb1Called = cb2Called = cb3Called = backCalled = 0;
    MenuEngine e;
    e.setDisplay(&mockDisplay);
    e.load("Test", threeItems, 3, cbBack);
    return e;
}

void test_menu_starts_at_cursor_zero() {
    auto e = make_engine();
    TEST_ASSERT_EQUAL(0, e.cursor());
}

void test_menu_down_increments_cursor() {
    auto e = make_engine();
    e.onDown();
    TEST_ASSERT_EQUAL(1, e.cursor());
}

void test_menu_up_at_top_stays() {
    auto e = make_engine();
    e.onUp();
    TEST_ASSERT_EQUAL(0, e.cursor());
}

void test_menu_down_at_bottom_stays() {
    auto e = make_engine();
    e.onDown(); e.onDown(); e.onDown(); // try to go past end
    TEST_ASSERT_EQUAL(2, e.cursor());
}

void test_menu_confirm_calls_callback() {
    auto e = make_engine();
    e.onDown(); // cursor=1
    e.onConfirm();
    TEST_ASSERT_EQUAL(1, cb2Called);
}

void test_menu_back_calls_onback() {
    auto e = make_engine();
    e.onBack();
    TEST_ASSERT_EQUAL(1, backCalled);
}

void test_menu_item_count() {
    auto e = make_engine();
    TEST_ASSERT_EQUAL(3, e.itemCount());
}

void test_menu_has_menu_true_when_loaded() {
    auto e = make_engine();
    TEST_ASSERT_TRUE(e.hasMenu());
}

void test_menu_has_menu_false_when_empty() {
    MenuEngine e;
    e.setDisplay(&mockDisplay);
    TEST_ASSERT_FALSE(e.hasMenu());
}

void test_menu_reload_resets_cursor() {
    auto e = make_engine();
    e.onDown(); e.onDown(); // cursor=2
    e.load("New", threeItems, 3, nullptr);
    TEST_ASSERT_EQUAL(0, e.cursor());
}

// ---------------------------------------------------------------------------
// PinEntry tests
// ---------------------------------------------------------------------------

void test_pin_pending_initially() {
    PinEntry p("1234");
    p.reset();
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::PENDING),
                      static_cast<uint8_t>(p.result()));
}

void test_pin_correct_sequence() {
    PinEntry p("1234");
    p.reset();
    p.feed('1'); p.feed('2'); p.feed('3');
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::PENDING),
                      static_cast<uint8_t>(p.result()));
    PinResult r = p.feed('4');
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::CORRECT),
                      static_cast<uint8_t>(r));
}

void test_pin_wrong_sequence() {
    PinEntry p("1234");
    p.reset();
    p.feed('1'); p.feed('2'); p.feed('3'); p.feed('9');
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::WRONG),
                      static_cast<uint8_t>(p.result()));
}

void test_pin_cancel_with_star() {
    PinEntry p("1234");
    p.reset();
    p.feed('1');
    PinResult r = p.feed('*');
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::CANCELLED),
                      static_cast<uint8_t>(r));
}

void test_pin_digit_count_increments() {
    PinEntry p("1234");
    p.reset();
    p.feed('1'); p.feed('2');
    TEST_ASSERT_EQUAL(2, p.digitCount());
}

void test_pin_non_digit_ignored() {
    PinEntry p("1234");
    p.reset();
    p.feed('A'); // not a digit
    TEST_ASSERT_EQUAL(0, p.digitCount());
}

void test_pin_reset_clears_state() {
    PinEntry p("1234");
    p.reset();
    p.feed('1'); p.feed('2');
    p.reset();
    TEST_ASSERT_EQUAL(0, p.digitCount());
    TEST_ASSERT_EQUAL(static_cast<uint8_t>(PinResult::PENDING),
                      static_cast<uint8_t>(p.result()));
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_menu_starts_at_cursor_zero);
    RUN_TEST(test_menu_down_increments_cursor);
    RUN_TEST(test_menu_up_at_top_stays);
    RUN_TEST(test_menu_down_at_bottom_stays);
    RUN_TEST(test_menu_confirm_calls_callback);
    RUN_TEST(test_menu_back_calls_onback);
    RUN_TEST(test_menu_item_count);
    RUN_TEST(test_menu_has_menu_true_when_loaded);
    RUN_TEST(test_menu_has_menu_false_when_empty);
    RUN_TEST(test_menu_reload_resets_cursor);
    RUN_TEST(test_pin_pending_initially);
    RUN_TEST(test_pin_correct_sequence);
    RUN_TEST(test_pin_wrong_sequence);
    RUN_TEST(test_pin_cancel_with_star);
    RUN_TEST(test_pin_digit_count_increments);
    RUN_TEST(test_pin_non_digit_ignored);
    RUN_TEST(test_pin_reset_clears_state);

    return UNITY_END();
}

