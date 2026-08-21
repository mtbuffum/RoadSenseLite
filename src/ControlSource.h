#ifndef CONTROL_SOURCE_H
#define CONTROL_SOURCE_H

#include <Arduino.h>

enum class ControlSource : uint8_t
{
    None,
    UsbSerial,
    Bluetooth
};

#endif