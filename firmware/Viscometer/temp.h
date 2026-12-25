// Module: temp           Owner: lead
#pragma once
#include <stdint.h>

// Non-blocking DS18B20 driver on PIN_DS18B20 using OneWire (no delay()).
// Rejects CRC errors, out-of-range values (-127 C), and the 85.0 C power-on reset value.
void  tempBegin();    // start initial 12-bit temperature conversion
void  tempUpdate();   // state machine: trigger conversion -> wait 800 ms -> read & verify CRC
bool  tempReady();    // true if a valid reading was received within TEMP_TIMEOUT_MS
float tempC();        // latest valid temperature in deg C (NAN if disconnected, invalid, or stale)