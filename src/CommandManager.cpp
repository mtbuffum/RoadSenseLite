#include "CommandManager.h"

CommandManager::CommandManager(
    SerialInterface& serialInterface,
    BluetoothInterface& bluetoothInterface,
    VehicleController& vehicleController,
    uint32_t commandTimeoutMs
)
    : serialInterface_(serialInterface),
      bluetoothInterface_(bluetoothInterface),
      vehicleController_(vehicleController),
      commandTimeoutMs_(commandTimeoutMs),
      lastCommandTimeMs_(0),
      commandTimedOut_(false),
      activeControlSource_(ControlSource::None)
{
}

ControlSource CommandManager::getActiveControlSource() const
{
    return activeControlSource_;
}

void CommandManager::handleCommand(
    ControlSource source,
    const VehicleCommand& command
)
{
    // Accept command only if it is None or if it already has control
    if (activeControlSource_ == ControlSource::None || activeControlSource_ == source)
    {
        activeControlSource_ = source;

        lastCommandTimeMs_ = millis();

        commandTimedOut_ = false;

        vehicleController_.setCommand(
            command.steering,
            command.throttle
        );
    }
}

// This is the function that reads from the USB reads from the Bluetooth and updates commands
void CommandManager::update()
{
    /* Give both communication interfaces a chance
     to receive and process incoming data.*/
    serialInterface_.update();
    bluetoothInterface_.update();

    // USB SERIAL COMMAND
    if (serialInterface_.hasNewCommand()) {

        const VehicleCommand command =
            serialInterface_.getCommand();

        handleCommand(
            ControlSource::UsbSerial,
            command
        );

        // Clear the flag even if USB did not own control.
        serialInterface_.clearNewCommandFlag();
    }

    // BLUETOOTH COMMAND
    if (bluetoothInterface_.hasNewCommand()) {

        const VehicleCommand command =
            bluetoothInterface_.getCommand();

        handleCommand(
            ControlSource::Bluetooth,
            command
        );

        // Clear the flag even if Bluetooth did not own control.
        bluetoothInterface_.clearNewCommandFlag();
    }

    if (activeControlSource_ != ControlSource::None && !commandTimedOut_ && millis() - lastCommandTimeMs_ >= commandTimeoutMs_) {
        vehicleController_.stop();

        commandTimedOut_ = true;

        activeControlSource_ =
            ControlSource::None;
    }
}