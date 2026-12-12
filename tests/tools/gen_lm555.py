#!/usr/bin/env python3
# Copyright (C) 2026 PunkDevloPer
# License: AGPL-3.0 (see copyright.txt at the repository root)
"""Generate the LM555 test circuits: python3 -I tests/tools/gen_lm555.py

Monostable (analog/): R1 = 10 kOhm, C1 = 100 nF, power-on trigger from a 10 kOhm
pull-up and a 1 nF capacitor on Trigger. The model leaves 10 MOhm on Discharge when
off, so C1 charges from 0 V towards 5*1e7/(1e7+1e4) V through 1e4||1e7 Ohm and
crosses Threshold (2/3 Vcc, internal 5k/10k divider) at
    t = 9.99e-4 * ln(4.995/(4.995-10/3)) = 1.0995 ms   (1.1*R*C = 1.1 ms ideal).
The engine updates the capacitor every 1 us (reaStep), so the edge is checked with
a window of 1.0995 ms +- 3.5 us. Output high = Vcc - 1.3 V = 3.7 V, unloaded.

Reset (events/): Trigger tied to Gnd, so Out follows Reset after the fixed 10 ns
propagation delay. At 100 MHz (5 ns half periods) the pulses are shorter than the
delay and are rejected (inertial delay): Out stays high and events are dropped.
"""
import os

hdr='<circuit version="2.1.0-RC1" rev="0" stepSize="1000000" stepsPS="1000000" NLsteps="100000" reaStep="1000000" animate="0" anicurr="0" ansi="0" width="3200" height="2400" >\n\n'
def it(t,c,pos,**p): return f'<item itemtype="{t}" CircId="{c}" mainComp="false" Pos="{pos}" rotation="0" hflip="1" vflip="1" label="{c}" '+' '.join(f'{k}="{v}"' for k,v in p.items())+' />\n\n'
def nd(c,pos): return f'<item itemtype="Node" CircId="{c}" Pos="{pos}" />\n\n'
cnt=[0]
def cn(a,b):
    cnt[0]+=1; return f'<item itemtype="Connector" uid="connector-{cnt[0]}" startpinid="{a}" endpinid="{b}" pointList="0,0,0,0" />\n\n'
# Monostable 555: R1 10k / C1 100nF timing; power-on trigger from R2 10k pull-up + C2 1nF to Gnd
def mono(path, probe, t, expected, tol, **extra):
    cnt[0]=0
    s=hdr+it("Rail","Rail-1","0,0",Voltage="5 V")+it("Ground","Ground-2","0,320")+it("Lm555","Lm555-3","160,160")
    s+=it("Resistor","Resistor-4","256,64",Resistance="10 kΩ")+it("Resistor","Resistor-5","96,64",Resistance="10 kΩ")
    s+=it("Capacitor","Capacitor-6","256,256",Capacitance="100 nF")+it("Capacitor","Capacitor-7","96,256",Capacitance="1 nF")
    for p in range(8): s+=nd(f"Node-1{p}",f"{32*p},32")
    A,B,C,D,E,F,G,H=[f"Node-1{p}" for p in range(8)]
    s+=it("AnalogTest","AnalogTest-30","400,160",TestTime=t,Expected=expected,Tolerance=tol,**extra)
    s+=cn("Rail-1-outnod",A+"-0")+cn(A+"-1","Lm555-3-ePin7")+cn(A+"-2",B+"-0")
    s+=cn(B+"-1","Lm555-3-ePin3")+cn(B+"-2",C+"-0")+cn(C+"-1","Resistor-4-lPin")+cn(C+"-2","Resistor-5-lPin")
    s+=cn("Resistor-4-rPin",D+"-0")+cn(D+"-1","Lm555-3-ePin5")+cn(D+"-2",E+"-0")+cn(E+"-1","Lm555-3-ePin6")+cn(E+"-2","Capacitor-6-lPin")
    s+=cn("Resistor-5-rPin",F+"-0")+cn(F+"-1","Lm555-3-ePin1")+cn(F+"-2","Capacitor-7-lPin")
    s+=cn("Lm555-3-ePin0",G+"-0")+cn(G+"-1","Capacitor-6-rPin")+cn(G+"-2",H+"-0")+cn(H+"-1","Capacitor-7-rPin")+cn(H+"-2","Ground-2-Gnd")
    s+=cn(probe,"AnalogTest-30-inpin")+'</circuit>\n'
    open(path,'w',encoding='utf-8').write(s)

def rst(path, freq, t, expected, **extra):
    cnt[0]=0
    s=(hdr+it("Rail","Rail-1","0,0",Voltage="5 V")+it("Ground","Ground-2","0,128")+it("Lm555","Lm555-3","128,64")
       +it("Clock","Clock-4","0,64",Voltage="5 V",Freq=freq,Always_On="true",Running="true")+nd("Node-5","64,128")
       +it("AnalogTest","AnalogTest-6","256,64",TestTime=t,Expected=expected,Tolerance="1 µV",**extra)
       +cn("Rail-1-outnod","Lm555-3-ePin7")+cn("Ground-2-Gnd","Node-5-0")+cn("Node-5-1","Lm555-3-ePin0")
       +cn("Node-5-2","Lm555-3-ePin1")+cn("Clock-4-outnod","Lm555-3-ePin3")+cn("Lm555-3-ePin2","AnalogTest-6-inpin")+'</circuit>\n')
    open(path,'w',encoding='utf-8').write(s)

if __name__ == "__main__":
    c = os.path.join( os.path.dirname( os.path.abspath(__file__) ), "..", "circuits" )
    out = "Lm555-3-ePin2"
    mono(f"{c}/analog/lm555_monostable_high_1096us.sim2", out, "1096 µs", "3.7 V", "1 µV")
    mono(f"{c}/analog/lm555_monostable_low_1103us.sim2",  out, "1103 µs", "0 V",   "1 µV")
    # 1 MHz clock is low from 1000 us: Out must still be high 8 ns later and low 12 ns later
    rst(f"{c}/events/lm555_reset_1MHz_before_delay.sim2", "1 MHz", "1000.008 µs", "3.7 V")
    rst(f"{c}/events/lm555_reset_1MHz_after_delay.sim2",  "1 MHz", "1000.012 µs", "0 V")
    rst(f"{c}/events/lm555_reset_100MHz_rejected.sim2", "100 MHz", "1000.7 µs", "3.7 V", ExpectDropped="true")
