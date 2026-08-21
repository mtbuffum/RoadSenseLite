#include <Arduino.h>

constexpr uint8_t STEERING_PIN = 18;
constexpr uint8_t THROTTLE_PIN = 19;

constexpr uint32_t PWM_FREQUENCY_HZ = 50;
constexpr uint8_t PWM_RESOLUTION_BITS = 16;

constexpr uint16_t STEERING_LEFT_US   = 1350;
constexpr uint16_t STEERING_CENTER_US = 1500;
constexpr uint16_t STEERING_RIGHT_US  = 1650;

constexpr uint16_t THROTTLE_NEUTRAL_US = 1500;

uint32_t microsecondsToDuty(uint16_t pulseWidthUs)
{
    constexpr uint32_t pwmPeriodUs = 1000000UL / PWM_FREQUENCY_HZ;
    constexpr uint32_t maximumDuty = (1UL << PWM_RESOLUTION_BITS) - 1UL;

    return static_cast<uint32_t>(
        (static_cast<uint64_t>(pulseWidthUs) * maximumDuty) / pwmPeriodUs
    );
}

void setPulse(uint8_t pin, uint16_t pulseUs)
{
    ledcWrite(pin, microsecondsToDuty(pulseUs));
}

void setup()
{
    Serial.begin(115200);

    ledcAttach(STEERING_PIN, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);
    ledcAttach(THROTTLE_PIN, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);

    setPulse(THROTTLE_PIN, THROTTLE_NEUTRAL_US);
    setPulse(STEERING_PIN, STEERING_CENTER_US);

    Serial.println("Starting steering test.");
    delay(2000);
}

void loop()
{
    Serial.println("Left");
    setPulse(STEERING_PIN, STEERING_LEFT_US);
    delay(1500);

    Serial.println("Center");
    setPulse(STEERING_PIN, STEERING_CENTER_US);
    delay(1500);

    Serial.println("Right");
    setPulse(STEERING_PIN, STEERING_RIGHT_US);
    delay(1500);

    Serial.println("Center");
    setPulse(STEERING_PIN, STEERING_CENTER_US);
    delay(1500);
}