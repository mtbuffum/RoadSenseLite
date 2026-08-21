// /*NOTE That VS has no ESP32 compatible interface so will have to run endpoint in 
// Auto_RC.ino in the Arduino IDE for now but eventually can build cmake*/

// #include <Arduino.h>

// #include "ServoController.h"
// #include "MotorController.h"
// #include "SerialInterface.h"

// // Set Hardware and PWM variables
// constexpr uint8_t STEERING_PIN = 18;
// constexpr uint8_t THROTTLE_PIN = 19;

// constexpr uint32_t PWM_FREQUENCY_HZ = 50;
// constexpr uint8_t PWM_RESOLUTION_BITS = 16;

// // Create all objects
// ServoController steeringController(
//   STEERING_PIN,
//   PWM_FREQUENCY_HZ,
//   PWM_RESOLUTION_BITS
// );

// MotorController motorController(
//   THROTTLE_PIN,
//   PWM_FREQUENCY_HZ,
//   PWM_RESOLUTION_BITS
// );

// SerialInterface serialInterface(
//   Serial,
//   115200
// );

// void setup()
// {
//   // Initialize all objects
//   serialInterface.begin();

//   steeringController.begin();
//   motorController.begin();

//   // Make sure they start in neutral position and speed
//   steeringController.center();
//   motorController.stop();

//   Serial.println("RoadSenseLite Control system ready.");
//   Serial.println("Enter Commands like S:0.25,T:0.10");
// }

// void loop()
// {
//   // Update the interface
//   serialInterface.update();

//   // if there is a new command start process
//   if (serialInterface.hasNewCommand()) {
//     // extract steering command
//     const float steeringCommand =
//       serialInterface.getSteeringCommand();

//     //extract motor command
//     const float throttleCommand = serialInterface.getThrottleCommand();

//     // set steering to command
//     steeringController.setSteeringNormalized(
//       steeringCommand
//     );

//     // set speed to command
//     motorController.setThrottleNormalized(
//       throttleCommand
//     );

//     // Essentially tell the system the operation has been completed and wait till new command is available
//     serialInterface.clearNewCommandFlag();
//   }
// }