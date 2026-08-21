#ifndef VEHICLE_CONTROLLER_H
#define VEHICLE_CONTROLLER_H

#include "ServoController.h"
#include "MotorController.h"

class VehicleController
{
public:
    VehicleController(
        ServoController& steeringController,
        MotorController& MotorController
    );

    void update();

    void setCommand(
        float steeringCommand,
        float throttleCommand
    );

    void stop();

private:
    ServoController& steeringController_;
    MotorController& motorController_;
};

#endif