#pragma once
// Arduino Nano pin map. Include from driver .cpp files only.
#include <Arduino.h>

constexpr uint8_t PIN_ENC_A      = 2;   // INT0
constexpr uint8_t PIN_BTN_ABORT  = 3;   // INT1
constexpr uint8_t PIN_ENC_B      = 4;
constexpr uint8_t PIN_BTN_NEXT   = 5;
constexpr uint8_t PIN_BTN_SELECT = 6;
constexpr uint8_t PIN_MOTOR_IN1  = 7;
constexpr uint8_t PIN_MOTOR_IN2  = 8;
constexpr uint8_t PIN_MOTOR_PWM  = 9;   // Timer1
constexpr uint8_t PIN_DS18B20    = 10;
constexpr uint8_t PIN_TORQUE_DT  = A0;
constexpr uint8_t PIN_TORQUE_SCK = A1;
constexpr uint8_t PIN_SCALE_DT   = A2;
constexpr uint8_t PIN_SCALE_SCK  = A3;
// A4 = SDA, A5 = SCL (INA219, display)
