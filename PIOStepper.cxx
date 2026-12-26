#include <PIOStepperSpeedController/PIOStepper.hxx>
#include <PIOStepperSpeedController/PIOStepperSpeedController.pio.h>
#include <PIOStepperSpeedController/Stepper.hxx>
#include <algorithm>

namespace PIOStepperSpeedController {

namespace {
constexpr uint32_t kOverheadCycles = 8;
constexpr uint32_t kMaxDelay = 0xFFFF;
constexpr uint32_t kMinPeriod = kOverheadCycles;
constexpr uint32_t kMaxPeriod = kOverheadCycles + 2 * kMaxDelay;
// sm_config_set_clkdiv() accepts dividers from 1 to 65536
constexpr uint32_t kMaxPrescaler = 65536;
} // namespace

PIOStepper::PIOStepper(
    uint32_t stepPin, float aMinSpeed, float aMaxSpeed, uint32_t aAcceleration,
    uint32_t aDeceleration, uint32_t aSysClk, uint32_t aPrescaler,
    ::PIOStepperSpeedController::Callback aStoppedCallback,
    ::PIOStepperSpeedController::Callback aCoastingCallback,
    ::PIOStepperSpeedController::Callback aAcceleratingCallback,
    ::PIOStepperSpeedController::Callback aDeceleratingCallback) {
  Init(stepPin, aMinSpeed, aMaxSpeed, aAcceleration, aDeceleration, aSysClk,
       aPrescaler, aStoppedCallback, aCoastingCallback, aAcceleratingCallback,
       aDeceleratingCallback);
}

bool PIOStepper::Init(
    uint32_t stepPin, float aMinSpeed, float aMaxSpeed, uint32_t aAcceleration,
    uint32_t aDeceleration, uint32_t aSysClk, uint32_t aPrescaler,
    ::PIOStepperSpeedController::Callback aStoppedCallback,
    ::PIOStepperSpeedController::Callback aCoastingCallback,
    ::PIOStepperSpeedController::Callback aAcceleratingCallback,
    ::PIOStepperSpeedController::Callback aDeceleratingCallback) {
  if (myInitialised) {
    return false;
  }

  // Check for invalid params
  if (aSysClk == 0 || aPrescaler == 0 || aPrescaler > kMaxPrescaler ||
      aAcceleration == 0 || aDeceleration == 0 || !(aMinSpeed > 0) ||
      !(aMaxSpeed > 0)) {
    return false;
  }

  // clamp speed range
  Converter converter(aSysClk, aPrescaler);
  aMinSpeed = std::max(aMinSpeed, converter.ToFrequency(kMaxPeriod));
  aMaxSpeed = std::min(aMaxSpeed, converter.ToFrequency(kMinPeriod));
  if (aMinSpeed > aMaxSpeed) {
    return false;
  }

  if (!pio_claim_free_sm_and_add_program_for_gpio_range(
          &StepperSpeedController_program, &myPio, &mySm, &myOffset, stepPin,
          1, true)) {
    return false;
  }

  pio_gpio_init(myPio, stepPin);
  pio_sm_set_consecutive_pindirs(myPio, mySm, stepPin, 1, true);

  pio_sm_config c = StepperSpeedController_program_get_default_config(myOffset);
  sm_config_set_set_pins(&c, stepPin, 1);
  sm_config_set_clkdiv(&c, static_cast<float>(aPrescaler));

  pio_sm_init(myPio, mySm, myOffset, &c);
  pio_sm_clear_fifos(myPio, mySm);

  myStepPin = stepPin;
  Configure(aMinSpeed, aMaxSpeed, aAcceleration, aDeceleration, aSysClk,
            aPrescaler, aStoppedCallback, aCoastingCallback,
            aAcceleratingCallback, aDeceleratingCallback);
  myInitialised = true;
  return true;
}

bool PIOStepper::IsReady() const {
  return myInitialised && !pio_sm_is_tx_fifo_full(myPio, mySm);
}

void PIOStepper::EnableImpl() {
  if (!myInitialised) {
    return;
  }
  pio_sm_restart(myPio, mySm);
  pio_sm_exec(myPio, mySm, pio_encode_jmp(myOffset));
  pio_sm_set_enabled(myPio, mySm, true);
}

void PIOStepper::DisableImpl() {
  if (!myInitialised) {
    return;
  }
  pio_sm_set_enabled(myPio, mySm, false);
  // Drop queued steps and drive STEP low
  pio_sm_clear_fifos(myPio, mySm);
  pio_sm_set_pins_with_mask(myPio, mySm, 0, 1u << myStepPin);
}

bool PIOStepper::IsSmEnabled() {
  // Check if state machine is enabled using CTRL register
  return (myPio->ctrl & (1u << (PIO_CTRL_SM_ENABLE_LSB + mySm))) != 0;
}

bool PIOStepper::PutStep(float aFrequency) {
  if (!myInitialised || !IsSmEnabled()) {
    return false;
  }

  uint32_t period = std::clamp(myConverter.ToPeriod(aFrequency), kMinPeriod,
                               kMaxPeriod);

  // Split the delay cycles between the high and low halves of the step.
  // The SM shifts the OSR right, so `out y, 16` takes the low half-word.
  uint32_t delay = period - kOverheadCycles;
  uint32_t x = delay / 2;   // High time
  uint32_t y = delay - x;   // Low time, gets the odd cycle
  uint32_t packed = (x << 16) | y;

  pio_sm_put_blocking(myPio, mySm, packed);

  return true;
}

} // namespace PIOStepperSpeedController
