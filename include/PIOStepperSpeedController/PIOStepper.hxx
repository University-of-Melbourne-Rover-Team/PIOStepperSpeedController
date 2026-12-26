#pragma once

#include <PIOStepperSpeedController/Stepper.hxx>
#include <cstdint>
#include <hardware/pio.h>

namespace PIOStepperSpeedController {

class PIOStepper : public Stepper<PIOStepper> {

public:
  PIOStepper() = default;

  /**
   * Creates and inits PIOStepper
   * Must check IsInitialised() afterwards
   */
  PIOStepper(
      uint32_t stepPin, float aMinSpeed, float aMaxSpeed,
      uint32_t aAcceleration, uint32_t aDeceleration, uint32_t aSysClk,
      uint32_t aPrescaler = 1,
      ::PIOStepperSpeedController::Callback aStoppedCallback = nullptr,
      ::PIOStepperSpeedController::Callback aCoastingCallback = nullptr,
      ::PIOStepperSpeedController::Callback aAcceleratingCallback = nullptr,
      ::PIOStepperSpeedController::Callback aDeceleratingCallback = nullptr);

  /**
   * Prevents more than one PIOStepper objects owning
   * one PIO state machine
   */
  PIOStepper(const PIOStepper &) = delete;
  PIOStepper &operator=(const PIOStepper &) = delete;

  /**
   * Initialises PIO state machine (SM), sets up stepPin
   * @return false if already initialised, invalid param or 
   * no PIO SM is free
   */
  bool Init(
      uint32_t stepPin, float aMinSpeed, float aMaxSpeed,
      uint32_t aAcceleration, uint32_t aDeceleration, uint32_t aSysClk,
      uint32_t aPrescaler = 1,
      ::PIOStepperSpeedController::Callback aStoppedCallback = nullptr,
      ::PIOStepperSpeedController::Callback aCoastingCallback = nullptr,
      ::PIOStepperSpeedController::Callback aAcceleratingCallback = nullptr,
      ::PIOStepperSpeedController::Callback aDeceleratingCallback = nullptr);
  
  bool IsInitialised() const { return myInitialised; }

  bool IsReady() const;

  void EnableImpl();
  void DisableImpl();
  bool PutStep(float aFrequency);

private:
  bool IsSmEnabled();
  PIO myPio = nullptr;
  uint mySm = 0;
  uint myOffset = 0;
  uint myStepPin = 0;
  bool myInitialised = false;
};

} // namespace PIOStepperSpeedController
