#include "MotorController.h"

//ESSENTIALLY THE EXACT SAME FILE!
MotorController::MotorController(
    uint8_t pin,
    uint32_t frequencyHz,
    uint8_t resolutionBits
)
    : pin_(pin),
      frequencyHz_(frequencyHz),
      resolutionBits_(resolutionBits),
      // I am setting the range really low because to still test functionality I want these ranges low so it does not just take off on me
      minimumPulseWidthUs_(1400),
      neutralPulseWidthUs_(1500),
      maximumPulseWidthUs_(1600),
      currentPulseWidthUs_(1500),
      // Added this because in order to see whether or not it needs to brake before changing
      requestedThrottleCommand_(0.0F),
      currentThrottleCommand_(0.0F),
      currentState_(State::Neutral),
      stateStartTimeMs_(0),
      lastThrottleUpdateTimeMs_(0),
      // Added this to constructor to make sure the current state starts in Neutral which is what we set PWM to initialize to

      initialized_(false)
{
}

bool MotorController::begin()
{
    initialized_ = ledcAttach(
        pin_,
        frequencyHz_,
        resolutionBits_
    );

    if (!initialized_) {
        return false;
    }

    stop();
    return true;
}

void MotorController::update()
{
    if (!initialized_) {
        return;
    }

    const uint32_t currentTimeMs = millis();

    // Time spent in current motor state
    const uint32_t stateElapsedTimeMs =
        currentTimeMs - stateStartTimeMs_;

    // Time since last throttle ramp update
    const uint32_t throttleElapsedTimeMs =
        currentTimeMs - lastThrottleUpdateTimeMs_;

    switch (currentState_) {

        // =========================================
        // NEUTRAL
        // =========================================
        case State::Neutral:
        {
            currentThrottleCommand_ = 0.0F;

            if (requestedThrottleCommand_ > 0.0F) {

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Forward);
            }
            else if (requestedThrottleCommand_ < 0.0F) {

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Reverse);
            }
            else {
                setPulseWidthUs(
                    neutralPulseWidthUs_
                );
            }

            break;
        }

        // =========================================
        // FORWARD
        // =========================================
        case State::Forward:
        {
            // Forward or slowing toward neutral
            if (requestedThrottleCommand_ >= 0.0F) {

                if (
                    throttleElapsedTimeMs >=
                    THROTTLE_UPDATE_INTERVAL_MS
                ) {
                    updateThrottleRamp(
                        throttleElapsedTimeMs
                    );

                    lastThrottleUpdateTimeMs_ =
                        currentTimeMs;

                    const uint16_t targetPulseWidthUs =
                        normalizedThrottleToPulseWidth(
                            currentThrottleCommand_
                        );

                    setPulseWidthUs(
                        targetPulseWidthUs
                    );

                    // Finished ramping down to neutral
                    if (
                        requestedThrottleCommand_ == 0.0F &&
                        currentThrottleCommand_ == 0.0F
                    ) {
                        enterState(State::Neutral);
                    }
                }
            }

            // Reverse requested while moving forward
            else {
                const uint16_t brakingPulseWidthUs =
                    normalizedThrottleToPulseWidth(
                        requestedThrottleCommand_
                    );

                // Braking must happen immediately
                setPulseWidthUs(
                    brakingPulseWidthUs
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Braking);
            }

            break;
        }

        // =========================================
        // BRAKING
        // =========================================
        case State::Braking:
        {
            // Reverse request cancelled;
            // driver wants forward again
            if (requestedThrottleCommand_ > 0.0F) {

                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Forward);
            }

            // Stop requested
            else if (
                requestedThrottleCommand_ == 0.0F
            ) {
                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Neutral);
            }

            // Brake period finished
            else if (
                stateElapsedTimeMs >=
                BRAKING_DURATION_MS
            ) {
                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(
                    State::ReverseArming
                );
            }

            break;
        }

        // =========================================
        // REVERSE ARMING
        // =========================================
        case State::ReverseArming:
        {
            // Driver changed mind and wants forward
            if (requestedThrottleCommand_ > 0.0F) {

                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Forward);
            }

            // Stop requested
            else if (
                requestedThrottleCommand_ == 0.0F
            ) {
                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Neutral);
            }

            // ESC has spent enough time at neutral
            else if (
                stateElapsedTimeMs >=
                REVERSE_ARMING_DURATION_MS
            ) {
                // Send the second negative pulse that tells
                // the ESC to actually enter reverse
                const uint16_t reversePulseWidthUs =
                    normalizedThrottleToPulseWidth(
                        requestedThrottleCommand_
                    );

                setPulseWidthUs(
                    reversePulseWidthUs
                );

                currentThrottleCommand_ =
                    requestedThrottleCommand_;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Reverse);
            }

            break;
        }

        // =========================================
        // REVERSE
        // =========================================
        case State::Reverse:
        {
            // Reverse or slowing toward neutral
            if (requestedThrottleCommand_ <= 0.0F) {

                if (
                    throttleElapsedTimeMs >=
                    THROTTLE_UPDATE_INTERVAL_MS
                ) {
                    updateThrottleRamp(
                        throttleElapsedTimeMs
                    );

                    lastThrottleUpdateTimeMs_ =
                        currentTimeMs;

                    const uint16_t targetPulseWidthUs =
                        normalizedThrottleToPulseWidth(
                            currentThrottleCommand_
                        );

                    setPulseWidthUs(
                        targetPulseWidthUs
                    );

                    // Finished ramping back to neutral
                    if (
                        requestedThrottleCommand_ == 0.0F &&
                        currentThrottleCommand_ == 0.0F
                    ) {
                        enterState(State::Neutral);
                    }
                }
            }

            // Forward requested while reversing
            else {
                // Safely return to neutral first
                setPulseWidthUs(
                    neutralPulseWidthUs_
                );

                currentThrottleCommand_ = 0.0F;

                lastThrottleUpdateTimeMs_ =
                    currentTimeMs;

                enterState(State::Forward);
            }

            break;
        }
    }
}


void MotorController::enterState(State newState)
{
  // update these two variables to new state change vars
  currentState_ = newState;
  stateStartTimeMs_ = millis();
}

// Update function to allow for ramping values
void MotorController::updateThrottleRamp(
    uint32_t elapsedTimeMs
)
{
    const float maximumStep =
        THROTTLE_RATE_PER_SECOND *
        (
            static_cast<float>(elapsedTimeMs) /
            1000.0F
        );

    if (
        currentThrottleCommand_ <
        requestedThrottleCommand_
    ) {
        currentThrottleCommand_ += maximumStep;

        if (
            currentThrottleCommand_ >
            requestedThrottleCommand_
        ) {
            currentThrottleCommand_ =
                requestedThrottleCommand_;
        }
    }
    else if (
        currentThrottleCommand_ >
        requestedThrottleCommand_
    ) {
        currentThrottleCommand_ -= maximumStep;

        if (
            currentThrottleCommand_ <
            requestedThrottleCommand_
        ) {
            currentThrottleCommand_ =
                requestedThrottleCommand_;
        }
    }
}

// Does the same thing as Set normalized did but now we just calculate it and do not send to esc
uint16_t MotorController::normalizedThrottleToPulseWidth(
    float throttleCommand
) const
{
    uint16_t targetPulseWidthUs = neutralPulseWidthUs_;

    if (throttleCommand < 0.0F) {
        const float reverseRangeUs =
            static_cast<float>(
                neutralPulseWidthUs_ - minimumPulseWidthUs_
            );

        targetPulseWidthUs = static_cast<uint16_t>(
            neutralPulseWidthUs_ +
            throttleCommand * reverseRangeUs
        );
    }
    else {
        const float forwardRangeUs =
            static_cast<float>(
                maximumPulseWidthUs_ - neutralPulseWidthUs_
            );

        targetPulseWidthUs = static_cast<uint16_t>(
            neutralPulseWidthUs_ +
            throttleCommand * forwardRangeUs
        );
    }

    return targetPulseWidthUs;
}

void MotorController::stop()
{
    if (!initialized_) {
        return;
    }

    requestedThrottleCommand_ = 0.0F;
    currentThrottleCommand_ = 0.0F;

    lastThrottleUpdateTimeMs_ = millis();

    setPulseWidthUs(neutralPulseWidthUs_);

    enterState(State::Neutral);
}


void MotorController::setPulseWidthUs(uint16_t pulseWidthUs)
{
    if (!initialized_) {
        return;
    }

    const uint16_t safePulseWidthUs =
        clampPulseWidth(pulseWidthUs);

    const uint32_t duty =
        microsecondsToDuty(safePulseWidthUs);

    ledcWrite(pin_, duty);

    currentPulseWidthUs_ = safePulseWidthUs;
}

// NOTE: now this just clamps values stores command
void MotorController::setThrottleNormalized(float throttleCommand)
{
    if (throttleCommand < -1.0F) {
        throttleCommand = -1.0F;
    }

    if (throttleCommand > 1.0F) {
        throttleCommand = 1.0F;
    }

    // Deadband
    if (
        throttleCommand >= -THROTTLE_DEADBAND &&
        throttleCommand <= THROTTLE_DEADBAND
    ){
        throttleCommand = 0.0F;
    }

    requestedThrottleCommand_ = throttleCommand;

}

uint16_t MotorController::getCurrentPulseWidthUs() const
{
    return currentPulseWidthUs_;
}

MotorController::State MotorController::getCurrentState()const 
{
    return currentState_;
}

uint32_t MotorController::microsecondsToDuty(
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

uint16_t MotorController::clampPulseWidth(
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