from src.device.device import Device, DeviceResponseError
from src import device
import unittest
import numpy as np

def InterfaceListing():
    device = Device()  # connect to and initialize device

    device._flash_firmware("path/to/firmware.bin")  # update device firmware

    device.arming_config.voltage = np.uint16(200)  # configure high voltage generation to 200 volts

    device.arm(5)  # arm device for at most 5 seconds

    device.reset()

def arm_test(dev: Device):
    dev.arming_config.voltage = 150
    dev._write_arming_config()
    dev.arm(1, print_feedback=True)


if __name__ == "__main__":
    dev = Device()
    arm_test(dev)
    raise SystemExit()

