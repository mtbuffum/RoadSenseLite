import time
import serial
from pynput import keyboard


PORT = "COM4"
BAUD_RATE = 115200

STEERING_AMOUNT = 1
THROTTLE_AMOUNT = 1

SEND_INTERVAL_SECONDS = 0.05


pressed_keys = set()


def calculate_command():
    steering = 0.0
    throttle = 0.0

    if "w" in pressed_keys:
        throttle += THROTTLE_AMOUNT

    if "s" in pressed_keys:
        throttle -= THROTTLE_AMOUNT

    if "a" in pressed_keys:
        steering -= STEERING_AMOUNT

    if "d" in pressed_keys:
        steering += STEERING_AMOUNT

    return steering, throttle


def on_press(key):
    try:
        pressed_keys.add(key.char.lower())
    except AttributeError:
        if key == keyboard.Key.space:
            pressed_keys.clear()


def on_release(key):
    try:
        pressed_keys.discard(key.char.lower())
    except AttributeError:
        pass

    if key == keyboard.Key.esc:
        return False


serial_port = serial.Serial(
    PORT,
    BAUD_RATE,
    timeout=0
)

print("RoadSenseLite keyboard controller")
print("W/S = throttle")
print("A/D = steering")
print("Space = stop")
print("ESC = quit")

listener = keyboard.Listener(
    on_press=on_press,
    on_release=on_release
)

listener.start()

try:
    while listener.is_alive():

        steering, throttle = calculate_command()

        command = (
            f"S:{steering:.2f},"
            f"T:{throttle:.2f}\n"
        )
        print(command.strip())

        serial_port.write(
            command.encode("utf-8")
        )

        time.sleep(
            SEND_INTERVAL_SECONDS
        )

finally:
    serial_port.write(
        b"S:0.00,T:0.00\n"
    )

    serial_port.close()

    print("Controller stopped.")