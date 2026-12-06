import schemdraw
import schemdraw.elements as elm
schemdraw.use('matplotlib')

FS = 10
SP = 0.9   # pin pitch


def ic(d, at, label, ref, left=(), right=(), w=3.6, n=None, anchor='center'):
    """left/right: lists of (name, anchorname[, row]) given TOP to BOTTOM.
    row = 1 is top row. Pins of every IC with the same n share the same rows."""
    n = n or max(len(left), len(right), 1)
    pins = []
    for side, lst in (('left', left), ('right', right)):
        for i, p in enumerate(lst):
            name, an = p[0], p[1]
            row = p[2] if len(p) > 2 else i + 1
            pins.append(elm.IcPin(name=name, side=side, anchorname=an, slot='%d/%d' % (n - row + 1, n)))
    e = (elm.Ic(pins=pins, size=(w, n * SP), leadlen=0.7, plblsize=10)
         .theta(0).at(at).anchor(anchor)
         .label(label, loc='center', fontsize=10.5).label(ref, loc='top', fontsize=11))
    d += e
    return e


def _stub(d, pt, side, ln):
    l = elm.Line().at(pt)
    l = l.left(ln) if side == 'left' else l.right(ln)
    d += l
    return l.end


def tag(d, pt, name, side, ln=0.6):
    p = _stub(d, pt, side, ln) if ln else pt
    t = elm.Tag(width=0.16 * len(name) + 0.5, height=0.55).at(p)
    t = t.left() if side == 'left' else t.right()
    d += t.label(name, loc='center', fontsize=8.5)


def vcc(d, pt, name, side=None, ln=0.7):
    p = _stub(d, pt, side, ln) if side else pt
    d += elm.Vdd().at(p).theta(0).label(name, fontsize=9.5)


def gnd(d, pt, side=None, ln=0.7):
    p = _stub(d, pt, side, ln) if side else pt
    d += elm.Ground().at(p).theta(0)


def nc(d, pt, side):
    p = _stub(d, pt, side, 0.35)
    d += elm.Label().at(p).label('NC', fontsize=8, halign='right' if side == 'left' else 'left')


def note(d, at, text, halign='left', fs=9):
    d += elm.Label().at(at).label(text, fontsize=fs, halign=halign)


# ============================================================ SHEET 1  power + charging
def sheet1(fn):
    with schemdraw.Drawing(file=fn, show=False, dpi=200) as d:
        d.config(fontsize=FS, unit=2.5)
        bms = ic(d, (2.5, 0), 'BMS\nA0703\n3S 10 A', 'U10',
                 left=[('B+', 'bp'), ('B−', 'bn', 3)], right=[('P+', 'pp'), ('P−', 'pn', 3)], n=3, w=3.0, anchor='bp')
        d += elm.Battery().at((0, bms.bn[1])).to((0, 0)).label('BT1\n3S1P 11.1 V\n3× INR18650A28', loc='bottom', ofst=0.25)
        d += elm.Line().at((0, 0)).to(bms.bp)
        d += elm.Line().at((0, bms.bn[1])).to(bms.bn)
        note(d, (3.5, bms.bn[1] - 1.0), 'B1, B2 denge uçları hücre aralarına', 'center', 8)
        j1 = ic(d, (bms.pp[0] + 1.6, 0), 'XT30', 'J1',
                left=[('1', 'p'), ('2', 'n', 3)], right=[('+', 'po'), ('−', 'no', 3)], n=3, w=1.6, anchor='p')
        d += elm.Line().at(bms.pp).to(j1.p)
        d += elm.Line().at(bms.pn).to(j1.n)
        gnd(d, j1.no, 'right', 0.8)
        l = elm.Line().at(j1.po).right(1.6); d += l
        nb = l.end
        d += elm.Dot().at(nb)
        note(d, (nb[0] - 0.15, nb[1] - 0.45), '+BATT', 'right', 8.5)
        d += elm.Fuse().at(nb).right().length(2.6).label('F1\n7.5 A', loc='top')
        d += elm.Switch().right().length(2.6).label('SW1\nAnahtar', loc='top')
        l2 = elm.Line().right(1.2); d += l2
        n12 = l2.end
        d += elm.Dot().at(n12)
        vcc(d, n12, '+12V')
        d += elm.Line().at(n12).right(18.0)
        # --- branch: LM2596
        x0 = n12[0] + 2.0
        d += elm.Dot().at((x0, 0))
        f2 = elm.Fuse().at((x0, 0)).down().length(2.4).label('F2\n2 A', loc='bottom'); d += f2
        lm = ic(d, (x0 + 1.6, -3.6), 'LM2596\n12 V → 5.0 V', 'U2',
                left=[('IN+', 'ip'), ('IN−', 'in_', 3)], right=[('OUT+', 'op'), ('OUT−', 'on', 3)], n=3, w=3.4, anchor='ip')
        d += elm.Wire('|-').at(f2.end).to(lm.ip)
        gnd(d, lm.in_, 'left', 0.5)
        vcc(d, lm.op, '+5V', 'right', 1.0)
        gnd(d, lm.on, 'right', 1.0)
        # --- branch: voltmeter
        x1 = x0 + 8.5
        d += elm.Dot().at((x1, 0))
        gg = ic(d, (x1 + 1.6, -2.6), 'A0926\nvoltmetre', 'U9',
                left=[('V+', 'vp'), ('GND', 'g', 3)], n=3, w=3.0, anchor='vp')
        d += elm.Wire('|-').at((x1, 0)).to(gg.vp)
        gnd(d, gg.g, 'left', 0.5)
        # --- branch: battery divider
        x2 = n12[0] + 18.0
        r1 = elm.Resistor().at((x2, 0)).down().length(2.6).label('R1\n100 kΩ', loc='bottom'); d += r1
        d += elm.Dot().at(r1.end)
        r2 = elm.Resistor().at(r1.end).down().length(2.6).label('R2\n27 kΩ', loc='bottom'); d += r2
        gnd(d, r2.end)
        tag(d, r1.end, 'BAT_SENSE', 'right', 0.9)
        note(d, (x2 + 0.4, r1.end[1] - 1.1), '12.6 V → 2.68 V', 'left', 8.5)
        # --- charger (above)
        f3 = elm.Fuse().at(nb).up().length(2.6).label('F3\n5 A', loc='bottom'); d += f3
        a8 = ic(d, (nb[0] - 1.4, f3.end[1] + 4.2), 'A0831\nşarj modülü\n5 V → 12.6 V', 'U8',
                left=[('IN−', 'in_'), ('IN+', 'ip', 3)], right=[('OUT−', 'on'), ('OUT+', 'op', 3)], n=3, w=3.6, anchor='op')
        d += elm.Wire('|-').at(f3.end).to(a8.op)
        gnd(d, a8.on, 'right', 0.6)
        j2 = ic(d, (a8.ip[0] - 4.6, a8.ip[1]), 'Pogo pin\nmanyetik', 'J2',
                right=[('2 −', 'n'), ('1 +', 'p', 3)], n=3, w=2.6, anchor='p')
        d += elm.Line().at(j2.p).to(a8.ip)
        d += elm.Line().at(j2.n).to(a8.in_)
        gm = (j2.n[0] + 1.0, j2.n[1])
        d += elm.Dot().at(gm); gnd(d, gm)
        nd = (j2.p[0] + 2.6, j2.p[1])
        d += elm.Dot().at(nd)
        note(d, (nd[0] + 0.2, nd[1] + 0.4), 'VDOCK', 'left', 8.5)
        r3 = elm.Resistor().at(nd).down().length(2.2).label('R3\n10 kΩ', loc='bottom'); d += r3
        d += elm.Dot().at(r3.end)
        r4 = elm.Resistor().at(r3.end).down().length(2.2).label('R4\n18 kΩ', loc='bottom'); d += r4
        gnd(d, r4.end)
        tag(d, r3.end, 'DOCK_SENSE', 'left', 0.9)
        note(d, (nd[0] - 0.3, r3.end[1] - 1.1), '5 V → 3.2 V', 'right', 8.5)


# ============================================================ SHEET 2  drivers + motors + e-stop
def driver(d, y, side, sig_r, sig_l):
    ref_u, ref_m, enc = ('U3', 'M1', 'ENC_SOL') if side == 'SOL' else ('U4', 'M2', 'ENC_SAG')
    u = ic(d, (6, y), 'BTS7960\nmotor sürücü', ref_u,
           left=[('VCC', 'vc'), ('RPWM', 'rp'), ('LPWM', 'lp'), ('R_EN', 're'), ('L_EN', 'le'), ('R_IS', 'ri'), ('L_IS', 'li'), ('GND', 'g')],
           right=[('B+', 'bp', 1), ('M+', 'mp', 3), ('M−', 'mn', 4), ('B−', 'bn', 8)], n=8, w=4.4)
    vcc(d, u.vc, '+3V3', 'left', 1.2)
    tag(d, u.rp, sig_r, 'left'); tag(d, u.lp, sig_l, 'left')
    tag(d, u.re, 'EN', 'left'); tag(d, u.le, 'EN', 'left')
    nc(d, u.ri, 'left'); nc(d, u.li, 'left')
    gnd(d, u.g, 'left', 1.0)
    vcc(d, u.bp, '+12V', 'right', 1.0)
    gnd(d, u.bn, 'right', 1.0)
    m = ic(d, (6 + 4.4 / 2 + 2 * 0.7 + 4.0 + 6.4 / 2, y), 'JGB37-520\nmotor + enkoder\n(6 telli kablo)', ref_m,
           left=[('M1 kırmızı', 'm1', 3), ('M2 beyaz', 'm2', 4)],
           right=[('VCC mavi', 'v', 2), ('C1 sarı', 'a', 4), ('C2 yeşil', 'b', 5), ('GND siyah', 'g', 7)], n=8, w=6.4)
    d += elm.Line().at(u.mp).to(m.m1).label('20 AWG', loc='top', fontsize=8)
    d += elm.Line().at(u.mn).to(m.m2)
    vcc(d, m.v, '+3V3', 'right', 1.0)
    tag(d, m.a, enc + '_A', 'right'); tag(d, m.b, enc + '_B', 'right')
    gnd(d, m.g, 'right', 1.0)
    note(d, (m.m1[0] + 3.9, y - 8 * SP / 2 - 0.9), ('Sol' if side == 'SOL' else 'Sağ') + ' motor', 'center', 10.5)


def sheet2(fn):
    with schemdraw.Drawing(file=fn, show=False, dpi=200) as d:
        d.config(fontsize=FS, unit=2.5)
        driver(d, 0, 'SOL', 'PWM_SOL_R', 'PWM_SOL_L')
        driver(d, -10.5, 'SAG', 'PWM_SAG_R', 'PWM_SAG_L')
        x, y = 31.5, -1.0
        tag(d, (x, y), 'EN_CTRL', 'left', 0)
        d += elm.Line().at((x, y)).right(0.8)
        d += elm.Button(nc=True).right().length(2.8).label('SW2\nAcil stop (NC)', loc='top')
        l2 = elm.Line().right(1.4); d += l2
        n = l2.end
        d += elm.Dot().at(n)
        r = elm.Resistor().at(n).down().length(2.6).label('R5\n10 kΩ', loc='bottom'); d += r
        gnd(d, r.end)
        tag(d, n, 'EN', 'right', 1.0)
        note(d, (x - 1.5, y - 5.0), 'Normalde GPIO4 → NC kontak → dört EN pini.\nButona basılınca NC açılır,\nR5 EN hattını 0 yapar ve iki sürücü durur.', 'left', 9)


# ============================================================ SHEET 3  controller + sensors
def sheet3(fn):
    with schemdraw.Drawing(file=fn, show=False, dpi=200) as d:
        d.config(fontsize=FS, unit=2.5)
        u = ic(d, (0, 0), 'ESP32-WROOM-32\nDevKit 30 pin\n+ shield', 'U1',
               left=[('3V3', 'v3'), ('GPIO21', 'sda', 3), ('GPIO22', 'scl', 4), ('GPIO23', 'int', 5),
                     ('GPIO34', 'irl', 6), ('GPIO35', 'irr', 7), ('GPIO36 (VP)', 'dock', 8), ('GPIO39 (VN)', 'bat', 9), ('GND', 'g1', 11)],
               right=[('5V / VIN', 'v5'), ('GPIO25', 'p25', 2), ('GPIO26', 'p26', 3), ('GPIO27', 'p27', 4), ('GPIO14', 'p14', 5),
                      ('GPIO4', 'p4', 6), ('GPIO32', 'p32', 7), ('GPIO33', 'p33', 8), ('GPIO18', 'p18', 9), ('GPIO19', 'p19', 10), ('GND', 'g2', 11)],
               n=11, w=6.2)
        vcc(d, u.v3, '+3V3', 'left', 1.2)
        gnd(d, u.g1, 'left', 1.0)
        for an, nm in (('sda', 'SDA'), ('scl', 'SCL'), ('int', 'IMU_INT'), ('irl', 'IR_L'), ('irr', 'IR_R'),
                       ('dock', 'DOCK_SENSE'), ('bat', 'BAT_SENSE')):
            tag(d, getattr(u, an), nm, 'left')
        vcc(d, u.v5, '+5V', 'right', 1.2)
        for an, nm in (('p25', 'PWM_SOL_R'), ('p26', 'PWM_SOL_L'), ('p27', 'PWM_SAG_R'), ('p14', 'PWM_SAG_L'), ('p4', 'EN_CTRL'),
                       ('p32', 'ENC_SOL_A'), ('p33', 'ENC_SOL_B'), ('p18', 'ENC_SAG_A'), ('p19', 'ENC_SAG_B')):
            tag(d, getattr(u, an), nm, 'right')
        gnd(d, u.g2, 'right', 1.0)
        note(d, (0, -11 * SP / 2 - 1.2), '+3V3 ESP32 kartının kendi 3.3 V regülatöründen gelir.\nKullanılmayacak pinler: 6–11 (flash), 0, 2, 5, 12, 15.', 'center', 8.5)
        # MPU6050
        m = ic(d, (-17.0, 3.0), 'MPU6050\nGY-521', 'U5',
               left=[('VCC', 'v'), ('XDA', 'xda', 3), ('XCL', 'xcl', 4), ('GND', 'g', 5)],
               right=[('SDA', 'sda', 2), ('SCL', 'scl', 3), ('INT', 'int', 4), ('AD0', 'ad0', 5)], n=5, w=4.6)
        vcc(d, m.v, '+3V3', 'left', 1.0)
        nc(d, m.xda, 'left'); nc(d, m.xcl, 'left')
        gnd(d, m.g, 'left', 1.0)
        tag(d, m.sda, 'SDA', 'right'); tag(d, m.scl, 'SCL', 'right'); tag(d, m.int, 'IMU_INT', 'right')
        nc(d, m.ad0, 'right')
        note(d, (-17.0, 3.0 - 5 * SP / 2 - 0.8), 'I²C adresi 0x68 · INT isteğe bağlı', 'center', 8.5)
        # TSOPs
        for i, (ref, rr, cc, net, ttl) in enumerate((('U6', 'R6', 'C1', 'IR_L', 'sol, +25°'), ('U7', 'R7', 'C2', 'IR_R', 'sağ, −25°'))):
            yy = -3.8 - i * 5.4
            t = ic(d, (-15.0, yy), 'TSOP38238\n' + ttl, ref,
                   left=[('VS', 'vs'), ('GND', 'g', 3)], right=[('OUT', 'o', 2)], n=3, w=4.6)
            tag(d, t.o, net, 'right')
            l = elm.Line().at(t.vs).left(1.0); d += l
            nd = l.end; d += elm.Dot().at(nd)
            r = elm.Resistor().at(nd).left().length(2.4).label(rr + '\n100 Ω', loc='top'); d += r
            vcc(d, r.end, '+3V3')
            c = elm.Capacitor(polar=True).at(nd).down().length(2.2).label(cc + '\n4.7 µF', loc='bottom'); d += c
            gnd(d, c.end)
            gnd(d, t.g, 'left', 0.5)


if __name__ == '__main__':
    sheet1('s1.png'); sheet2('s2.png'); sheet3('s3.png')
    sheet1('s1.svg'); sheet2('s2.svg'); sheet3('s3.svg')
