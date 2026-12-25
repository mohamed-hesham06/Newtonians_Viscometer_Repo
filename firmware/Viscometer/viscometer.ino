// 1 = LCD test: real knob and buttons, FAKE sensor numbers, motor stays off.
// 0 = normal viscometer program.
#define DEMO_MODE 0

#include "config.h"
#include "state_machine.h"
#include "lcd_ui.h"
#include "report.h"

#if DEMO_MODE
#include "buttons.h"
#include "knob.h"
#include "motor.h"
#include "viscosity.h"

// Stands in for the real hardware so every screen can be seen on the bench.
class DemoHardware : public Hardware {
 public:
  const StateMachine* machine = nullptr;   // to know which liquid was picked

  uint32_t nowMs() override        { return millis(); }
  bool     startPressed() override { return buttonsStartPressed(); }
  bool     abortPressed() override { return buttonsAbortPressed(); }
  int8_t   knobSteps() override    { return knobTakeSteps(); }

  void  tareScale() override { poured_ = false; }
  float readMassG() override { poured_ = true; return demoFluid().rho * (SAMPLE_VOLUME_ML > 0.0f ? SAMPLE_VOLUME_ML : 100.0f); }
  float readTempC() override { return 22.5f; }

  float readRpm() override {                // ramps up to the target in 2 s
    if (!running_) return 0.0f;
    uint32_t t = millis() - startMs_;
    return (t >= 2000) ? target_ : target_ * (t / 2000.0f);
  }

  float readCurrentMa() override {          // empty-cup draw plus the liquid's load
    if (!running_) return 0.0f;
    float ma = 60.0f;
    if (poured_) {
      float tau = demoFluid().muPas * rpmToOmega(readRpm()) / geometryConst(FIXED_SPINDLE);
      ma += tau / 0.5f * 1000.0f;           // FAKE Kt = 0.5 Nm/A
    }
    return ma + 0.05f * (random(-20, 21) + random(-20, 21));   // bell-shaped noise
  }

  uint32_t revCount() override { return 0; }   // not used by the procedure

  void motorStart(float rpm) override { target_ = rpm; startMs_ = millis(); running_ = true; }
  void motorStop() override           { running_ = false; }

 private:
  // FAKE viscosity (Pa.s) and density (g/cm3) used only by this screen test
  struct Fake { float muPas; float rho; };
  const Fake& demoFluid() const {
    static const Fake TABLE[LIQUID_COUNT] = {
      { 0.001f, 1.00f }, { 0.93f, 1.26f }, { 0.2f, 0.87f }, { 0.05f, 0.95f } };
    return TABLE[static_cast<uint8_t>(machine->measurement().liquid)];
  }
  bool     running_ = false;
  bool     poured_  = false;
  float    target_  = 0.0f;
  uint32_t startMs_ = 0;
};

DemoHardware hw;
#else
#include "hardware_real.h"
RealHardware hw;
#endif

StateMachine sm(hw);

void setup() {
  Serial.begin(SERIAL_BAUD);
#if DEMO_MODE
  motorBegin();       // hold the motor driver off
  buttonsBegin();
  knobBegin();
  hw.machine = &sm;
#else
  hw.begin();         // motor off first; also starts the I2C bus
#endif
  lcdUiBegin();
}

void loop() {
#if DEMO_MODE
  buttonsUpdate();
#else
  hw.update();
#endif
  sm.update();
  lcdUiUpdate(sm);
  reportUpdate(sm);
}