#ifndef COMMAND_MANAGER_H
#define COMMAND_MANAGER_H

#include <Arduino.h>

#include "SerialInterface.h"
#include "BluetoothInterface.h"
#include "VehicleController.h"
#include "VehicleCommand.h"
#include "ControlSource.h"

class CommandManager
{
public:
    CommandManager(
        SerialInterface& serialInterface,
        BluetoothInterface& bluetoothInterface,
        VehicleController& vehicleController,
        uint32_t commandTimeoutMs = 10000 
        );

        /*Checks both the sources, manages the ownership,
        and handles the timeout failsafe*/
        void update();

        // Allows main to inspect what interface has control
        ControlSource getActiveControlSource() const;


private:
    // Handles a valid command from a particular source.
    void handleCommand(
        ControlSource source,
        const VehicleCommand& command
    );

    SerialInterface& serialInterface_;
    BluetoothInterface& bluetoothInterface_;
    VehicleController& vehicleController_;

    uint32_t commandTimeoutMs_;
    uint32_t lastCommandTimeMs_;

    bool commandTimedOut_;

    ControlSource activeControlSource_;
};

#endif  