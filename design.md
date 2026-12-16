# Ongoing Design and Evaluation Work

## Electronic Design
### Pulse Feedback
Currently, the two pulse feedback lines (`PulseCS` and `PulseVS`) are implemented as naive attenuator circuits for connection to a $1\text{M}\Omega$ oscilloscope input. `PulseVS` functions as a 20:1 attenuator between the `Probe+` and `GNDHV` nets. `PulseCS` functions as a 10:1 attenuator between the `Probe-` and `GNDHV` nets, with a $20\text{m}\Omega$ current sense resistor also separating the nets. The `PulseCS` attenuator signal is proportional to the current through the current sense resistor, and can also be used in conjunction with the `PulseVS` attenuator to determine the voltage drop over `Probe+` to `Probe-` (rather than just `Probe+` to `GNDHV`).

![pulse measurement schematic graphic](assets/pulse-meas.png)

#### Open problems with this design:
- The CL05C100JB5NNNC capacitors selected for the attenuator circuits are only rated for 50V, but the voltage drop over the `PulseVS` attenuator is expected to be much greater
- Component selection should be optimized to minimize the impact of temperature variation and high voltage loading on measured signal. In practice
- For high precision measurements, very low tolerance component selection is necessary, increasing cost
- These measurement ports must be connected to an oscilloscope using a lossy / resistive coaxial cable, which are not commercially available (unless sold as a complete passive oscilloscope probe) and must be custom made.

It might make more sense to place a dedicated resistive divider network in front of the attenuator in order to reduce the required voltage rating of the capacitors. The attenuation factor could then be reduced, perhaps even to 1:1 having it just serve as an oscilloscope probe connection point.

#### Next Steps / Progress
- [x] Create simulation environment of `PulseCS` and `PulseVS` attenuators with ideal components.
- [x] Design and simulate actively buffered measurement ports with ideal components. 
- [ ] Passive component selection for measurement ports.
- [ ] Create similar simulation considering non-ideal properties of components (e.g. TCR and VCR of resistors, bias / loading, etc.).
- [?] If necessary, optimize PCB layout to minimize temperature gradients and parasitic effects.
- [ ] Determine some kind of calibration procedure compensate for component variations on real device.

**(11-09-26)** A simulation of both measurement ports was implemented in QSPICE using ideal components. QSPICE was selected after experiencing many convergence issues attempting to simulate the same circuit in ngspice. A transient simulation of a 500V pulse with 5ns rise / fall time and 30ns pulse width was performed, and the results showed acceptable response observed at the oscilloscope inputs.

However, these ports require connection to the oscilloscope inputs using a specialized lossy coax cable, which is only found in passive oscilloscope probes. This cable (to my knowledge) cannot be purchased outright. This means that custom cables need to be fabricated using passive probes, SMA connectors, and crimping tools, to effectively use these measurement ports. While the fabrication process for these cables is not complex, it would likely be more cost and time effective to buffer these ports to enable the use of standard $50\Omega$ SMA to BNC cables. 

For example, the [TI BUF602](https://www.ti.com/lit/ds/symlink/buf602.pdf?ts=1793563315318&ref_url=https%253A%252F%252Fwww.ti.com%252Fproduct%252FBUF602) could be added at the output of the attenuator circuit for each port. This could drive a $50\Omega$ line without adding more than a few components per port to the BOM.

**(12-07-26)** A buffered pulse measurement design using the [TI LMH6559](https://www.ti.com/lit/ds/symlink/lmh6559.pdf?ts=1796632311404) closed loop buffer is now being designed. This component is convenient for the design due to its high bandwidth, low supporting component requirements, lack of bipolar power supply requirement, and relatively low cost. The QSpice simulation environment for this design can be found in `design-resources/pulse-measurement/active-sim-LMH6559`. This simulation currently uses ideal components, excluding the coupling capacitors and the LMH6559 itself.

The most significant practical limitation of this design is the requirement of a relatively low (no more than $50\text{k}\Omega$ source impedance) for the LMH6559. This requirement forces the voltage divider on the `Probe+` line to burn a peak of $5\text{W}$ during the on period of switching at maximum voltage ($500\text{V}$). To avoid using an expensive, exotic resistor for this voltage divider, the decision was made to use 5x $1\text{W}$ $10\text{k}\Omega$ 2512 SMD resistors in series. The layout of this may lead to some inductance, which I have modeled in the simulation as a $50\text{nH}$ series inductance of the $50\text{k}\Omega$ resistor (where $50\text{nH}$ is a slightly educated worst case guess of the stray inductance).

A preliminary layout of the design is in the PCB design now.

The remaining steps for this design include selecting reasonably well characterized filter components for the design, adding those to the simulation, and figuring out how to correctly compensate for component variation in the physical prototype. Perhaps the inputs to the buffers can be connected to their respective sources over a solder-jumper, and a calibration signal could be injected directly to the buffer inputs to create a compensation profile before eventually closing the jumpers.

### High Voltage Control Feedback
The `HVVS+` line measures the voltage across the capacitor bank, and is sampled by one of the MCU's integrated ADCs for control system feedback. In revision 0.2, the design used a 1000:1 resistor divider network followed by a 45MHz RC low pass filter, which then fed the MCU's ADC. 

The main issue with the design as of revision 0.2 is that the resistor divider network had an impedance far too high for the ADC's sample and hold capacitor to charge correctly. When the ADC was sampling while no voltage was present on the capacitor bank, it would actually charge the `HVVS+` line by several hundred mV. These issues led to significant voltage ripple by the high voltage generator. Another less (but still) significant issue is that the `HVVS+` line is referenced to `GND`, not the negative side of the high voltage capacitor bank. 

Conveniently, the obvious solution to both of these issues is to buffer the feedback signal with an opamp. This would allow a differential measurement of the divided capacitor bank voltage to be shifted to a `GND` referenced signal, and allow the ADC to sample the signal at whatever rate and sample hold time is optimal for the control design.

**Next Steps**
- [x] Basic design of the buffering circuit with ideal components
- [x] Opamp component selection (using STM32 internal opamp)
- [x] Layout

**(12-16-26)**
The circuit changes, including the new high voltage feedback divider circuit and the opamp buffer, were implemented by modifying a rev-0.2 prototype. Additionally, significant (but very simple) changes were made to the control firmware. The new control design is a simple on-off system with some additional logic to protect against primary side over-current during start up.

The modified prototype has been tested between and produces stable output (within a couple volts) from $150\text{V}-350\text{V}$ (our scope only goes up to $400\text{V}$, so I can't test much higher). The image below shows the voltage over the capacitor bank with the device configured to generate $350\text{V}$ for 2 seconds.

![new control system stability (configured for 350V output for 2 seconds)](assets/new-control-sys-stability.jpg)

One issue that has been observed is that if the handshake timer expires when the control system is in an on state (charging), it will continue to charge regardless of the voltage until the handshake messages have been exchanged. This has led to occasional spikes between $10\text{V}-20\text{V}$ depending on the configured resting voltage. This issue could be addressed in a number of ways, but the most obvious method would be forcing the control system into an off state during the handshake process. What would be really cool would be designing the control system to function completely asynchronously using only hardware peripherals, but this may not be possible. 


### High Voltage Switching
The diode `D6` between the bootstrap capacitors and the `+6V` line was selected poorly in revision 0.2.

**Next Steps**
- [x] Select appropriate diode for `D6` (SMC ES1M: 75ns 1000V rectifier diode, 1.7Vf @ 1A)
- [x] Change buck converter design so that the voltage at the bootstrap capacitors is 6V with low current through `D6` (check Vf vs. If in ES1K datasheet).
- [x] Recalculate gate driver adjustable UVLO resistors

**(12-16-26)**
The power stage has been redesigned so that the second buck converter generates $7.7\text{V}$, so that the secondary side of the gate driver gets $6\text{V}$. This also required changing the $5\text{V}$ LDO to a component supporting the higher input voltage. Finally, the UVLO resistor divider network was recalculated for a minimum voltage of $5.5\text{V}$.  

## Firmware
### Voltage Generation Control System
After the [High Voltage Control Feedback](#high-voltage-control-feedback) design changes have been made, the precision and stability of the voltage generation control system can be re-assessed. 

## Host Interface
There have been several instances of the device spontaneously disconnecting from the host, but the root cause has not yet been diagnosed.