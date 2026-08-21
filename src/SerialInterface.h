#ifndef SERIAL_INTERFACE_H
#define SERIAL_INTERFACE_H

#include <Arduino.h>
#include "VehicleCommand.h"
/* The serial class does not directly control the motor or steering. Its only responsibility is:
Receive text --> parse the command --> Store steering and throttle values -->
tell main.cpp that a new command is ready */

class SerialInterface
{
public:
  // Constructor
  SerialInterface(
    /* This is a reference because we are using an existing serial port we do not
    want to make a copy because it would not be linked to my computers serial port
    The object type is directly from Arduino.h */
    HardwareSerial& serialPort,
    uint32_t baudRate=115200
  );

  // Starts the Serial port with baudrate and prepares interface for commands
  void begin();

  /* Checks for incoming characters, builds them into a complete line and process
  the line when the newline character arrives */
  void update();

  /* Checkcs if a new command has been received and is ready to use */
  bool hasNewCommand() const;

  VehicleCommand getCommand() const;

  /* Returns the most recently received normalized steering value */
  float getSteeringCommand() const;

  /*Returns the most recently received normalized throttle value*/
  float getThrottleCommand() const;

  /*Marks the current command as handled so main.cpp does not repeadetly
  proccess the same command everytime*/
  void clearNewCommandFlag();

private:
  // Parses a complete line and extracts values
  void processLine(const String& line);

  // Once again for safety we restrict values to be (-1) to 1
  float clampNormalized(float value) const;

  HardwareSerial& serialPort_;
  uint32_t baudRate_;

  // This is because Serial data arrives one char at a time so this var updates and appends the serial data
  String receiveBuffer_;

  // The main variables
  float steeringCommand_;
  float throttleCommand_;

  bool newCommandAvailable_;
};
#endif