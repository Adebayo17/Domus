#include <unity.h>
#include "mock_arduino.h"
#include "mock_dht.h"
#include "core/Schedule/Schedule.h"
#include "managers/ClimateManager/ClimateManager.h"

// ---------------------------------------------------------------------------
// Schedule tests
// ---------------------------------------------------------------------------

void test_schedule_empty_returns_default() {
    Schedule s;
    TEST_ASSERT_EQUAL_FLOAT(20.0f, s.getCurrentTarget(10, 0, 1, 20.0f));
}

void test_schedule_single_slot_matches() {
    Schedule s;
    s.addSlot(8, 0, 21.0f, DAY_ALL);
    TEST_ASSERT_EQUAL_FLOAT(21.0f, s.getCurrentTarget(10, 0, 1, 20.0f));
}

void test_schedule_slot_not_yet_started() {
    Schedule s;
    s.addSlot(12, 0, 22.0f, DAY_ALL);
    // Current time is 10:00 — slot starts at 12:00
    TEST_ASSERT_EQUAL_FLOAT(20.0f, s.getCurrentTarget(10, 0, 1, 20.0f));
}

void test_schedule_latest_slot_wins() {
    Schedule s;
    s.addSlot(6,  0, 18.0f, DAY_ALL);
    s.addSlot(8,  0, 21.0f, DAY_ALL);
    s.addSlot(22, 0, 17.0f, DAY_ALL);
    // 09:00 → latest slot started before now is 08:00
    TEST_ASSERT_EQUAL_FLOAT(21.0f, s.getCurrentTarget(9, 0, 1, 20.0f));
}

void test_schedule_day_filter_excludes_wrong_day() {
    Schedule s;
    // Slot only on weekdays
    s.addSlot(8, 0, 21.0f, DAY_WEEKDAYS);
    // dayOfWeek=0 = Sunday (RTClib) — should not match
    TEST_ASSERT_EQUAL_FLOAT(20.0f, s.getCurrentTarget(10, 0, 0, 20.0f));
}

void test_schedule_day_filter_includes_correct_day() {
    Schedule s;
    s.addSlot(8, 0, 21.0f, DAY_WEEKDAYS);
    // dayOfWeek=1 = Monday — should match
    TEST_ASSERT_EQUAL_FLOAT(21.0f, s.getCurrentTarget(10, 0, 1, 20.0f));
}

void test_schedule_full_returns_false() {
    Schedule s;
    for (uint8_t i = 0; i < SCHEDULE_MAX_SLOTS; i++) {
        TEST_ASSERT_TRUE(s.addSlot(i, 0, 20.0f));
    }
    TEST_ASSERT_FALSE(s.addSlot(0, 0, 20.0f));
}

void test_schedule_remove_slot() {
    Schedule s;
    s.addSlot(8, 0, 21.0f, DAY_ALL);
    s.removeSlot(0);
    TEST_ASSERT_EQUAL_FLOAT(20.0f, s.getCurrentTarget(10, 0, 1, 20.0f));
}

// ---------------------------------------------------------------------------
// ClimateManager tests — uses mock DHT
// ---------------------------------------------------------------------------

void test_climate_heater_on_below_threshold() {
    mock_reset();
    mock_dht_set(18.0f, 40.0f);   // temp=18, target=20, hysteresis=0.5
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    cm.update(10, 0, 1);
    TEST_ASSERT_TRUE(cm.isHeaterOn());
}

void test_climate_heater_off_at_target() {
    mock_reset();
    mock_dht_set(20.0f, 40.0f);
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    cm.update(10, 0, 1);
    TEST_ASSERT_FALSE(cm.isHeaterOn());
}

void test_climate_heater_hysteresis_keeps_state() {
    mock_reset();
    // Temp inside hysteresis band (19.8°C, target 20°C, band 19.5–20.0)
    // Heater was OFF → should stay OFF
    mock_dht_set(19.8f, 40.0f);
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    cm.update(10, 0, 1);
    TEST_ASSERT_FALSE(cm.isHeaterOn());
}

void test_climate_vmc_on_above_humidity() {
    mock_reset();
    mock_dht_set(20.0f, 65.0f);   // humidity > 60%
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.update(10, 0, 1);
    TEST_ASSERT_TRUE(cm.isVmcOn());
}

void test_climate_vmc_off_below_humidity() {
    mock_reset();
    mock_dht_set(20.0f, 50.0f);
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.update(10, 0, 1);
    TEST_ASSERT_FALSE(cm.isVmcOn());
}

void test_climate_heater_override_forces_on() {
    mock_reset();
    mock_dht_set(25.0f, 40.0f);   // temp well above target
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    cm.setHeaterOverride(true);
    cm.update(10, 0, 1);
    TEST_ASSERT_TRUE(cm.isHeaterOn());
}

void test_climate_vmc_override_forces_on() {
    mock_reset();
    mock_dht_set(20.0f, 30.0f);   // humidity well below threshold
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setVmcOverride(true);
    cm.update(10, 0, 1);
    TEST_ASSERT_TRUE(cm.isVmcOn());
}

void test_climate_schedule_overrides_target() {
    mock_reset();
    mock_dht_set(18.0f, 40.0f);
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    // Schedule says 22°C from 08:00 on all days
    cm.getSchedule().addSlot(8, 0, 22.0f, DAY_ALL);
    // At 18°C with target 22°C → heater must be ON
    cm.update(10, 0, 1);
    TEST_ASSERT_TRUE(cm.isHeaterOn());
}

void test_climate_invalid_sensor_keeps_state() {
    mock_reset();
    mock_dht_set(20.0f, 40.0f);
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(20.0f);
    cm.update(10, 0, 1);
    bool heaterBefore = cm.isHeaterOn();

    // Inject bad sensor reading
    mock_dht_set_invalid();
    mock_advance_ms(DHT_READ_INTERVAL_MS + 10);
    cm.update(10, 0, 1);

    // State must not have changed on bad read
    TEST_ASSERT_EQUAL(heaterBefore, cm.isHeaterOn());
    TEST_ASSERT_FALSE(cm.isSensorValid());
}

void test_climate_target_clamped_to_safe_range() {
    mock_reset();
    ClimateManager cm(12, 41, 40, 38, 39);
    cm.init();
    cm.setTargetTemp(100.0f);
    TEST_ASSERT_EQUAL_FLOAT(30.0f, cm.getTargetTemp());
    cm.setTargetTemp(-5.0f);
    TEST_ASSERT_EQUAL_FLOAT(5.0f, cm.getTargetTemp());
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void setUp(void) {}
void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_schedule_empty_returns_default);
    RUN_TEST(test_schedule_single_slot_matches);
    RUN_TEST(test_schedule_slot_not_yet_started);
    RUN_TEST(test_schedule_latest_slot_wins);
    RUN_TEST(test_schedule_day_filter_excludes_wrong_day);
    RUN_TEST(test_schedule_day_filter_includes_correct_day);
    RUN_TEST(test_schedule_full_returns_false);
    RUN_TEST(test_schedule_remove_slot);

    RUN_TEST(test_climate_heater_on_below_threshold);
    RUN_TEST(test_climate_heater_off_at_target);
    RUN_TEST(test_climate_heater_hysteresis_keeps_state);
    RUN_TEST(test_climate_vmc_on_above_humidity);
    RUN_TEST(test_climate_vmc_off_below_humidity);
    RUN_TEST(test_climate_heater_override_forces_on);
    RUN_TEST(test_climate_vmc_override_forces_on);
    RUN_TEST(test_climate_schedule_overrides_target);
    RUN_TEST(test_climate_invalid_sensor_keeps_state);
    RUN_TEST(test_climate_target_clamped_to_safe_range);

    return UNITY_END();
}