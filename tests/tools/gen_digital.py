#!/usr/bin/env python3
# Copyright (C) 2026 PunkDevloPer
# License: AGPL-3.0 (see copyright.txt at the repository root)
"""Generate sequential digital test circuits: python3 -I tests/tools/gen_digital.py

All circuits are driven by a 10 kHz Clock (period 100 us). The Clock is low during
the first half period, so rising edges are at 50 us + k*100 us. Signals are sampled
1 us before and after edges near 10 ms: an error of 1 us over ~200 edges (1e-4) in
frequency, duty cycle or counting would be caught. Logic levels are 0 V / 5 V,
unloaded, checked to 1 uV.
"""
import os

hdr = ('<circuit version="2.1.0-RC1" rev="0" stepSize="1000000" stepsPS="1000000" '
       'NLsteps="100000" reaStep="1000000" animate="0" anicurr="0" ansi="0" '
       'width="3200" height="2400" >\n\n')

class Circ:
    def __init__(s): s.items, s.conns, s.n = [], [], 0
    def item(s, t, **p):
        s.n += 1; c = f"{t}-{s.n}"
        s.items.append(f'<item itemtype="{t}" CircId="{c}" mainComp="false" Pos="{s.n*32},0" rotation="0" hflip="1" vflip="1" label="{c}" '
                       + ' '.join(f'{k}="{v}"' for k, v in p.items()) + ' />\n\n')
        return c
    def conn(s, a, b):
        s.conns.append(f'<item itemtype="Connector" uid="connector-{len(s.conns)+1}" startpinid="{a}" endpinid="{b}" pointList="0,0,0,0" />\n\n')
    def net(s, pins):  # Join pins, chaining Node junctions (a Node has 3 pins)
        p = list(pins)
        while len(p) > 2:
            j = s.item("Node"); s.conn(p.pop(0), f"{j}-0"); s.conn(p.pop(0), f"{j}-1"); p.insert(0, f"{j}-2")
        s.conn(p[0], p[1])
    def probe(s, t_us, volts):
        return s.item("AnalogTest", TestTime=f"{t_us} µs", Expected=f"{volts} V", Tolerance="1 µV") + "-inpin"
    def write(s, path):
        open(path, "w", encoding="utf-8").write(hdr + "".join(s.items) + "".join(s.conns) + "</circuit>\n")

def level(b): return 5 if b else 0
def clk_high(t_us): return int(t_us // 50) % 2 == 1        # Low during the first half period
def rising_edges(t_us): return 0 if t_us < 50 else int((t_us - 50) // 100) + 1

TIMES = [10049, 10051, 10099, 10101, 10149, 10151]

def clock(path):
    c = Circ(); clk = c.item("Clock", Voltage="5 V", Freq="10 kHz", Always_On="true", Running="true") + "-outnod"
    c.net([clk] + [c.probe(t, level(clk_high(t))) for t in TIMES]); c.write(path)

def wavegen_duty25(path):  # Square 10 kHz, duty 25 %: high during the last 25 us of each period
    c = Circ()
    w = c.item("WaveGen", Wave_Type="Square", Freq="10 kHz", Duty="25", Semi_Ampli="2.5 V", Mid_Volt="2.5 V",
               Always_On="true", Running="true") + "-outnod"
    c.net([w] + [c.probe(t, level(t % 100 >= 75)) for t in (10074, 10076, 10099, 10101)]); c.write(path)

def dff_divider(path):  # D <- !Q: Q toggles on every rising clock edge
    # The flip-flop starts in a random state (FlipFlopBase::stamp uses std::rand), so a
    # power-on reset clears it: 10 kOhm / 1 nF holds the active-low Reset below 2.5 V for
    # ~7 us, well before the first rising edge at 50 us.
    c = Circ(); clk = c.item("Clock", Voltage="5 V", Freq="10 kHz", Always_On="true", Running="true") + "-outnod"
    ff = c.item("FlipFlopD"); vcc = c.item("Rail", Voltage="5 V") + "-outnod"
    r = c.item("Resistor", Resistance="10 kΩ"); cap = c.item("Capacitor", Capacitance="1 nF")
    gnd = c.item("Ground") + "-Gnd"
    c.conn(clk, ff + "-in3"); c.conn(ff + "-out1", ff + "-in0")
    c.net([vcc, ff + "-in1", r + "-lPin"])                  # Set is active low: inactive
    c.net([r + "-rPin", cap + "-lPin", ff + "-in2"]); c.conn(cap + "-rPin", gnd)
    c.net([ff + "-out0"] + [c.probe(t, level(rising_edges(t) % 2)) for t in TIMES]); c.write(path)

def counter(path):  # 4-bit binary counter: value = rising edges mod 16
    c = Circ(); clk = c.item("Clock", Voltage="5 V", Freq="10 kHz", Always_On="true", Running="true") + "-outnod"
    cnt = c.item("BinCounter"); vcc = c.item("Rail", Voltage="5 V") + "-outnod"
    c.conn(clk, cnt + "-Pin_clk"); c.conn(vcc, cnt + "-Pin_rst")  # Reset is active low: inactive
    for bit in range(4):
        c.net([f"{cnt}-out{bit}"] + [c.probe(t, level((rising_edges(t) % 16) >> bit & 1)) for t in (10049, 10051)])
    c.write(path)

if __name__ == "__main__":
    d = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "circuits", "digital")
    clock(f"{d}/clock_10kHz.sim2")
    wavegen_duty25(f"{d}/wavegen_square_10kHz_duty25.sim2")
    dff_divider(f"{d}/dff_divider_10kHz.sim2")
    counter(f"{d}/bincounter_4bit_10kHz.sim2")
