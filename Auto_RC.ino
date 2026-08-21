#include <Arduino.h>

#include "src/ServoController.h"
#include "src/MotorController.h"
#include "src/SerialInterface.h"
#include "src/VehicleController.h"
#include "src/BluetoothInterface.h"
#include "src/ControlSource.h"
#include "src/CommandManager.h"

// Set Hardware and PWM variables
constexpr uint8_t STEERING_PIN = 18;
constexpr uint8_t THROTTLE_PIN = 19;

constexpr uint32_t PWM_FREQUENCY_HZ = 50;
constexpr uint8_t PWM_RESOLUTION_BITS = 16;

// Variable for Command timeout saftey feature
constexpr uint32_t COMMAND_TIMEOUT_MS = 10000;

// Create all objects
ServoController steeringController(
  STEERING_PIN,
  PWM_FREQUENCY_HZ,
  PWM_RESOLUTION_BITS
);

MotorController motorController(
  THROTTLE_PIN,
  PWM_FREQUENCY_HZ,
  PWM_RESOLUTION_BITS
);

VehicleController vehicleController(
  steeringController,
  motorController
);

SerialInterface serialInterface(
  Serial,
  115200
);

BluetoothInterface bluetoothInterface(
    "RoadSenseLite"
);

CommandManager commandManager(
  serialInterface,
  bluetoothInterface,
  vehicleController,
  COMMAND_TIMEOUT_MS
);

// Global variable: both setup() and loop() can access it
MotorController::State lastMotorState =
    MotorController::State::Neutral;

ControlSource lastControlSource =
    ControlSource::None;

// For displaying the current state of the car
void printMotorState(MotorController::State state)
{
    Serial.print("Motor state: ");

    switch (state) {
        case MotorController::State::Neutral:
            Serial.println("Neutral");
            break;

        case MotorController::State::Forward:
            Serial.println("Forward");
            break;

        case MotorController::State::Braking:
            Serial.println("Braking");
            break;

        case MotorController::State::ReverseArming:
            Serial.println("ReverseArming");
            break;

        case MotorController::State::Reverse:
            Serial.println("Reverse");
            break;
    }
}

// Control Source display
void printControlSource(ControlSource source)
{
    Serial.print("Control source: ");

    switch (source) {
        case ControlSource::None:
            Serial.println("None");
            break;

        case ControlSource::UsbSerial:
            Serial.println("USB Serial");
            break;

        case ControlSource::Bluetooth:
            Serial.println("Bluetooth");
            break;
    }
}

void setup()
{
  // Initialize all objects
  serialInterface.begin();

  if (!bluetoothInterface.begin()){
    Serial.println(
      "Error: Bluetooth failed to initialze."
    );
  }
  else{
    Serial.println(
      "Bluetooth ready: RoadSenseLite"
    );
  }
  steeringController.begin();
  motorController.begin();

  // Make sure they start in neutral position and speed
  steeringController.center();
  motorController.stop();

  // Display the last motor state before starting
  lastMotorState = motorController.getCurrentState();
  printMotorState(lastMotorState);

  Serial.println("RoadSenseLite Control system ready.");
  Serial.println("Enter Commands like S:0.25,T:0.10");
}

void loop()
{
  // Process Communication, interface ownership, and failsafe
  commandManager.update();

  // Run steering and motor control logic
  vehicleController.update();

  // MOTOR STATE DEBUGGING
  // get the current state
  const MotorController::State currentMotorState =
    motorController.getCurrentState();

  // check if it changed and if it did display the change
  if (currentMotorState != lastMotorState) {
      printMotorState(currentMotorState);
      lastMotorState = currentMotorState;
  }

  //CONTROL SOURCE DEBUGGING
  const ControlSource currentControlSource = 
    commandManager.getActiveControlSource();
  
  // Do the same thing with the control source
  if (currentControlSource != lastControlSource) {
    printControlSource(currentControlSource);
    lastControlSource = currentControlSource;
  }

}