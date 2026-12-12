#!/usr/bin/env python3
"""Generate resistive-network reference circuits with exact expected voltages.

References come from exact rational nodal analysis (fractions.Fraction):
- ideal solution: rails are ideal sources, ground is exactly 0 V
- parasitic solution: worst-case source model of the engine (IoPin source:
  series resistance <= 1e-7 ohm; Ground output at cero_doub = 1e-9 V)
Tolerance per node = max(1e-9*|V| + 1 pV, 10 * |ideal - parasitic|). The floor is
relative: double-precision LU on these small, well-scaled systems is far below 1e-9
relative, and a fixed 1 uV floor was 1 % of a 0.1 mV node.

KVL holds by construction in nodal analysis (one potential per node). KCL is
checked exactly on the reference, and the script prints the bound on the KCL
residual implied by the tolerance: |sum I| <= tol * sum(G) at each node.

Usage: python3 tests/tools/gen_resistive.py   (writes tests/circuits/...)
"""
from fractions import Fraction as F
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2] / "tests" / "circuits"
RS = F(1, 10**7)      # worst-case rail/ground series resistance (ohm)
VGND = F(1, 10**9)    # Ground pin output voltage (cero_doub)
def tol_floor(v):
    return abs(v) / 10**9 + F(1, 10**12)

def solve(nodes, res, rails, rs, vgnd):
    """Nodal analysis. res: [(n1,n2,R)], node 'rail:V' / 'gnd' are sources."""
    idx = {n: i for i, n in enumerate(nodes)}
    n = len(nodes)
    A = [[F(0)] * n for _ in range(n)]
    b = [F(0)] * n
    def stamp(a, other, g):  # conductance g from node a to fixed potential/other node
        i = idx[a]
        A[i][i] += g
        if other in idx: A[i][idx[other]] -= g
        else: b[i] += g * fixed(other)
    def fixed(t):
        return vgnd if t == "gnd" else rails[t]
    for a, c, r in res:
        # A source terminal gets the source series resistance rs in series with r
        ra = r + (rs if a not in idx else 0) + (rs if c not in idx else 0)
        g = 1 / ra
        if a in idx: stamp(a, c, g)
        if c in idx: stamp(c, a, g)
    for k in range(n):  # Gauss-Jordan, exact
        p = next(i for i in range(k, n) if A[i][k] != 0)
        A[k], A[p], b[k], b[p] = A[p], A[k], b[p], b[k]
        for i in range(n):
            if i != k and A[i][k] != 0:
                f = A[i][k] / A[k][k]
                A[i] = [x - f * y for x, y in zip(A[i], A[k])]
                b[i] -= f * b[k]
    return {nd: b[idx[nd]] / A[idx[nd]][idx[nd]] for nd in nodes}

def kcl_residual(node, v, res, rails):
    tot = F(0)
    for a, c, r in res:
        if node not in (a, c): continue
        other = c if a == node else a
        vo = v[other] if other in v else (F(0) if other == "gnd" else rails[other])
        tot += (vo - v[node]) / r
    return tot

def fmt(x, digits=10):
    return f"{float(x):.{digits}g}"

def build(name, folder, nodes, res, rails, expect_override=None):
    ideal = solve(nodes, res, rails, 0, 0)
    para = solve(nodes, res, rails, RS, VGND)
    for nd in nodes:
        assert kcl_residual(nd, ideal, res, rails) == 0, (name, nd)

    hdr = ('<circuit version="2.1.0-RC1" rev="0" stepSize="1000000" stepsPS="1000000" '
           'NLsteps="100000" reaStep="1000000" animate="0" anicurr="0" ansi="0" '
           'width="3200" height="2400" >\n\n')
    items, conns = [], []
    cid = [0]
    def new(t):
        cid[0] += 1
        return f"{t}-{cid[0]}"
    def item(t, props):
        c = new(t)
        pos = f"{(cid[0] % 10) * 64},{(cid[0] // 10) * 64}"
        p = " ".join(f'{k}="{v}"' for k, v in props.items())
        if t == "Node":
            items.append(f'<item itemtype="Node" CircId="{c}" Pos="{pos}" />\n\n')
        else:
            items.append(f'<item itemtype="{t}" CircId="{c}" mainComp="false" Pos="{pos}" '
                         f'rotation="0" hflip="1" vflip="1" label="{c}" {p} />\n\n')
        return c
    def conn(a, b):
        conns.append(f'<item itemtype="Connector" uid="connector-{len(conns)+1}" '
                     f'startpinid="{a}" endpinid="{b}" pointList="0,0,0,0" />\n\n')

    pins = {nd: [] for nd in nodes}  # circuit node -> component pin ids attached
    for a, c, r in res:
        rid = item("Resistor", {"Resistance": f"{fmt(r)} Ω"})
        for term, pin in ((a, f"{rid}-lPin"), (c, f"{rid}-rPin")):
            if term in pins: pins[term].append(pin)
            elif term == "gnd": conn(pin, item("Ground", {}) + "-Gnd")
            else: conn(pin, item("Rail", {"Voltage": f"{fmt(rails[term])} V"}) + "-outnod")

    report = []
    for nd in nodes:
        dev = abs(para[nd] - ideal[nd])
        tol = max(tol_floor(ideal[nd]), 10 * dev)
        exp = ideal[nd] if not expect_override or nd not in expect_override else expect_override[nd]
        tid = item("AnalogTest", {"TestTime": "1 ms", "Expected": f"{fmt(exp, 12)} V",
                                  "Tolerance": f"{fmt(tol, 3)} V"})
        pins[nd].append(f"{tid}-inpin")
        sumg = sum(1 / r for a, c, r in res if nd in (a, c))
        report.append((nd, ideal[nd], dev, tol, tol * sumg))
        # Chain Node junctions so every pin gets a connection (Node has 3 pins)
        p = pins[nd]
        while len(p) > 2:
            j = item("Node", {})
            conn(p.pop(0), f"{j}-0")
            conn(p.pop(0), f"{j}-1")
            p.insert(0, f"{j}-2")
        conn(p[0], p[1])

    out = ROOT / folder / f"{name}.sim2"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(hdr + "".join(items) + "".join(conns) + "</circuit>\n", encoding="utf-8")
    print(f"{folder}/{name}.sim2")
    for nd, v, dev, tol, kcl in report:
        print(f"  {nd:4} V={fmt(v,12):>14}  parasitic dev={float(dev):.2e}  "
              f"tol={float(tol):.2e} V  KCL residual bound={float(kcl):.2e} A")

R = lambda x: F(x)
rails10 = {"V10": F(10)}

# 1. Unbalanced Wheatstone bridge: 2 meshes coupled through R5
bridge = [("V10", "B", R(1000)), ("V10", "C", R(2000)), ("B", "gnd", R(3000)),
          ("C", "gnd", R(4000)), ("B", "C", R(5000))]
build("bridge_unbalanced", "resistive", ["B", "C"], bridge, rails10)

# 2. 4-bit R-2R ladder DAC, code 1011 -> Vout = 5 * 11/16 = 3.4375 V exactly
r, r2 = R(10000), R(20000)
ladder = [("gnd", "N0", r2),                                   # LSB-end termination
          ("V5", "N0", r2), ("V5", "N1", r2), ("gnd", "N2", r2), ("V5", "N3", r2),  # bits b0..b3
          ("N0", "N1", r), ("N1", "N2", r), ("N2", "N3", r)]
build("r2r_dac_4bit_code1011", "resistive", ["N0", "N1", "N2", "N3"], ladder, {"V5": F(5)})

# 3. Two sources (superposition), mixed E-series values
two = [("V12", "N1", R(1000)), ("N1", "gnd", R(2200)), ("N1", "N2", R(4700)),
       ("V5", "N2", R(3300)), ("N2", "gnd", R(10000))]
build("two_sources", "resistive", ["N1", "N2"], two, {"V12": F(12), "V5": F(5)})

# 4. Wide dynamic range (10 ohm .. 1 Mohm): conditioning of the unpivoted LU
wide = [("V10", "N1", R(10)), ("N1", "gnd", R(1000000)), ("N1", "N2", R(1000000)),
        ("N2", "gnd", R(10)), ("N2", "N3", R(100)), ("N3", "gnd", R(1000000))]
build("wide_range_10R_1M", "resistive", ["N1", "N2", "N3"], wide, rails10)

# Negative control: bridge with node B expected 5 uV off (tolerance is 1 uV)
ideal_b = solve(["B", "C"], bridge, rails10, 0, 0)["B"]
build("bridge_off_by_5uV", "negative", ["B", "C"], bridge, rails10,
      expect_override={"B": ideal_b + F(5, 10**6)})
