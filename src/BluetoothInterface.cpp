#include "BluetoothInterface.h"

// Constructor
BluetoothInterface::BluetoothInterface(
    const char* deviceName
)
    : deviceName_(deviceName),
      receiveBuffer_(""),
      command_{0.0F, 0.0F},
      newCommandAvailable_(false)
{
}

// Start Bluetooth and make the ESP32 available 
bool BluetoothInterface::begin()
{
    const bool started = 
        bluetoothSerial_.begin(deviceName_);

    if(!started) {
        return false;
    }

    receiveBuffer_.reserve(64);

    return true;
}

void BluetoothInterface::update()
{
    while (bluetoothSerial_.available() > 0) {
        const char incomingCharacter = 
            static_cast<char>(
                bluetoothSerial_.read()
            );
        
        if(incomingCharacter == '\n') {
            receiveBuffer_.trim();

            if(receiveBuffer_.length() > 0){
                processLine(receiveBuffer_);
            }

            receiveBuffer_ = "";

        }

        // Ignore carriage return
        else if(incomingCharacter != '\r'){
            if(receiveBuffer_.length() < 63) {
                receiveBuffer_ += incomingCharacter;
            }
            else {
                receiveBuffer_ = "";

                bluetoothSerial_.print(
                    "Error: Command too Long."
                );
            }
        }
    }
}

void BluetoothInterface::processLine(const String& line)
{
    // Find the comma separating steering and throttle
    const int commaIndex = line.indexOf(',');

    if (commaIndex < 0) {
        bluetoothSerial_.println(
            "Error: missing comma."
        );
        return;
    }

    // Split command into steering and throttle sections
    const String steeringPart =
        line.substring(0, commaIndex);

    const String throttlePart =
        line.substring(commaIndex + 1);

    // Check command format
    if (!steeringPart.startsWith("S:")) {
        bluetoothSerial_.println(
            "Error: steering must begin with S:."
        );
        return;
    }

    if (!throttlePart.startsWith("T:")) {
        bluetoothSerial_.println(
            "Error: throttle must begin with T:."
        );
        return;
    }

    // Extract the numeric text
    const String steeringValueText =
        steeringPart.substring(2);

    const String throttleValueText =
        throttlePart.substring(2);

    // Make sure values actually exist
    if (
        steeringValueText.length() == 0 ||
        throttleValueText.length() == 0
    ) {
        bluetoothSerial_.println(
            "Error: command value missing."
        );
        return;
    }

    // Convert text into floats
    const float parsedSteering =
        steeringValueText.toFloat();

    const float parsedThrottle =
        throttleValueText.toFloat();

    // Store the complete VehicleCommand
    command_.steering =
        clampNormalized(parsedSteering);

    command_.throttle =
        clampNormalized(parsedThrottle);

    // Tell main that a new Bluetooth command is ready
    newCommandAvailable_ = true;

    // Send confirmation back over Bluetooth
    // bluetoothSerial_.print(
    //     "Accepted: steering="
    // );

    // bluetoothSerial_.print(
    //     command_.steering,
    //     2
    // );

    // bluetoothSerial_.print(
    //     ", throttle="
    // );

    // bluetoothSerial_.println(
    //     command_.throttle,
    //     2
    // );
}

float BluetoothInterface::clampNormalized(
    float value
) const
{
    if (value < -1.0F) {
        return -1.0F;
    }

    if (value > 1.0F) {
        return 1.0F;
    }

    return value;
}

bool BluetoothInterface::hasNewCommand() const
{
    return newCommandAvailable_;
}

VehicleCommand BluetoothInterface::getCommand() const
{
    return command_;
}

void BluetoothInterface::clearNewCommandFlag()
{
    newCommandAvailable_ = false;
}

