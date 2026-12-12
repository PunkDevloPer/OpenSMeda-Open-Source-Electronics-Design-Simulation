#!/usr/bin/env python3
# Copyright (C) 2026 PunkDevloPer
# License: AGPL-3.0 (see copyright.txt at the repository root)
"""Generate the meter test circuits: python3 -I tests/tools/gen_meters.py

Exact references (fractions) with the engine's source model: Rail and Ground pins
have 1e-7 ohm series resistance, Ground sits at 1e-9 V. Ammeter = 1e-6 ohm,
Voltmeter = 1e7 ohm (high_imp). Tolerance = 1e-9 relative + 1 pV, as in
gen_resistive.py.

Meters compute their reading in the GUI thread (updateStep, every 50 ms) and put it
on their output pin, so the reading is checked at 300 ms.
shortcut: a slow machine could miss the GUI updates; move the reading to the solver if it flakes.
"""
import os
from fractions import Fraction as F

RS, VGND, AMP, VMET = F(1, 10**7), F(1, 10**9), F(1, 10**6), F(10**7)

hdr = ('<circuit version="2.1.0-RC1" rev="0" stepSize="1000000" stepsPS="1000000" '
       'NLsteps="100000" reaStep="1000000" animate="0" anicurr="0" ansi="0" '
       'width="3200" height="2400" >\n\n')
def it(t,c,pos,**p): return f'<item itemtype="{t}" CircId="{c}" mainComp="false" Pos="{pos}" rotation="0" hflip="1" vflip="1" label="{c}" '+' '.join(f'{k}="{v}"' for k,v in p.items())+' />\n\n'
def cn(n,a,b): return f'<item itemtype="Connector" uid="connector-{n}" startpinid="{a}" endpinid="{b}" pointList="0,0,0,0" />\n\n'
def test(v, **extra):
    tol = abs(v)/10**9 + F(1, 10**12)
    return it("AnalogTest","AnalogTest-9","256,0",TestTime="300 ms",Expected=f"{float(v):.12g} V",Tolerance=f"{float(tol):.3g} V",**extra)

def ammeter(path, sign):
    # Rail 10 V -> R1 1 kOhm -> Ammeter -> Ground. sign: +1 lPin toward the rail
    i = (10 - VGND) / (RS + 1000 + AMP + RS)
    a, b = ("lPin","rPin") if sign > 0 else ("rPin","lPin")
    s = (hdr+it("Rail","Rail-1","0,0",Voltage="10 V")+it("Resistor","Resistor-2","64,0",Resistance="1 kΩ")
         +it("Amperimeter","Amperimeter-3","128,0")+it("Ground","Ground-4","128,64")+test(i*sign)
         +cn(1,"Rail-1-outnod","Resistor-2-lPin")+cn(2,"Resistor-2-rPin","Amperimeter-3-"+a)
         +cn(3,"Amperimeter-3-"+b,"Ground-4-Gnd")+cn(4,"Amperimeter-3-outnod","AnalogTest-9-inpin")+'</circuit>\n')
    open(path,'w',encoding='utf-8').write(s)
    return i*sign

def voltmeter(path):
    # Rail 10 V -> R1 1 kOhm -> N1 -> R2 3 kOhm -> Ground; Voltmeter from N1 to its own Ground
    g1, g2, gv = 1/(RS+1000), 1/(3000+RS), 1/(VMET+RS)
    v1 = (10*g1 + VGND*g2 + VGND*gv) / (g1+g2+gv)
    vref = VGND + (v1-VGND)*gv*RS              # Voltmeter rPin node: Ground pin + drop on its 1e-7 ohm
    v = v1 - vref
    s = (hdr+it("Rail","Rail-1","0,0",Voltage="10 V")+it("Resistor","Resistor-2","64,0",Resistance="1 kΩ")
         +it("Resistor","Resistor-3","128,64",Resistance="3 kΩ")+it("Ground","Ground-4","128,128")
         +it("Voltimeter","Voltimeter-5","192,64")+it("Ground","Ground-6","192,128")
         +f'<item itemtype="Node" CircId="Node-7" Pos="128,0" />\n\n'+test(v)
         +cn(1,"Rail-1-outnod","Resistor-2-lPin")+cn(2,"Resistor-2-rPin","Node-7-0")+cn(3,"Node-7-1","Resistor-3-lPin")
         +cn(4,"Node-7-2","Voltimeter-5-lPin")+cn(5,"Resistor-3-rPin","Ground-4-Gnd")+cn(6,"Voltimeter-5-rPin","Ground-6-Gnd")
         +cn(7,"Voltimeter-5-outnod","AnalogTest-9-inpin")+'</circuit>\n')
    open(path,'w',encoding='utf-8').write(s)
    return v

if __name__ == "__main__":
    c = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "circuits", "meters")
    os.makedirs(c, exist_ok=True)
    print("ammeter  +", float(ammeter(f"{c}/ammeter_10V_1k.sim2", 1)))
    print("ammeter  -", float(ammeter(f"{c}/ammeter_10V_1k_reversed.sim2", -1)))
    print("voltmeter ", float(voltmeter(f"{c}/voltmeter_divider_1k_3k.sim2")))
