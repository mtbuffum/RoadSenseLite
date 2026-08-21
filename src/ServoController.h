#ifndef SERVO_CONTROLLER_H
#define SERVO_CONTROLLER_H

#include <Arduino.h>

class ServoController
{
public:
    // Constructor
    ServoController(
        uint8_t pin,
        uint32_t frequencyHz = 50,
        uint8_t resolutionBits = 16
    );

    // Initializes the ESP32 PWM Hardware
    bool begin();

    // Update function to handle the ramping 
    void update();

    // Commands the steering to its Center Position
    void center();

    // Sends a direct pulse-width command, such as 1580 us
    void setPulseWidthUs(uint16_t pulseWidthUs);

    /* Lets us control steering as a simpler range:
       -1.0 = Maximum Left
        0.0 = Center
        1.0 = Maximum Right*/
    void setSteeringNormalized(float steeringCommand);

    // Returns the pulse width most recently commanded
    uint16_t getCurrentPulseWidthUs() const;

private:
    // Same ms to Duty as before
    uint32_t microsecondsToDuty(uint16_t pulseWidthUs) const;

    // Keeps our commanded pw in the range we want it
    uint16_t clampPulseWidth(uint16_t pulseWidthUs) const;

    uint16_t normalizedSteeringToPulseWidth(float steeringCommand) const;
    
    // Servo Steering Deadband variable
    static constexpr float STEERING_DEADBAND = 0.05F;

    // the ramping vaule and interval to ramp by
    static constexpr float STEERING_RATE_PER_SECOND = 2.0F;
    static constexpr float STEERING_UPDATE_INTERVAL_MS = 20;

    uint8_t pin_;
    uint32_t frequencyHz_;
    uint8_t resolutionBits_;

    uint16_t minimumPulseWidthUs_;
    uint16_t centerPulseWidthUs_;
    uint16_t maximumPulseWidthUs_;
    uint16_t currentPulseWidthUs_;

    // new variables for continuos ramping
    float requestedSteeringCommand_;
    float currentSteeringCommand_;

    // Variable to see when the last time the steering was updated
    uint32_t lastSteeringUpdateTimeMs_;

    // to see if begin() successfully configured hardware
    bool initialized_;
};

#endif