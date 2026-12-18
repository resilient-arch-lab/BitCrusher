from src.device.device import Device, DeviceResponseError
import chipwhisperer as cw
import numpy as np

def InterfaceListing():
    device = Device()  # connect to and initialize device

    device._flash_firmware("path/to/firmware.bin")  # update device firmware

    device.arming_config.voltage = np.uint16(200)  # configure high voltage generation to 200 volts

    device.arm(5)  # arm device for at most 5 seconds

    device.reset()

def arm_test():
    dev = Device()
    dev.arming_config.voltage = 150
    dev._write_arming_config()
    dev.arm(1, print_feedback=True)

def setup_husky():
    scope = cw.scope(name="Husky")

    # enable glitching
    scope.clock.clkgen_src = 'system'
    scope.clock.clkgen_freq = 10e6
    scope.glitch.enabled = True
    scope.glitch.clk_src = 'pll'
    scope.clock.fpga_vco_freq = 1e9  # 1GHz
    scope.glitch.trigger_src = 'manual'  # call `manual_trigger()` to trigger
    scope.glitch.repeat = 1

    # Set trigger/glitch out pin on husky to the glitch signal
    scope.glitch.output = "glitch_only"
    scope.io.glitch_lp = True
    scope.io.glitch_trig_mcx = "glitch"

    scope.glitch.offset = 0
    scope.glitch.width = 2000

    return scope

def cw_husky_test():
    dev = Device()
    scope = setup_husky()

    dev.arming_config.voltage = 150
    dev._write_arming_config()



if __name__ == "__main__":
    raise SystemExit()

