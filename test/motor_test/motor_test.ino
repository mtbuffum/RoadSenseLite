#include <Arduino.h>

constexpr uint8_t STEERING_PIN = 18;
constexpr uint8_t THROTTLE_PIN = 19;

constexpr uint32_t PWM_FREQUENCY_HZ = 50;
constexpr uint8_t PWM_RESOLUTION_BITS = 16;

constexpr uint16_t STEERING_CENTER_US = 1500;
constexpr uint16_t THROTTLE_NEUTRAL_US = 1500;

// Extremely small test command
//Was 1560 before but that was still in the dead zone
constexpr uint16_t THROTTLE_TEST_US = 1580;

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

    setPulse(STEERING_PIN, STEERING_CENTER_US);
    setPulse(THROTTLE_PIN, THROTTLE_NEUTRAL_US);

    Serial.println("Neutral active. Waiting 5 seconds.");
    delay(5000);

    for (int i = 1; i <= 3; i++) {
        Serial.print("Motor pulse ");
        Serial.println(i);

        setPulse(THROTTLE_PIN, THROTTLE_TEST_US);
        delay(700);

        setPulse(THROTTLE_PIN, THROTTLE_NEUTRAL_US);
        delay(1500);
    }

    Serial.println("Test complete. Holding neutral.");
}

void loop()
{
    setPulse(STEERING_PIN, STEERING_CENTER_US);
    setPulse(THROTTLE_PIN, THROTTLE_NEUTRAL_US);
    delay(20);
}