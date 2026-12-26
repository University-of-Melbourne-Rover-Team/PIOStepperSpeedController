#include <PIOStepperSpeedController/Converter.hxx>

namespace PIOStepperSpeedController {

Converter::Converter(uint32_t aSysClk, uint32_t aPrescaler) {
  mySysClk = aSysClk;
  myPrescaler = aPrescaler == 0 ? 1 : aPrescaler;
}

uint32_t Converter::ToPeriod(float aFrequencyHz) const {
  if (aFrequencyHz <= 0) {
    return UINT32_MAX; // Slowest possible
  }

  float period =
      (static_cast<float>(mySysClk) / myPrescaler) / aFrequencyHz;
  if (period >= static_cast<float>(UINT32_MAX)) {
    return UINT32_MAX; // Casting an out-of-range float is undefined
  }
  return static_cast<uint32_t>(period);
}

float Converter::ToFrequency(uint32_t aPeriodTicks) const {
  if (aPeriodTicks == 0) {
    aPeriodTicks = 1; // Fastest possible
  }
  // Multiply in float: myPrescaler * aPeriodTicks overflows uint32_t
  return static_cast<float>(mySysClk) /
         (static_cast<float>(myPrescaler) * static_cast<float>(aPeriodTicks));
}

/*
df = acceleration * ((sysclk/(prescaler * f)) * prescaler / sysclk)
         = acceleration * (1/f)
 */
float Converter::CalculateNextFrequency(float currentFrequency,
                                        int32_t anAcceleration) const {
  if (anAcceleration == 0) {
    return currentFrequency;
  }

  // Convert frequency to period in ticks
  uint32_t currentPeriodTicks = ToPeriod(currentFrequency);

  // Calculate time for one period in seconds
  float periodInSeconds = static_cast<float>(currentPeriodTicks) *
                          static_cast<float>(myPrescaler) / mySysClk;

  // Calculate frequency change for this period
  float deltaFreq = static_cast<float>(anAcceleration) * periodInSeconds;

  return currentFrequency + deltaFreq;
}
} // namespace PIOStepperSpeedController