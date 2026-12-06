import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, Circle
W, H = 16.54, 11.69

C = dict(V12='#c62828', GND='#222222', V33='#7b3fc4', V5='#e07b00', PWM='#1f5fbf', ENC='#178a3a',
         I2C='#00838f', IR='#8d5524', EN='#c2185b', SEN='#607d8b', NC='#9e9e9e', MOT='#d84315')
FN = 6.4

import re as _re
_SUB = [
 (r'\bX1\.(\d)', r'1. Wago \1. delik'), (r'\bX2\.(\d)', r'2. Wago \1. delik'),
 (r'\bX3\.(\d)', r'3. Wago \1. delik'), (r'\bX4\.(\d)', r'4. Wago \1. delik'),
 (r'^X1$', '1.\nWago\n12V'), (r'^X2$', '2.\nWago\nGND'), (r'^X3$', '3.\nWago\n3.3V'), (r'^X4$', '4.\nWago\nGND'),
 (r'\bU1\b', 'ESP32'), (r'\bU2\b', 'Regülatör'), (r'\bU3\b', 'Sol sürücü'), (r'\bU4\b', 'Sağ sürücü'),
 (r'\bU5\b', 'IMU'), (r'\bU6\b', 'Sol IR alıcı'), (r'\bU7\b', 'Sağ IR alıcı'), (r'\bU8\b', 'Şarj modülü'),
 (r'\bU9\b', 'Voltmetre'), (r'\bM1\b', 'Sol motor'), (r'\bM2\b', 'Sağ motor'), (r'^BT1$', 'Pil'),
 (r'\bSW1\b', 'Anahtar'), (r'\bSW2\b', 'Acil stop'), (r'\bJ2\b', 'Şarj'),
 (r'R3/R4 orta \(DOCK\)', 'şarj algılama dirençleri'), (r'R1/R2 orta \(BAT\)', 'pil ölçüm dirençleri'),
 (r'^R3 10k$', '10k'), (r'^R4 18k$', '18k'), (r'R5 10k', '10k direnç'), (r'^R5$', '10k direnç'),
 (r'^R1$', '100k direnç'), (r'^R2$', '27k direnç'), (r'R3/R4: Şarj modülü IN vidalarına', 'Dirençler şarj modülünün IN vidalarına'),
 (r'^F1\n', 'Sigorta\n'), (r'^F3 5 A$', 'Sigorta 5 A'), (r'F2 → ', 'Sigorta → '), (r'F2 2 A sigorta', '2 A sigorta'),
 (r'1\. Wago 4\. delik ile Regülatör IN\+ arasında', '1. Wago 4. delik ile Regülatör IN+ arası'),
 (r'EN eki', 'EN birleşimi'), (r'DOCK → ESP32 VP', 'Şarj algılama → ESP32 VP'),
 (r'^NC$', 'boş'), (r'^A$', 'Lehim'), (r'XT30 −', 'Pil −'), (r'\(EN_CTRL\)', ''), (r'\(ops\.\)', '(isteğe bağlı)'),
 (r'^3\. uç: 10k direnç$', '3. uç: 10k direnç'),
]
def _plain(t):
    if not isinstance(t, str): return t
    for a, b in _SUB: t = _re.sub(a, b, t, flags=_re.M)
    return t


def box(ax, x0, y0, x1, y1, title, ref, fc='#f5f6f7', tfs=7.6, ty=None):
    ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fc=fc, ec='#333', lw=1.0, zorder=2))
    ax.text((x0 + x1) / 2, ty if ty else (y0 + y1) / 2, title, fontsize=tfs, ha='center', va='center', zorder=3)
    ax.text(x0, y1 + 0.05, ref, fontsize=8, weight='bold', ha='left', va='bottom', zorder=3)


def ln(ax, pts, c, lw=1.3, z=1):
    xs, ys = zip(*pts)
    ax.plot(xs, ys, c=c, lw=lw, solid_capstyle='round', zorder=z)


def dot(ax, p, c='k'):
    ax.add_patch(Circle(p, 0.045, fc=c, ec=c, zorder=5))


def vpin(ax, x, y, name, up=True, tag=None, c='#333', stub=0.22, fs=FN, tfs=FN):
    """pin on top (up=True) or bottom edge; name written inside the box, tag rotated outside"""
    s = 1 if up else -1
    ax.plot([x, x], [y, y + s * stub], c=c, lw=1.2, zorder=3)
    ax.text(x, y - s * 0.05, name, rotation=90, fontsize=fs, ha='center', va='top' if up else 'bottom', zorder=3)
    if tag:
        ax.text(x, y + s * (stub + 0.04), tag, rotation=90, fontsize=tfs, ha='center', va='bottom' if up else 'top',
                color=c, weight='bold', zorder=3)
    return (x, y + s * stub)


def hpin(ax, x, y, name, right=True, tag=None, c='#333', stub=0.22, fs=FN):
    s = 1 if right else -1
    ax.plot([x, x + s * stub], [y, y], c=c, lw=1.2, zorder=3)
    ax.text(x - s * 0.05, y, name, fontsize=fs, ha='right' if right else 'left', va='center', zorder=3)
    if tag:
        ax.text(x + s * (stub + 0.05), y, tag, fontsize=FN, ha='left' if right else 'right', va='center', color=c,
                weight='bold', zorder=3)
    return (x + s * stub, y)


def resistor_v(ax, x, y0, y1, c, lab=None, side='right'):
    m = (y0 + y1) / 2; h = 0.32
    ln(ax, [(x, y0), (x, m - h / 2)], c); ln(ax, [(x, m + h / 2), (x, y1)], c)
    zz = [(x, m - h / 2)]
    for i in range(6):
        zz.append((x + (0.06 if i % 2 == 0 else -0.06), m - h / 2 + (i + 0.5) * h / 6))
    zz.append((x, m + h / 2))
    ln(ax, zz, '#333', 1.0, 4)
    if lab:
        ax.text(x + (0.1 if side == 'right' else -0.1), m, lab, fontsize=FN, ha='left' if side == 'right' else 'right', va='center')


def resistor_h(ax, x0, x1, y, c, lab=None):
    m = (x0 + x1) / 2; w = 0.26
    ln(ax, [(x0, y), (m - w / 2, y)], c); ln(ax, [(m + w / 2, y), (x1, y)], c)
    zz = [(m - w / 2, y)]
    for i in range(6):
        zz.append((m - w / 2 + (i + 0.5) * w / 6, y + (0.05 if i % 2 == 0 else -0.05)))
    zz.append((m + w / 2, y))
    ln(ax, zz, '#333', 1.0, 4)
    if lab:
        ax.text(m, y - 0.1, lab, fontsize=5.8, ha='center', va='top')


def fuse_v(ax, x, y0, y1, c, lab):
    m = (y0 + y1) / 2
    ln(ax, [(x, y0), (x, y1)], c)
    ax.add_patch(Rectangle((x - 0.07, m - 0.2), 0.14, 0.4, fc='white', ec='#333', lw=1.0, zorder=4))
    ax.text(x + 0.13, m, lab, fontsize=FN, va='center')


def fuse_h(ax, x0, x1, y, c, lab):
    m = (x0 + x1) / 2
    ln(ax, [(x0, y), (x1, y)], c)
    ax.add_patch(Rectangle((m - 0.2, y - 0.07), 0.4, 0.14, fc='white', ec='#333', lw=1.0, zorder=4))
    ax.text(m, y + 0.12, lab, fontsize=FN, ha='center', va='bottom')


def switch_v(ax, x, y0, y1, c, lab):
    ln(ax, [(x, y0), (x, y0 + 0.2)], c); ln(ax, [(x, y1 - 0.2), (x, y1)], c)
    dot(ax, (x, y0 + 0.2), '#333'); dot(ax, (x, y1 - 0.2), '#333')
    ln(ax, [(x, y0 + 0.2), (x + 0.22, y1 - 0.28)], '#333', 1.2, 4)
    ax.text(x + 0.3, (y0 + y1) / 2, lab, fontsize=FN, va='center')


# ---------------------------------------------------------------- Wago
HP = 0.3  # hole pitch


def wago(ax, x0, y, ref, net, col, holes):
    """holes: list of 5 dicts {up:[(text,color)], dn:[(text,color)]} . Returns hole x list"""
    w = HP * 5 + 0.1
    ax.add_patch(FancyBboxPatch((x0, y - 0.17), w, 0.34, boxstyle='round,pad=0.01,rounding_size=0.05',
                                fc='#fff7d6', ec=col, lw=1.8, zorder=3))
    ax.text(x0 - 0.06, y, ref, fontsize=7.5, weight='bold', ha='right', va='center', color=col)
    xs = []
    for i, h in enumerate(holes):
        x = x0 + 0.2 + i * HP
        xs.append(x)
        ax.add_patch(Circle((x, y), 0.07, fc='white', ec='#555', lw=0.8, zorder=4))
        ax.text(x, y, str(i + 1), fontsize=5, ha='center', va='center', zorder=5)
        for key, s in (('up', 1), ('dn', -1)):
            ends = h.get(key, [])
            if not ends:
                continue
            n = len(ends)
            y0 = y + s * 0.17
            for k, (t, cc) in enumerate(ends):
                dx = (k - (n - 1) / 2) * 0.07
                ax.plot([x + dx * 0.3, x + dx], [y0, y0 + s * 0.2], c=cc, lw=1.3, zorder=3)
            txt = ' + '.join(t for t, _ in ends if t)
            ax.text(x, y0 + s * 0.24, txt, rotation=90, fontsize=FN, ha='center', va='bottom' if s > 0 else 'top',
                    color=ends[0][1], weight='bold', zorder=3)
            if n > 1:
                ax.text(x + 0.11, y0 + s * 0.1, '%d uç' % n, fontsize=4.6, color='#555', ha='left', va='center')
    return xs


def make(ax):
    _t = ax.text
    ax.text = lambda x, y, t, *a, **k: _t(x, y, _plain(t), *a, **k)
    ax.text(0.8, H - 0.95, '1. Toplu bağlantı şeması (Wago klemensli, 3 kat)', fontsize=15, weight='bold', va='center')
    ax.text(0.8, H - 1.2, 'Nasıl okunur: her pinin ucundaki yazı, o pine takılan kablonun ÖBÜR UCUNUN nereye gittiğini söyler. '
            '"3. Wago 2. delik" = soldan 3. Wago\'nun soldan 2. deliği. "2 uç" = o deliğe iki kablo birlikte girer. ↓ alt kata, ↑ üst kata gider.',
            fontsize=8, color='#444', va='center')
    # floor bands
    bands = [('ÜST KAT', 9.05, 10.4, '#eef4fb'), ('ORTA KAT', 4.95, 8.98, '#f4f9ef'), ('ALT KAT', 2.2, 4.88, '#fbf1ec')]
    for name, y0, y1, fc in bands:
        ax.add_patch(Rectangle((0.7, y0), W - 1.4, y1 - y0, fc=fc, ec='#bbb', lw=0.6, zorder=0))
        ax.text(W - 0.76, y0 + 0.06, name, fontsize=8, weight='bold', color='#555', va='bottom', ha='right', zorder=1)

    # =========================================================== ALT KAT
    yb0, yb1 = 2.45, 3.55
    # battery
    box(ax, 0.85, yb0, 2.15, yb1, 'Pil + BMS\n(XT30 fişi)', '', tfs=6.8)
    vpin(ax, 1.15, yb1, '+', c=C['V12'])
    vpin(ax, 1.85, yb1, '−', tag='X2.1', c=C['GND'])
    ln(ax, [(1.15, yb1 + 0.22), (1.15, 5.35)], C['V12'], 1.8)
    ax.text(1.2, 4.2, 'pil +\n(kalın)', fontsize=5.8, color=C['V12'])

    def driver(x0, ref, side, d_r, d_l, bp, bn):
        x1 = x0 + 2.55
        box(ax, x0, yb0, x1, yb1, side + ' sürücü\n(BTS7960)', '', ty=yb0 + 0.3)
        names = ['B+', 'B−', 'RPWM', 'LPWM', 'R_EN', 'L_EN', 'R_IS', 'L_IS', 'VCC', 'GND']
        tags = [(bp, C['V12']), (bn, C['GND']), (d_r, C['PWM']), (d_l, C['PWM']), ('EN eki', C['EN']), ('EN eki', C['EN']),
                ('NC', C['NC']), ('NC', C['NC']), ('X3.2', C['V33']), ('X4.2', C['GND'])]
        for i, (n, (t, c)) in enumerate(zip(names, tags)):
            vpin(ax, x0 + 0.15 + i * 0.25, yb1, n, tag=t, c=c)
        return x0, x1

    def motor(x0, ref, side, a, b):
        x1 = x0 + 1.15
        box(ax, x0, yb0, x1, yb1, side + ' motor\n(JGB37-520)', '', ty=yb0 + 0.3)
        for i, (n, t, c) in enumerate((('mavi', 'X3.3', C['V33']), ('siyah', 'X4.3', C['GND']),
                                       ('sarı', a, C['ENC']), ('yeşil', b, C['ENC']))):
            vpin(ax, x0 + 0.2 + i * 0.25, yb1, n, tag=t, c=c)
        return x0, x1

    m1 = motor(2.35, 'M1', 'Sol', 'U1 D32', 'U1 D33')
    u3 = driver(3.85, 'U3', 'Sol', 'U1 D25', 'U1 D26', 'X1.2', 'X2.2')
    # motor wires M1 -> U3
    for yy, n, c in ((3.15, 'M+', C['V12']), (2.85, 'M−', C['GND'])):
        ln(ax, [(m1[1], yy), (u3[0], yy)], C['MOT'], 1.6)
        ax.text(u3[0] + 0.05, yy, n, fontsize=FN, va='center', zorder=3)
    ax.text(m1[1] + 0.02, 3.22, 'kırmızı', fontsize=5, va='bottom', color=C['MOT'])
    ax.text(m1[1] + 0.02, 2.78, 'beyaz', fontsize=5, va='top', color=C['MOT'])
    # IMU
    ix0 = 6.7
    box(ax, ix0, yb0, ix0 + 1.45, yb1, 'IMU\n(MPU6050)', '', ty=yb0 + 0.3)
    for i, (n, t, c) in enumerate((('VCC', 'X3.4', C['V33']), ('GND', 'X4.4', C['GND']), ('SCL', 'U1 D22', C['I2C']),
                                   ('SDA', 'U1 D21', C['I2C']), ('XDA', 'NC', C['NC']), ('XCL', 'NC', C['NC']),
                                   ('AD0', 'NC', C['NC']), ('INT', 'U1 D23', C['I2C']))):
        vpin(ax, ix0 + 0.15 + i * 0.165, yb1, n, tag=t, c=c, fs=5.6)
    u4 = driver(8.4, 'U4', 'Sağ', 'U1 D27', 'U1 D14', 'X1.3', 'X2.3')
    m2 = motor(11.3, 'M2', 'Sağ', 'U1 D18', 'U1 D19')
    for yy, n in ((3.15, 'M+'), (2.85, 'M−')):
        ln(ax, [(u4[1], yy), (m2[0], yy)], C['MOT'], 1.6)
        ax.text(u4[1] - 0.05, yy, n, fontsize=FN, va='center', ha='right', zorder=3)
    ax.text(m2[0] - 0.02, 3.22, 'kırmızı', fontsize=5, va='bottom', ha='right', color=C['MOT'])
    ax.text(m2[0] - 0.02, 2.78, 'beyaz', fontsize=5, va='top', ha='right', color=C['MOT'])
    ax.text(12.75, 4.65, 'Alt kattan orta kata çıkan kablolar:\n'
            '• iki sürücüden B+ ve B− (kalın kablo)\n• her sürücüden 6 jumper\n  (RPWM, LPWM, R_EN, L_EN, VCC, GND)\n'
            '• IMU\'dan 5 jumper (VCC, GND, SCL, SDA, INT)\n• her motorun enkoderinden 4 tel\n  (mavi, siyah, sarı, yeşil)\n'
            '• pilin + ve − kablosu (kalın)\n\nMotorun kırmızı ve beyaz teli alt katta\nkalır, sürücünün M+ / M− vidasına girer.',
            fontsize=6.3, va='top', color='#333')

    # =========================================================== ORTA KAT
    # power chain
    xa, ya = 1.15, 5.35
    dot(ax, (xa, ya), C['V12'])
    ax.text(xa - 0.08, ya - 0.02, 'A', fontsize=8, weight='bold', ha='right', va='top')
    fuse_v(ax, xa, ya, 6.3, C['V12'], 'F1\n7.5 A')
    switch_v(ax, xa, 6.3, 7.2, C['V12'], 'SW1\nanahtar')
    ln(ax, [(xa, 7.2), (xa, 7.45)], C['V12'])
    ax.text(xa, 7.5, '12V → 1. Wago 1. delik', rotation=90, fontsize=FN, color=C['V12'], weight='bold', ha='center', va='bottom')
    # charger
    ux0, ux1, uy0, uy1 = 2.0, 3.35, 5.2, 5.95
    box(ax, ux0, uy0, ux1, uy1, 'Şarj modülü\n5 V → 12.6 V', '', tfs=6.4, ty=5.6)
    fuse_h(ax, xa, ux0, ya, C['V12'], 'F3 5 A')
    ax.text(ux0 + 0.05, ya, 'OUT+', fontsize=5.6, va='center', zorder=3)
    hpin(ax, ux1, 5.45, 'OUT−', right=True, tag='X2.1', c=C['GND'], stub=0.12, fs=5.4)
    p1 = vpin(ax, 2.3, uy1, 'IN+', c=C['V5'], fs=5.6)
    p2 = vpin(ax, 3.05, uy1, 'IN−', c=C['GND'], fs=5.6)
    # pogo
    box(ax, 2.0, 7.75, 3.35, 8.25, 'Şarj pogo pini\n(gövde arkası)', '', tfs=6.0)
    ln(ax, [p1, (2.3, 7.75)], C['V5']); ln(ax, [p2, (3.05, 7.75)], C['GND'])
    ax.text(2.22, 7.65, '+', fontsize=7, ha='right', va='top'); ax.text(3.13, 7.65, '−', fontsize=7, va='top')
    dot(ax, (2.3, 6.9)); dot(ax, (3.05, 6.9))
    resistor_h(ax, 2.3, 2.675, 6.9, C['SEN'], 'R3 10k')
    resistor_h(ax, 2.675, 3.05, 6.9, C['SEN'], 'R4 18k')
    dot(ax, (2.675, 6.9))
    ln(ax, [(2.675, 6.9), (2.675, 7.15)], C['SEN'])
    ax.text(2.675, 7.2, 'DOCK → U1 VP', fontsize=5.6, ha='center', va='bottom', color=C['SEN'], weight='bold')
    ax.text(2.0, 6.55, 'R3/R4: U8 IN vidalarına', fontsize=5.2, color='#555')

    # Wagos
    yw = 6.35
    WX = [3.95, 5.95, 7.95, 9.95]
    R, K, P = C['V12'], C['GND'], C['V33']
    x1h = wago(ax, WX[0], yw, 'X1', '+12V', R, [
        {'up': [('SW1 çıkışı', R)]},
        {'dn': [('U3 B+', R)]},
        {'dn': [('U4 B+', R)]},
        {'up': [('2A sigorta → Regülatör IN+', R)]},
        {'up': [('Voltmetre V+ ↑', R), ('100k direnç', R)]}])
    x2h = wago(ax, WX[1], yw, 'X2', 'GND güç', K, [
        {'up': [('U8 OUT−', K)], 'dn': [('XT30 −', K)]},
        {'dn': [('U3 B−', K)]},
        {'dn': [('U4 B−', K)]},
        {'up': [('U2 IN−', K)]},
        {'up': [('Voltmetre GND ↑', K), ('27k direnç', K)]}])
    x3h = wago(ax, WX[2], yw, 'X3', '+3V3', P, [
        {'up': [('U1 3V3', P)]},
        {'dn': [('Sol+Sağ sürücü VCC', P), ('', P)]},
        {'dn': [('Sol+Sağ motor mavi', P), ('', P)]},
        {'dn': [('U5 VCC', P)]},
        {'up': [('Sol+Sağ IR alıcı VS ↑', P), ('', P)]}])
    x4h = wago(ax, WX[3], yw, 'X4', 'GND sinyal', K, [
        {'up': [('U1 GND', K)]},
        {'dn': [('Sol+Sağ sürücü GND', K), ('', K)]},
        {'dn': [('Sol+Sağ motor siyah', K), ('', K)]},
        {'dn': [('U5 GND', K)]},
        {'up': [('Sol+Sağ IR alıcı GND ↑', K), ('', K)]}])

    # LM2596 above X1/X2
    lx0, lx1, ly0, ly1 = x1h[3] - 0.25, x2h[3] + 0.6, 8.3, 8.85
    box(ax, lx0, ly0, lx1, ly1, 'Regülatör (LM2596)  12 V → 5 V', '', tfs=6.6, ty=8.68)
    vpin(ax, x1h[3], ly0, 'IN+', up=False, c=R, stub=0.12, fs=5.4)
    vpin(ax, x2h[3], ly0, 'IN−', up=False, c=K, stub=0.12, fs=5.4)
    hpin(ax, lx1, 8.7, 'OUT+', tag='U1 VIN', c=C['V5'], stub=0.18, fs=5.4)
    hpin(ax, lx1, 8.47, 'OUT−', tag='U1 GND (VIN yanı)', c=K, stub=0.18, fs=5.4)

    # EN splice + R5
    xe, ye = x4h[1], 8.35
    resistor_v(ax, xe, yw + 0.4 + 0.75, ye, C['EN'], 'R5 10k', 'left')
    ln(ax, [(xe, yw + 0.17), (xe, yw + 0.4 + 0.75)], K)
    ax.text(xe + 0.08, yw + 0.3, '3. uç: 10k direnç', fontsize=4.6, color='#555', va='center')
    dot(ax, (xe, ye), C['EN'])
    ln(ax, [(xe, ye), (xe, 9.25)], C['EN'], 1.5)
    ax.text(xe - 0.1, ye + 0.32, 'EN birleşimi ← 4 kablo:\nSol sürücü R_EN ve L_EN,\nSağ sürücü R_EN ve L_EN', fontsize=5.6, va='center', ha='right',
            color=C['EN'], weight='bold')

    # ESP32
    ex0, ex1 = 13.0, 14.0
    pt = 8.62
    box(ax, ex0, 5.3, ex1, 8.82, 'ESP32\n\n(USB\nucu\naşağıda)', '', tfs=6.4)
    left = [('EN', None, None), ('VP', 'R3/R4 orta (DOCK)', C['SEN']), ('VN', 'R1/R2 orta (BAT)', C['SEN']),
            ('D34', 'U6 OUT ↑', C['IR']), ('D35', 'U7 OUT ↑', C['IR']), ('D32', 'M1 sarı ↓', C['ENC']),
            ('D33', 'M1 yeşil ↓', C['ENC']), ('D25', 'U3 RPWM ↓', C['PWM']), ('D26', 'U3 LPWM ↓', C['PWM']),
            ('D27', 'U4 RPWM ↓', C['PWM']), ('D14', 'U4 LPWM ↓', C['PWM']), ('D12', None, None), ('D13', None, None),
            ('GND', 'U2 OUT−', K), ('VIN', 'U2 OUT+ (5 V)', C['V5'])]
    right = [('D23', 'U5 INT ↓ (ops.)', C['I2C']), ('D22', 'U5 SCL ↓', C['I2C']), ('TX0', None, None), ('RX0', None, None),
             ('D21', 'U5 SDA ↓', C['I2C']), ('D19', 'M2 yeşil ↓', C['ENC']), ('D18', 'M2 sarı ↓', C['ENC']),
             ('D5', None, None), ('TX2', None, None), ('RX2', None, None), ('D4', 'SW2 C ↑ (EN_CTRL)', C['EN']),
             ('D2', None, None), ('D15', None, None), ('GND', 'X4.1', K), ('3V3', 'X3.1', P)]
    for i, ((ln_, tl, cl), (rn, tr, cr)) in enumerate(zip(left, right)):
        y = pt - i * 0.225
        hpin(ax, ex0, y, ln_, right=False, tag=tl, c=cl or C['NC'], stub=0.2 if tl else 0.1, fs=5.6)
        hpin(ax, ex1, y, rn, right=True, tag=tr, c=cr or C['NC'], stub=0.2 if tr else 0.1, fs=5.6)
    # flip name alignment: names inside box
    ax.text((ex0 + ex1) / 2, 5.2, 'Pin sırası DevKit\'in kendi yazısına göredir; shield\'de aynı isimli pine tak.',
            fontsize=5.2, ha='center', va='top', color='#555')

    # =========================================================== ÜST KAT
    yt0, yt1 = 9.25, 9.85
    # voltmeter
    box(ax, 2.9, yt0, 4.2, yt1, 'Voltmetre', '', tfs=6.4)
    vpin(ax, 3.2, yt0, 'V+', up=False, tag='X1.5', c=R, stub=0.12, fs=5.4)
    vpin(ax, 3.9, yt0, 'GND', up=False, tag='X2.5', c=K, stub=0.12, fs=5.4)
    # TSOPs
    for x0, out, side in ((7.15, 'U1 D34', 'Sol'), (8.75, 'U1 D35', 'Sağ')):
        box(ax, x0, 9.55, x0 + 1.25, 10.2, side + ' IR alıcı (TSOP)\nVS\'ye 100 Ω seri,\n4.7 µF VS–GND arası', '', tfs=5.3, ty=9.95)
        vpin(ax, x0 + 0.2, 9.55, 'VS', up=False, tag='X3.5', c=P, stub=0.1, fs=5.0, tfs=5.4)
        vpin(ax, x0 + 0.62, 9.55, 'OUT', up=False, tag=out, c=C['IR'], stub=0.1, fs=5.0, tfs=5.4)
        vpin(ax, x0 + 1.05, 9.55, 'GND', up=False, tag='X4.5', c=K, stub=0.1, fs=5.0, tfs=5.4)
    # e-stop
    sx = xe
    ax.add_patch(Rectangle((sx - 0.15, 9.25), 1.25, 0.75, fc='#fff0f0', ec='#333', lw=1.0, zorder=2))
    
    ax.text(sx + 0.47, 9.85, 'Acil stop (NC)', fontsize=6, ha='center', va='center')
    ln(ax, [(sx, 9.25), (sx, 9.45)], C['EN'])
    ln(ax, [(sx + 0.8, 9.45), (sx + 0.8, 9.25)], C['EN'])
    dot(ax, (sx, 9.45), '#333'); dot(ax, (sx + 0.8, 9.45), '#333')
    ln(ax, [(sx - 0.02, 9.52), (sx + 0.82, 9.52)], '#333', 1.4, 4)
    ln(ax, [(sx + 0.4, 9.52), (sx + 0.4, 9.7)], '#333', 1.0, 4)
    ax.text(sx + 0.05, 9.3, 'NC', fontsize=5.2, va='center'); ax.text(sx + 0.75, 9.3, 'C', fontsize=5.2, va='center', ha='right')
    ln(ax, [(sx + 0.8, 9.25), (sx + 0.8, 9.1), (sx + 1.25, 9.1)], C['EN'])
    ax.text(sx + 1.3, 9.1, 'U1 D4', fontsize=FN, color=C['EN'], weight='bold', va='center')

    # legend
    lx, ly = 11.9, 10.25
    ax.text(lx, ly, 'Renkler', fontsize=7.5, weight='bold', va='center')
    items = [('12 V', C['V12']), ('GND (eksi)', C['GND']), ('3.3 V', C['V33']), ('5 V / şarj', C['V5']), ('Motor hız', C['PWM']),
             ('Enkoder', C['ENC']), ('IMU veri', C['I2C']), ('IR alıcı', C['IR']), ('Acil stop / EN', C['EN']), ('Ölçüm', C['SEN']),
             ('Motor teli', C['MOT']), ('Boş pin', C['NC'])]
    for i, (t, c) in enumerate(items):
        xx = lx + (i % 4) * 0.95; yy = ly - 0.25 - (i // 4) * 0.22
        ax.plot([xx, xx + 0.25], [yy, yy], c=c, lw=2.4)
        ax.text(xx + 0.3, yy, t, fontsize=5.8, va='center')
    ax.text(0.95, 10.05, 'Üst katta: acil stop, 2 IR alıcı,\nvoltmetre. Açma/kapama anahtarı\nve şarj pogo pini gövde yüzeyinde.',
            fontsize=6.2, va='top', color='#333')
    ax.text(1.25, 5.12, 'Lehim noktası: pil +, 7.5 A sigorta ve 5 A sigorta burada birleşir', fontsize=5.4, va='center', color='#333')
    ax.text(x2h[4] + 0.2, 7.55, 'Pil ölçüm birleşimi (bük + makaron): 100k ve 27k\ndirençlerin boş bacakları + ESP32 VN kablosu', fontsize=5.2, color=C['SEN'], va='center')


if __name__ == '__main__':
    fig = plt.figure(figsize=(W, H)); ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(0, W); ax.set_ylim(0, H); ax.axis('off')
    make(ax); fig.savefig('t.png', dpi=110)
