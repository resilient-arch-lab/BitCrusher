from typing import Any


from sympy import symbols, nsolve, solve, Eq

def LMR33630_component_values(
    design_Vin: float, design_Vout: float, dV_dI_trans: tuple[float, float],
    f_sw: int = 400000, Iout_max: float = 1, K: float = 0.3
) -> tuple[float, float, tuple[float, float], float]:
    """ Calculate component values for LMR33630 buck regulator circuit based
    on the example typical application in the datasheet.

    Args: 
        `design_Vin`: `float`
            Expected input voltage to regulator
        `design_Vout`: `float`
            Desired regulated output voltage
        `dV_dI_trans`: `tuple[float, float]`
            Allowable change in voltage (idx 0) for a given current transient (idx 1)
        `f_sw`: int
            Typical switching frequency of device in Hz (determined by IC submodel)
        `Iout_max`: `float`
            Maximum continuous output current in A (between 0 and 3)
        `K`: `float`
            Peak to peak current ripple through inductor as fraction of Iout_max 
            (should be between 0.2 and 0.4, suggested value is 0.3)

    Returns:
        `Lout`: `float`
            Main inductor value
        `Rfbb`: `float`
            Feedback resistor value (for setting Vout)
        `Cout_range`: `tuple[float, float]`
            Minimum and maximum values of Cout
        `Cout_ESR_max`: `float`
            Maximum output capacitor ESR
    """
    
    Vin, Vout = symbols('Vin Vout')
    Cff, Cout = symbols('Cff Cout')
    Cout_ESR = symbols('Cout_ESR')
    Rfbb = symbols('Rfbt Rfbb')
    Lout = symbols('Lout')

    Vout_trans = dV_dI_trans[0]
    Iout_trans = dV_dI_trans[1]

    # Calculate Rfbb for required Vout
    Rfbt = 100000
    Vref = 1  # ideally
    Rfbb = Rfbt / ((Vout / Vref) - 1)

    # Main inductor value
    lmin = 0.28*(design_Vout/f_sw)
    Lout = ((Vin - Vout)/(f_sw * K * Iout_max)) * (Vout / Vin)
    Lout_real: float = Lout.subs([(Vout, design_Vout), (Vin, design_Vin)]).evalf()

    if Lout_real <= lmin:
        print(f"Induction too low! {Lout.subs([(Vout, design_Vout), (Vin, design_Vin)]).evalf():.2e} <= {lmin:.2e}")
        Lout_real = lmin
    
    # Feedback resistor value
    Rfbb_real: float = Rfbb.subs(Vout, design_Vout).evalf()

    # Find minimum output capacitance and maximum output capacitor ESR
    D = design_Vout / design_Vin

    # Accepted change in voltage (Vout_trans) for the given change in current (Iout_trans)
    Cout_constraints = []
    ESR_constraints = []

    Cout_min = (Iout_trans / (f_sw * Vout_trans * K)) * ((1-D)*(1+K) + ((K**2)/12) * (2-D))
    Cout_max = 1000e-6
    Cout_constraints.append(Cout >= Cout_min)
    Cout_constraints.append(Cout <= Cout_max)

    Cout_ESR_max = ((2+K) * Vout_trans) / (2*Iout_trans*(1 + K + ((K**2)/12) * (1 + 1/(1-D))))
    ESR_constraints.append(Cout_ESR <= Cout_ESR_max)

    Cout_tmp = Cout_min  # higher C_out reduces voltage ripple
    ESR_tmp = Cout_ESR_max  # lower Cout_ESR reduces voltage ripple

    Vr = Iout_trans * ((ESR_tmp**2) + (1/((8*f_sw*Cout_tmp)**2)))**(0.5)

    return Lout_real, Rfbb_real, (Cout_min, Cout_max), Cout_ESR_max

def LMR33630_estimate_ripple_voltage(
    Iout: float, Cout: float, Cout_ESR: float, 
    f_sw: int = 400000
) -> float:
    Vr: float = Iout * ((Cout_ESR**2) + (1/((8*f_sw*Cout)**2)))**(0.5)
    return Vr