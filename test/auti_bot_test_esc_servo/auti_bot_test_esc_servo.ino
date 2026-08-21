#include <Arduino.h>

constexpr uint8_t STEERING_PIN = 18;
constexpr uint8_t THROTTLE_PIN = 19;

constexpr uint32_t PWM_FREQUENCY_HZ = 50;
constexpr uint8_t PWM_RESOLUTION_BITS = 16;

constexpr uint16_t STEERING_CENTER_US = 1500;
constexpr uint16_t THROTTLE_NEUTRAL_US = 1500;

uint32_t microsecondsToDuty(uint16_t pulseWidthUs)
{
    constexpr uint32_t pwmPeriodUs = 1000000UL / PWM_FREQUENCY_HZ;
    constexpr uint32_t maximumDuty =
        (1UL << PWM_RESOLUTION_BITS) - 1UL;

    return static_cast<uint32_t>(
        (static_cast<uint64_t>(pulseWidthUs) * maximumDuty) /
        pwmPeriodUs
    );
}

void setup()
{
    Serial.begin(115200);

    bool steeringAttached =
        ledcAttach(STEERING_PIN, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);

    bool throttleAttached =
        ledcAttach(THROTTLE_PIN, PWM_FREQUENCY_HZ, PWM_RESOLUTION_BITS);

    if (!steeringAttached || !throttleAttached) {
        Serial.println("ERROR: PWM setup failed.");
        while (true) {
            delay(1000);
        }
    }

    ledcWrite(
        STEERING_PIN,
        microsecondsToDuty(STEERING_CENTER_US)
    );

    ledcWrite(
        THROTTLE_PIN,
        microsecondsToDuty(THROTTLE_NEUTRAL_US)
    );

    Serial.println("Steering centered.");
    Serial.println("Throttle neutral.");
    Serial.println("Safe startup signal active.");
}

void loop()
{
    // Continually refresh safe commands.
    ledcWrite(
        STEERING_PIN,
        microsecondsToDuty(STEERING_CENTER_US)
    );

    ledcWrite(
        THROTTLE_PIN,
        microsecondsToDuty(THROTTLE_NEUTRAL_US)
    );

    delay(20);
}