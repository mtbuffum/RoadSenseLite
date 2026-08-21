#ifndef BLUETOOTH_INTERFACE_H
#define BLUETOOTH_INTERFACE_H

#include <Arduino.h>
#include "BluetoothSerial.h"
#include "VehicleCommand.h"

class BluetoothInterface
{
public:
    BluetoothInterface(
        const char* deviceName = "RoadSenseLite"
    );

    bool begin();

    void update();

    bool hasNewCommand() const;

    VehicleCommand getCommand() const;

    void clearNewCommandFlag();

private:
    void processLine(const String& line);

    float clampNormalized(float value) const;

    BluetoothSerial bluetoothSerial_;

    const char* deviceName_;

    String receiveBuffer_;

    VehicleCommand command_;

    bool newCommandAvailable_;
};

#endif