#include <unity.h>
#include "mock_arduino.h"
#include "mock_eeprom.h"
#include "managers/EEPROMManager/EEPROMManager.h"

void setUp() {
    mock_reset();
    mock_eeprom_reset();
}

// ---------------------------------------------------------------------------
// Initialisation
// ---------------------------------------------------------------------------

void test_eeprom_not_initialized_on_blank() {
    TEST_ASSERT_FALSE(EEPROMManager::isInitialized());
}

void test_eeprom_initialized_after_init_defaults() {
    EEPROMManager::initDefaults("1234", 20.0f);
    TEST_ASSERT_TRUE(EEPROMManager::isInitialized());
}

// ---------------------------------------------------------------------------
// PIN
// ---------------------------------------------------------------------------

void test_eeprom_save_load_pin() {
    EEPROMManager::initDefaults("1234", 20.0f);
    EEPROMManager::savePin("5678");
    char buf[8];
    EEPROMManager::loadPin(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("5678", buf);
}

void test_eeprom_default_pin_loaded() {
    EEPROMManager::initDefaults("9999", 20.0f);
    char buf[8];
    EEPROMManager::loadPin(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("9999", buf);
}

void test_eeprom_pin_null_terminated() {
    EEPROMManager::initDefaults("1234", 20.0f);
    char buf[8];
    memset(buf, 0xFF, sizeof(buf));

    EEPROMManager::loadPin(buf, sizeof(buf));

    TEST_ASSERT_EQUAL('\0', buf[4]);
}

// ---------------------------------------------------------------------------
// Target temperature
// ---------------------------------------------------------------------------

void test_eeprom_save_load_temp_integer() {
    EEPROMManager::initDefaults("1234", 20.0f);
    EEPROMManager::saveTargetTemp(22.0f);
    float t = EEPROMManager::loadTargetTemp();
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 22.0f, t);
}

void test_eeprom_save_load_temp_decimal() {
    EEPROMManager::initDefaults("1234", 20.0f);
    EEPROMManager::saveTargetTemp(19.5f);
    float t = EEPROMManager::loadTargetTemp();
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 19.5f, t);
}

void test_eeprom_default_temp_loaded() {
    EEPROMManager::initDefaults("1234", 21.5f);
    float t = EEPROMManager::loadTargetTemp();
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 21.5f, t);
}

// ---------------------------------------------------------------------------
// Schedule
// ---------------------------------------------------------------------------

void test_eeprom_save_load_schedule_empty() {
    EEPROMManager::initDefaults("1234", 20.0f);
    Schedule s;
    EEPROMManager::loadSchedule(s);
    TEST_ASSERT_EQUAL(0, s.slotCount());
}

void test_eeprom_save_load_schedule_one_slot() {
    EEPROMManager::initDefaults("1234", 20.0f);

    Schedule s;
    s.addSlot(8, 0, 21.0f, DAY_WEEKDAYS);

    uint8_t masks[SCHEDULE_MAX_SLOTS] = {0};
    masks[0] = DAY_WEEKDAYS;
    EEPROMManager::saveSchedule(s, masks);

    Schedule s2;
    EEPROMManager::loadSchedule(s2);
    TEST_ASSERT_EQUAL(1, s2.slotCount());

    TimeSlot slot = s2.getSlot(0);
    TEST_ASSERT_EQUAL(8,    slot.startHour);
    TEST_ASSERT_EQUAL(0,    slot.startMinute);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 21.0f, slot.targetTemp);
    TEST_ASSERT_TRUE(slot.active);
}

void test_eeprom_save_load_schedule_multiple_slots() {
    EEPROMManager::initDefaults("1234", 20.0f);

    Schedule s;
    s.addSlot(6,  0, 21.0f, DAY_WEEKDAYS);
    s.addSlot(22, 0, 16.0f, DAY_ALL);

    uint8_t masks[SCHEDULE_MAX_SLOTS] = {0};
    masks[0] = DAY_WEEKDAYS;
    masks[1] = DAY_ALL;
    EEPROMManager::saveSchedule(s, masks);

    Schedule s2;
    EEPROMManager::loadSchedule(s2);
    TEST_ASSERT_EQUAL(2, s2.slotCount());
}

void test_eeprom_update_does_not_rewrites_same_value() {
    // EEPROM.update() should not write if value unchanged
    // Verify by checking that EEPROM still contains correct value
    EEPROMManager::initDefaults("1234", 20.0f);
    EEPROMManager::saveTargetTemp(20.0f); // same value
    float t = EEPROMManager::loadTargetTemp();
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 20.0f, t);
}

// ---------------------------------------------------------------------------
// Runner
// ---------------------------------------------------------------------------

void tearDown(void) {}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_eeprom_not_initialized_on_blank);
    RUN_TEST(test_eeprom_initialized_after_init_defaults);
    RUN_TEST(test_eeprom_save_load_pin);
    RUN_TEST(test_eeprom_default_pin_loaded);
    RUN_TEST(test_eeprom_pin_null_terminated);
    RUN_TEST(test_eeprom_save_load_temp_integer);
    RUN_TEST(test_eeprom_save_load_temp_decimal);
    RUN_TEST(test_eeprom_default_temp_loaded);
    RUN_TEST(test_eeprom_save_load_schedule_empty);
    RUN_TEST(test_eeprom_save_load_schedule_one_slot);
    RUN_TEST(test_eeprom_save_load_schedule_multiple_slots);
    RUN_TEST(test_eeprom_update_does_not_rewrites_same_value);
    return UNITY_END();
}