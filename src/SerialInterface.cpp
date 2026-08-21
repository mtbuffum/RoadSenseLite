#include "SerialInterface.h"

// Contsructor
SerialInterface::SerialInterface(
    HardwareSerial& serialPort,
    uint32_t baudRate
) //map default values
    : serialPort_(serialPort),
      baudRate_(baudRate),
      receiveBuffer_(""),
      steeringCommand_(0.0F),
      throttleCommand_(0.0F),
      newCommandAvailable_(false)
{
}
// Start Serial and set baud
void SerialInterface::begin()
{
    // From arduino.h essentially becomes Serial.begin(115200);
    serialPort_.begin(baudRate_);

    // Reserve about 64 characters for the Arduino String object
    receiveBuffer_.reserve(64);

    // Interface
    serialPort_.println("Serial interface ready.");
    serialPort_.println("Command format: S:<steering>,T:<throttle>");
}

void SerialInterface::update()
{
    // available returns number of unread characters currently waiting in buffer
    while (serialPort_.available() > 0) {
      // Read one character type const because it should'nt change after its read
        const char incomingCharacter =
          // .read() returns next unread byte as an int
            static_cast<char>(serialPort_.read());

        // if its a new line
        if (incomingCharacter == '\n') {
          // removes white space
            receiveBuffer_.trim();
            // avoid processing empty commands
            if (receiveBuffer_.length() > 0) {
                processLine(receiveBuffer_);
            }
            // reset receive buffer
            receiveBuffer_ = "";
        }
        // Ignore carriage returns
        else if (incomingCharacter != '\r') {
            // 63 chars plus the NILL terminator
            if (receiveBuffer_.length() < 63) {
                // append char to receiveBuffer
                receiveBuffer_ += incomingCharacter;
            }
            else {
                receiveBuffer_ = "";

                serialPort_.println(
                    "Error: command too long."
                );
            }
        }
    }
}

// Gets new command
bool SerialInterface::hasNewCommand() const
{
    return newCommandAvailable_;
}

VehicleCommand SerialInterface::getCommand() const
{
    VehicleCommand command;

    command.steering = steeringCommand_;
    command.throttle = throttleCommand_;

    return command;
}

// Gets Steering Command
float SerialInterface::getSteeringCommand() const
{
    return steeringCommand_;
}

// Gets Throttle Command
float SerialInterface::getThrottleCommand() const
{
    return throttleCommand_;
}

// Sets New command to false
void SerialInterface::clearNewCommandFlag()
{
    newCommandAvailable_ = false;
}

// Processes line with "read only" access because we pass it as cosnt String
void SerialInterface::processLine(const String& line)
{
    // Find where the comma is in the line
    const int commaIndex = line.indexOf(',');

    // indexOf() returns -1 if not found so we error if its not found
    if (commaIndex < 0) {
        serialPort_.println(
            "Error: missing comma."
        );
        return;
    }

    // Extract Steering Section
    const String steeringPart =
        line.substring(0, commaIndex);

    // Extract Throttle Section
    const String throttlePart =
        line.substring(commaIndex + 1);

    // Wrong Format Error
    if (!steeringPart.startsWith("S:")) {
        serialPort_.println(
            "Error: steering must begin with S:."
        );
        return;
    }

    // Wrong Format Error
    if (!throttlePart.startsWith("T:")) {
        serialPort_.println(
            "Error: throttle must begin with T:."
        );
        return;
    }

    // Extract actual value from Steering section
    const String steeringValueText =
        steeringPart.substring(2);

    // Extract actual value from throttle section
    const String throttleValueText =
        throttlePart.substring(2);

    // Error if value is not there
    if (
        steeringValueText.length() == 0 ||
        throttleValueText.length() == 0
    ) {
        serialPort_.println(
            "Error: command value missing."
        );
        return;
    }

    // Convert values from text to float
    const float parsedSteering =
        steeringValueText.toFloat();

    const float parsedThrottle =
        throttleValueText.toFloat();

    // Make sure it is range we want
    steeringCommand_ =
        clampNormalized(parsedSteering);

    throttleCommand_ =
        clampNormalized(parsedThrottle);

    // Set new command available to true showing that line has been processed and ready for new
    newCommandAvailable_ = true;

    // Interface
    serialPort_.print("Accepted: steering=");
    serialPort_.print(steeringCommand_, 2);

    serialPort_.print(", throttle=");
    serialPort_.println(throttleCommand_, 2);
}

// Assures value are in range I want
float SerialInterface::clampNormalized(float value) const
{
    if (value < -1.0F) {
        return -1.0F;
    }

    if (value > 1.0F) {
        return 1.0F;
    }

    return value;
}