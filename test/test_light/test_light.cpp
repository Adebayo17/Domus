#include <unity.h>
#include "mock_arduino.h"
#include "drivers/Light/Light.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Returns last value written to a given pin via analogWrite / digitalWrite
extern int mock_pin_value(uint8_t pin);
extern void mock_reset();

// ---------------------------------------------------------------------------
// Light — SIMPLE
// ---------------------------------------------------------------------------

void test_simple_off_by_default() {
    mock_reset();
    Light l(9);
    l.init();
    TEST_ASSERT_FALSE(l.getState());
}

void test_simple_turn_on_full_brightness() {
    mock_reset();
    Light l(9);
    l.init();
    l.turnOn();
    TEST_ASSERT_TRUE(l.getState());
    TEST_ASSERT_EQUAL(255, mock_pin_value(9));
}

void test_simple_turn_off_writes_zero() {
    mock_reset();
    Light l(9);
    l.init();
    l.turnOn();
    l.turnOff();
    TEST_ASSERT_FALSE(l.getState());
    TEST_ASSERT_EQUAL(0, mock_pin_value(9));
}

void test_simple_toggle() {
    mock_reset();
    Light l(9);
    l.init();
    l.turnOn();
    l.toggle();
    TEST_ASSERT_FALSE(l.getState());
    l.toggle();
    TEST_ASSERT_TRUE(l.getState());
}

void test_simple_set_brightness_while_on() {
    mock_reset();
    Light l(9);
    l.init();
    l.turnOn();
    l.setBrightness(128);
    TEST_ASSERT_EQUAL(128, mock_pin_value(9));
}

void test_simple_set_brightness_while_off_does_not_turn_on() {
    mock_reset();
    Light l(9);
    l.init();
    l.setBrightness(100);
    TEST_ASSERT_FALSE(l.getState());
    TEST_ASSERT_EQUAL(0, mock_pin_value(9));
}

// ---------------------------------------------------------------------------
// Light — RGB
// ---------------------------------------------------------------------------

void test_rgb_off_by_default() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    TEST_ASSERT_FALSE(l.getState());
    TEST_ASSERT_EQUAL(LightType::RGB, l.getType());
}

void test_rgb_turn_on_white_full_brightness() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.setColor(255, 255, 255);
    l.turnOn();
    TEST_ASSERT_EQUAL(255, mock_pin_value(5));
    TEST_ASSERT_EQUAL(255, mock_pin_value(6));
    TEST_ASSERT_EQUAL(255, mock_pin_value(7));
}

void test_rgb_turn_off_clears_all_channels() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.turnOn();
    l.turnOff();
    TEST_ASSERT_EQUAL(0, mock_pin_value(5));
    TEST_ASSERT_EQUAL(0, mock_pin_value(6));
    TEST_ASSERT_EQUAL(0, mock_pin_value(7));
}

// BUG FIX REGRESSION: colorR(200) * brightness(200) = 40000 overflows uint8_t.
// Expected result: (200 * 200) / 255 = 156 — must not wrap to a wrong value.
void test_rgb_pwm_no_overflow() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.setColor(200, 200, 200);
    l.setBrightness(200);
    l.turnOn();
    int r = mock_pin_value(5);
    TEST_ASSERT_EQUAL(156, r);
    TEST_ASSERT_LESS_OR_EQUAL(255, r);
    TEST_ASSERT_GREATER_OR_EQUAL(0, r);
}

void test_rgb_set_color_while_on_updates_pins() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.turnOn();
    l.setColor(100, 150, 200);
    TEST_ASSERT_EQUAL(100, mock_pin_value(5));
    TEST_ASSERT_EQUAL(150, mock_pin_value(6));
    TEST_ASSERT_EQUAL(200, mock_pin_value(7));
}

void test_rgb_set_color_while_off_does_not_turn_on() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.setColor(100, 150, 200);
    TEST_ASSERT_FALSE(l.getState());
}

void test_rgb_get_color_roundtrip() {
    mock_reset();
    Light l(5, 6, 7);
    l.init();
    l.setColor(10, 20, 30);
    uint8_t r, g, b;
    l.getColor(r, g, b);
    TEST_ASSERT_EQUAL(10, r);
    TEST_ASSERT_EQUAL(20, g);
    TEST_ASSERT_EQUAL(30, b);
}

void test_simple_set_color_is_noop() {
    mock_reset();
    Light l(9);
    l.init();
    l.turnOn();
    // Should not crash and pin 9 should remain driven by brightness only
    l.setColor(100, 100, 100);
    TEST_ASSERT_EQUAL(255, mock_pin_value(9)); // brightness unchanged
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_simple_off_by_default);
    RUN_TEST(test_simple_turn_on_full_brightness);
    RUN_TEST(test_simple_turn_off_writes_zero);
    RUN_TEST(test_simple_toggle);
    RUN_TEST(test_simple_set_brightness_while_on);
    RUN_TEST(test_simple_set_brightness_while_off_does_not_turn_on);

    RUN_TEST(test_rgb_off_by_default);
    RUN_TEST(test_rgb_turn_on_white_full_brightness);
    RUN_TEST(test_rgb_turn_off_clears_all_channels);
    RUN_TEST(test_rgb_pwm_no_overflow);
    RUN_TEST(test_rgb_set_color_while_on_updates_pins);
    RUN_TEST(test_rgb_set_color_while_off_does_not_turn_on);
    RUN_TEST(test_rgb_get_color_roundtrip);
    RUN_TEST(test_simple_set_color_is_noop);

    return UNITY_END();
}