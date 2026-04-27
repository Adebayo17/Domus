#ifndef CONFIG_H
#define CONFIG_H

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include "mock_arduino.h"
#endif


// ============================================================
// DOMUS — Central configuration of pins and constants
// Arduino Mega 2560
// ============================================================

// ------------------------------------------------------------
// 1. HMI — Display OLED (I2C) + Keypad 4x4
// ------------------------------------------------------------

// OLED SSD1306 - I2C bus shared with RTC (pins 20/21)
static constexpr uint8_t  HMI_OLED_ADDR     = 0x3C; // I2C address of the OLED display
static constexpr uint8_t  HMI_OLED_WIDTH    = 128;  // OLED display width in pixels
static constexpr uint8_t  HMI_OLED_HEIGHT   = 64;   // OLED display height in pixels


// Keypad 4x4 - Digital pins
static constexpr uint8_t  HMI_KB_R1         = 45;
static constexpr uint8_t  HMI_KB_R2         = 46;
static constexpr uint8_t  HMI_KB_R3         = 47;
static constexpr uint8_t  HMI_KB_R4         = 48;
static constexpr uint8_t  HMI_KB_C1         = 49;
static constexpr uint8_t  HMI_KB_C2         = 50;
static constexpr uint8_t  HMI_KB_C3         = 51;
static constexpr uint8_t  HMI_KB_C4         = 52;


// ------------------------------------------------------------
// 2. Salon (Living Room)
// ------------------------------------------------------------

// RGB LED (PWM pins)
static constexpr uint8_t  LIVING_LED_R      = 13;    // Red channel PWM pin
static constexpr uint8_t  LIVING_LED_G      = 12;    // Green channel PWM pin
static constexpr uint8_t  LIVING_LED_B      = 11;    // Blue channel PWM pin

// Wall buttons (Digital pins)
static constexpr uint8_t  LIVING_BTN_LIGHT  = 22;   // Toggle living room light
static constexpr uint8_t  LIVING_BTN_OPEN   = 23;   // Open shutter
static constexpr uint8_t  LIVING_BTN_CLOSE  = 24;   // Close shutter

// Shutter - Stepper 28BYJ-48 through ULN2003 driver (Digital pins)
static constexpr uint8_t  LIVING_SHUTTER_IN1 = 25; 
static constexpr uint8_t  LIVING_SHUTTER_IN2 = 26;
static constexpr uint8_t  LIVING_SHUTTER_IN3 = 27;  
static constexpr uint8_t  LIVING_SHUTTER_IN4 = 28; 


// ------------------------------------------------------------
// 3. Chambre (Bedroom)
// ------------------------------------------------------------

// RGB LED (PWM pins)
static constexpr uint8_t  BEDROOM_LED_R     = 10;
static constexpr uint8_t  BEDROOM_LED_G     = 9;
static constexpr uint8_t  BEDROOM_LED_B     = 8;

// Wall buttons (Digital pins)
static constexpr uint8_t  BEDROOM_BTN_LIGHT = 29;   // Toggle bedroom light
static constexpr uint8_t  BEDROOM_BTN_OPEN  = 30;   // Open shutter
static constexpr uint8_t  BEDROOM_BTN_CLOSE = 31;   // Close shutter

// Shutter - Stepper 28BYJ-48 through ULN2003 driver (Digital pins)
static constexpr uint8_t  BEDROOM_SHUTTER_IN1 = 32;
static constexpr uint8_t  BEDROOM_SHUTTER_IN2 = 33;
static constexpr uint8_t  BEDROOM_SHUTTER_IN3 = 34;
static constexpr uint8_t  BEDROOM_SHUTTER_IN4 = 35;


// ------------------------------------------------------------
// 4. Climat (Climate Control)
// ------------------------------------------------------------

static constexpr uint8_t  CLIMATE_DHT_PIN  = 36;   // DHT11
static constexpr uint8_t  CLIMATE_HEAT_PIN = 40;   // Relay for heater
 
// VMC — moteur DC via L293D
static constexpr uint8_t  CLIMATE_VMC_ENA  = 37;   // ENA (PWM if needed for speed control)
static constexpr uint8_t  CLIMATE_VMC_IN1  = 38;
static constexpr uint8_t  CLIMATE_VMC_IN2  = 39;


// ------------------------------------------------------------
// 5. Security & Access
// ------------------------------------------------------------
 
// Doorbell — Hardware interrupt required
static constexpr uint8_t  SECURITY_BTN_BELL = 2;   // INT4
static constexpr uint8_t  SECURITY_BTN_DOOR = 3;   // INT5
static constexpr uint8_t  SECURITY_BUZZER   = 6;   // PWM — tone()
static constexpr uint8_t  SECURITY_SERVO    = 4;   // PWM — servo door

// Door 
static constexpr uint8_t  DOOR_OPEN_ANGLE   = 90;  // Servo angle to open door
static constexpr uint8_t  DOOR_CLOSED_ANGLE = 0;   // Servo angle to close door


// ------------------------------------------------------------
// 6. Time — RTC DS1307 (I2C bus, addr: 0x68)
// Share the pins 20 (SDA) and 21 (SCL) with the OLED
// ------------------------------------------------------------
static constexpr uint8_t  RTC_DS1307_ADDR   = 0x68; // I2C address of the DS1307 RTC module


// ------------------------------------------------------------
// 7. System parameters
// ------------------------------------------------------------
 
static constexpr uint8_t  HEATER_DEFAULT_TEMP       = 20;       // °C
static constexpr float    HEATER_HYSTERESIS         = 0.5f;     // °C
static constexpr float    VMC_HUMIDITY_THRESHOLD    = 60.0f;    // %
 
static constexpr unsigned long SCREEN_TIMEOUT_MS    = 30000UL; // 30s screen sleep timeout
 
// Maximum length of the PIN code (digits)
static constexpr uint8_t  PIN_MAX_LENGTH = 4;

#endif // CONFIG_H