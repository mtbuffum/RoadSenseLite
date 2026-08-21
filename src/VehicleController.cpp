#include "VehicleController.h"

VehicleController::VehicleController(
    ServoController& steeringController,
    MotorController& motorController
)
    : steeringController_(steeringController),
    motorController_(motorController)    
{
}

void VehicleController::update(){
    steeringController_.update();
    motorController_.update();
}

void VehicleController::setCommand(
    float steeringCommand,
    float throttleCommand
)
{
    steeringController_.setSteeringNormalized(
        steeringCommand
    );

    motorController_.setThrottleNormalized(
        throttleCommand
    );
}

void VehicleController::stop()
{
    steeringController_.center();
    motorController_.stop();
}