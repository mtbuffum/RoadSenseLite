#ifndef MOTOR_CONTROLLER_H
#define MOTOR_CONTROLLER_H

#include <Arduino.h>

class MotorController
{
public:
    /* The enum allows us to define a fixed set of named values so instead of holidng
    every value as int state = 2 or whatever number we can instead code it to be something
    like State currentState_ = State::Braking; which is much easier to read!*/
    enum class State : uint8_t //int8 because the esp only needs a tiny value to distinguish between 5 states
    {
        Neutral, // Neutral pulse width
        Forward, // apply forward throttle
        Braking, // negative command received while moving forward so ESC interprets as braking
        ReverseArming, // the controller has teturned the ESC to neutral and is waiting before issuing negative command
        Reverse // apply throttle backwards
    };

    MotorController(
        uint8_t pin,
        uint32_t frequencyHz = 50,
        uint8_t resolutionBits = 16
    );

    bool begin();

    /* This function is the key and will inspect: current state, requested throttle and
    how much time has passed. Then it will advance the controller one step at a time.
    This is because if the car was moving forward and a command of -0.4F was received the car
    cannot go immediatly to reverse so update makes sure that it brakes waits and sets neutral
    waits and then applies revers. */
    void update();

    void stop();

    void setPulseWidthUs(uint16_t pulseWidthUs);

    void setThrottleNormalized(float throttleCommand);

    uint16_t getCurrentPulseWidthUs() const;

    // Function that will allow us to debug more naturally
    State getCurrentState() const;

private:
    // Constants for how long to brake for and how long to set back to neutral
    // right now these are safe initial values of 500 ms but will change later.
    static constexpr uint32_t BRAKING_DURATION_MS = 500;
    static constexpr uint32_t REVERSE_ARMING_DURATION_MS =500;

    // This Variable is for the deadband
    static constexpr float THROTTLE_DEADBAND = 0.05F;

    // Throttle value and update interval for ramping
    static constexpr float THROTTLE_RATE_PER_SECOND = 1.5F;
    static constexpr uint32_t THROTTLE_UPDATE_INTERVAL_MS =20;

    // After the controller changes state it has to update current state and start time
    //that is what this function will do
    void enterState(State newState);

    void updateThrottleRamp(uint32_t elapsedTimeMs);
    
    // We no longer want setThrottleNormalized to send straight to esc because we need to calculate before
    //this function is a seperate function to calculate normalized value without sending to esc
    uint16_t normalizedThrottleToPulseWidth(
      float throttleCommand
    ) const;

    uint32_t microsecondsToDuty(
        uint16_t pulseWidthUs
    ) const;

    uint16_t clampPulseWidth(
        uint16_t pulseWidthUs
    ) const;

    uint8_t pin_;
    uint32_t frequencyHz_;
    uint8_t resolutionBits_;

    uint16_t minimumPulseWidthUs_;
    uint16_t neutralPulseWidthUs_;
    uint16_t maximumPulseWidthUs_;
    uint16_t currentPulseWidthUs_;

    // This variable allows us to know whether or not braking is needed because we can take
    // the existing currentpulse width the requested command and the current state and calculate the new state
    float requestedThrottleCommand_;
    float currentThrottleCommand_;

    // This variable stores the current state of the throttle so the proper calculations can be done
    State currentState_;

    // Timing variables
    uint32_t stateStartTimeMs_;
    uint32_t lastThrottleUpdateTimeMs_;

    bool initialized_;
};

#endif