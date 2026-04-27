#include <unity.h>
#include "mock_arduino.h"
#include "drivers/Light/Light.h"
#include "drivers/Shutter/Shutter.h"
#include "drivers/Button/Button.h"
#include "core/Room/Room.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static void advance_shutter(Shutter& s, uint16_t steps) {
    for (uint16_t i = 0; i < steps; i++) {
        mock_advance_us(SHUTTER_STEP_DELAY_US + 1);
        s.update();
    }
}
 
// Simulates a physical button press and lets debounce settle.
// The caller must call btn.update() / room.update() after this.
static void press_button(uint8_t pin) {
    mock_hw::pin_values()[pin] = LOW;   // active-low: press = LOW
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5);
}
 
static void release_button(uint8_t pin) {
    mock_hw::pin_values()[pin] = HIGH;  // active-low: release = HIGH
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5);
}
 
// ---------------------------------------------------------------------------
// Room — construction & init
// ---------------------------------------------------------------------------
 
void test_room_name_stored_correctly() {
    mock_reset();
    Light   l(13, 12, 11);
    Room    r("Salon", &l);
    r.init();
    TEST_ASSERT_EQUAL_STRING("Salon", r.getName());
}
 
void test_room_name_truncated_to_max() {
    mock_reset();
    Light l(13, 12, 11);
    Room  r("ThisNameIsWayTooLongForTheOLED", &l);
    r.init();
    TEST_ASSERT_EQUAL(ROOM_NAME_MAX, strlen(r.getName()));
}
 
void test_room_light_off_after_init() {
    mock_reset();
    Light l(13, 12, 11);
    Room  r("Salon", &l);
    r.init();
    TEST_ASSERT_FALSE(r.isLightOn());
}
 
// ---------------------------------------------------------------------------
// Room — light control via Hub (direct calls)
// ---------------------------------------------------------------------------
 
void test_room_light_on_off() {
    mock_reset();
    Light l(13, 12, 11);
    Room  r("Salon", &l);
    r.init();
    r.lightOn();
    TEST_ASSERT_TRUE(r.isLightOn());
    r.lightOff();
    TEST_ASSERT_FALSE(r.isLightOn());
}
 
void test_room_light_toggle() {
    mock_reset();
    Light l(13, 12, 11);
    Room  r("Salon", &l);
    r.init();
    r.lightToggle();
    TEST_ASSERT_TRUE(r.isLightOn());
    r.lightToggle();
    TEST_ASSERT_FALSE(r.isLightOn());
}
 
void test_room_set_light_color_passthrough() {
    mock_reset();
    Light l(13, 12, 11);
    Room  r("Salon", &l);
    r.init();
    r.setLightColor(100, 150, 200);
    uint8_t red, green, blue;
    l.getColor(red, green, blue);
    TEST_ASSERT_EQUAL(100, red);
    TEST_ASSERT_EQUAL(150, green);
    TEST_ASSERT_EQUAL(200, blue);
}
 
// ---------------------------------------------------------------------------
// Room — wall button toggles light
// ---------------------------------------------------------------------------
 
void test_room_wall_button_toggles_light() {
    mock_reset();
    Light  l(13, 12, 11);
    Button btn(22);
    Room   r("Salon", &l, nullptr, &btn);
    r.init();
 
    // Press: pin goes LOW, debounce starts
    press_button(22);
    r.update();                              // _currentState=true, timer reset
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5); // debounce settles
    r.update();                              // rising edge → toggle fires
    TEST_ASSERT_TRUE(r.isLightOn());
 
    // Release: let debounce settle fully before next press
    release_button(22);          // pin HIGH, clock +25ms
    r.update();                  // _currentState=false, timer reset
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5); // debounce settles → stable=false
    r.update();                  // state latched as released
 
    // Second press
    press_button(22);            // pin LOW, clock +25ms
    r.update();                  // _currentState=true, timer reset
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5); // debounce settles
    r.update();                  // rising edge → second toggle fires
    TEST_ASSERT_FALSE(r.isLightOn());
}
 
 
void test_room_wall_button_does_not_retrigger_while_held() {
    mock_reset();
    Light  l(13, 12, 11);
    Button btn(22);
    Room   r("Salon", &l, nullptr, &btn);
    r.init();
 
    // Press + let debounce settle
    press_button(22);
    r.update();
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5);
 
    // Call update() many times while button is still held
    for (uint8_t i = 0; i < 20; i++) {
        r.update();
        mock_advance_ms(5);
    }
    // Only one toggle should have fired
    TEST_ASSERT_TRUE(r.isLightOn());
}
 
// ---------------------------------------------------------------------------
// Room — shutter control via Hub
// ---------------------------------------------------------------------------
 
void test_room_shutter_open_via_hub() {
    mock_reset();
    Light   l(13, 12, 11);
    Shutter s(25, 26, 27, 28);
    Room    r("Salon", &l, &s);
    r.init();
 
    r.shutterOpen();
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_MOVING, r.getShutterState());
 
    // Run full motion via room update()
    for (uint16_t i = 0; i <= SHUTTER_STEPS_PER_ACTION + 2; i++) {
        mock_advance_us(SHUTTER_STEP_DELAY_US + 1);
        r.update();
    }
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_OPEN, r.getShutterState());
}
 
// ---------------------------------------------------------------------------
// Room — shutter open/close buttons
// ---------------------------------------------------------------------------
 
void test_room_btn_open_triggers_shutter() {
    mock_reset();
    Light   l(13, 12, 11);
    Shutter s(25, 26, 27, 28);
    Button  btnL(22), btnO(23), btnC(24);
    Room    r("Salon", &l, &s, &btnL, &btnO, &btnC);
    r.init();
 
    // Press + debounce settle
    press_button(23);
    r.update();
    mock_advance_ms(BUTTON_DEBOUNCE_MS + 5);
    r.update();   // rising edge → shutter->open()
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_MOVING, r.getShutterState());
}
 
void test_room_btn_close_ignored_when_already_closed() {
    mock_reset();
    Light   l(13, 12, 11);
    Shutter s(25, 26, 27, 28);
    Button  btnL(22), btnO(23), btnC(24);
    Room    r("Salon", &l, &s, &btnL, &btnO, &btnC);
    r.init();
 
    press_button(24);   // BTN_CLOSE while already closed
    r.update();
    TEST_ASSERT_FALSE(r.getShutter()->isMoving());
}
 
// ---------------------------------------------------------------------------
// Room — no shutter (bedroom-style without shutter)
// ---------------------------------------------------------------------------
 
void test_room_without_shutter_has_shutter_false() {
    mock_reset();
    Light l(10, 9, 8);
    Room  r("Chambre", &l);
    r.init();
    TEST_ASSERT_FALSE(r.hasShutter());
}
 
void test_room_shutter_calls_safe_when_no_shutter() {
    mock_reset();
    Light l(10, 9, 8);
    Room  r("Chambre", &l);
    r.init();
    // These must not crash
    r.shutterOpen();
    r.shutterClose();
    r.shutterToggle();
    r.update();
    TEST_ASSERT_EQUAL(ShutterState::SHUTTER_CLOSED, r.getShutterState());
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_room_name_stored_correctly);
    RUN_TEST(test_room_name_truncated_to_max);
    RUN_TEST(test_room_light_off_after_init);
    RUN_TEST(test_room_light_on_off);
    RUN_TEST(test_room_light_toggle);
    RUN_TEST(test_room_set_light_color_passthrough);
    RUN_TEST(test_room_wall_button_toggles_light);
    RUN_TEST(test_room_wall_button_does_not_retrigger_while_held);
    RUN_TEST(test_room_shutter_open_via_hub);
    RUN_TEST(test_room_btn_open_triggers_shutter);
    RUN_TEST(test_room_btn_close_ignored_when_already_closed);
    RUN_TEST(test_room_without_shutter_has_shutter_false);
    RUN_TEST(test_room_shutter_calls_safe_when_no_shutter);

    return UNITY_END();
}