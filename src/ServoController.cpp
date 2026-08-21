// Include the header
#include "ServoController.h"

// Constructor
ServoController::ServoController(
  uint8_t pin,
  uint32_t frequencyHz,
  uint8_t resolutionBits
)
  : pin_(pin),
  frequencyHz_(frequencyHz),
  resolutionBits_(resolutionBits),
  minimumPulseWidthUs_(1300),
  centerPulseWidthUs_(1500),
  maximumPulseWidthUs_(1700),
  currentPulseWidthUs_(1500),
  requestedSteeringCommand_(0.0F),
  currentSteeringCommand_(0.0F),
  lastSteeringUpdateTimeMs_(0),
  initialized_(false)
{
}

// Initializes the ESP32 PWM Hardware returns true if success
bool ServoController::begin()
{
  initialized_ = ledcAttach(
    pin_,
    frequencyHz_,
    resolutionBits_
  );

  if (!initialized_) {
    return false;
  }

  center();
  return true;
}

// Allows the requested value to be ramped up to instead of jumping directly to it
void ServoController::update()
{
    if (!initialized_) {
        return;
    }

    const uint32_t currentTimeMs = millis();

    const uint32_t elapsedTimeMs =
        currentTimeMs - lastSteeringUpdateTimeMs_;

    // Only update at the interval we specified
    if (elapsedTimeMs < STEERING_UPDATE_INTERVAL_MS) {
        return;
    }

    lastSteeringUpdateTimeMs_ = currentTimeMs;

    // Calculate how far steering is allowed to move
    // during this amount of time
    const float maximumStep =
        STEERING_RATE_PER_SECOND *
        (
            static_cast<float>(elapsedTimeMs) /
            1000.0F
        );

    // Move toward requested steering
    if (currentSteeringCommand_ < requestedSteeringCommand_) {

        currentSteeringCommand_ += maximumStep;

        // Prevent overshooting the target
        if (
            currentSteeringCommand_ >
            requestedSteeringCommand_
        ) {
            currentSteeringCommand_ =
                requestedSteeringCommand_;
        }
    }
    else if (
        currentSteeringCommand_ >
        requestedSteeringCommand_
    ) {

        currentSteeringCommand_ -= maximumStep;

        // Prevent overshooting the target
        if (
            currentSteeringCommand_ <
            requestedSteeringCommand_
        ) {
            currentSteeringCommand_ =
                requestedSteeringCommand_;
        }
    }

    const uint16_t targetPulseWidthUs =
        normalizedSteeringToPulseWidth(
            currentSteeringCommand_
        );

    setPulseWidthUs(targetPulseWidthUs);
}
// Convenience function so I don't have to set PW everytime I want center
void ServoController::center()
{
    requestedSteeringCommand_ = 0.0F;
    currentSteeringCommand_ = 0.0F;
    
    setPulseWidthUs(centerPulseWidthUs_);
}

// Central output method
void ServoController::setPulseWidthUs(uint16_t pulseWidthUs)
{
    // Confirm hardware initialization
    if (!initialized_) {
        return;
    }

    // Clamp the requested pulse so it does not exceed the safe range
    const uint16_t safePulseWidthUs =
        clampPulseWidth(pulseWidthUs);

    // Convert pulse width in microseconds to an LEDC duty value
    const uint32_t duty =
        microsecondsToDuty(safePulseWidthUs);

    // Send the duty value to the ESP32 PWM hardware
    ledcWrite(pin_, duty);

    // Record the value that was actually sent
    currentPulseWidthUs_ = safePulseWidthUs;
}

// This function normalizes the input values so we dont have any values we dont want
void ServoController::setSteeringNormalized(float steeringCommand)
{
    if (steeringCommand < -1.0F) {
        steeringCommand = -1.0F;
    }

    if (steeringCommand > 1.0F) {
        steeringCommand = 1.0F;
    }

    // Deadband
    if (
        steeringCommand >= -STEERING_DEADBAND &&
        steeringCommand <= STEERING_DEADBAND
    ) {
        steeringCommand = 0.0F;
    }

    // Only store what we WANT
    requestedSteeringCommand_ = steeringCommand;
}

// get function to retrieve PW value
uint16_t ServoController::getCurrentPulseWidthUs() const
{
    return currentPulseWidthUs_;
}

// Same function we have been using to convert to duty
uint32_t ServoController::microsecondsToDuty(
    uint16_t pulseWidthUs
) const
{
    const uint32_t pwmPeriodUs =
        1000000UL / frequencyHz_;

    const uint32_t maximumDuty =
        (1UL << resolutionBits_) - 1UL;

    return static_cast<uint32_t>(
        (
            static_cast<uint64_t>(pulseWidthUs) *
            maximumDuty
        ) /
        pwmPeriodUs
    );
}

// Limits Pulsewidth to the range specified
uint16_t ServoController::clampPulseWidth(
    uint16_t pulseWidthUs
) const
{
    if (pulseWidthUs < minimumPulseWidthUs_) {
        return minimumPulseWidthUs_;
    }

    if (pulseWidthUs > maximumPulseWidthUs_) {
        return maximumPulseWidthUs_;
    }

    return pulseWidthUs;
}

// Does the math of the conversion so we do not have to do so
uint16_t ServoController::normalizedSteeringToPulseWidth(
    float steeringCommand
) const
{
    uint16_t targetPulseWidthUs = centerPulseWidthUs_;

    if (steeringCommand < 0.0F) {
        const float steeringRangeUs =
            static_cast<float>(
                centerPulseWidthUs_ - minimumPulseWidthUs_
            );

        targetPulseWidthUs = static_cast<uint16_t>(
            centerPulseWidthUs_ +
            steeringCommand * steeringRangeUs
        );
    }
    else {
        const float steeringRangeUs =
            static_cast<float>(
                maximumPulseWidthUs_ - centerPulseWidthUs_
            );

        targetPulseWidthUs = static_cast<uint16_t>(
            centerPulseWidthUs_ +
            steeringCommand * steeringRangeUs
        );
    }

    return targetPulseWidthUs;
}