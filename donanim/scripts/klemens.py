import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch
W, H = 16.54, 11.69
RED='#c62828'; BLK='#222'; ORG='#e08a00'; PUR='#7547c9'; TEAL='#178a5a'; BLU='#1f5fbf'
P = 0.34
CW = 4.75


def block(ax, x, y, title, sub, rows, fc='#f4f6f7'):
    h = P * 5 + 0.72
    ax.add_patch(FancyBboxPatch((x, y - h), CW, h, boxstyle='round,pad=0.02,rounding_size=0.08', fc=fc, ec='#333', lw=1.1))
    ax.text(x + 0.12, y - 0.26, title, fontsize=10.5, weight='bold', va='center')
    ax.text(x + CW - 0.12, y - 0.26, sub, fontsize=8, va='center', ha='right', color='#555')
    for i, (s, t, a, c) in enumerate(rows):
        yy = y - 0.7 - i * P
        ax.add_patch(Rectangle((x + 0.12, yy - 0.13), 0.32, 0.26, fc='white', ec='#333', lw=0.7))
        ax.text(x + 0.28, yy, s, fontsize=8, ha='center', va='center', family='monospace')
        ax.plot([x + 0.52, x + 0.82], [yy, yy], c=c, lw=2.8, solid_capstyle='round')
        ax.text(x + 0.92, yy, t, fontsize=8.4, va='center')
        ax.text(x + CW - 0.1, yy, a, fontsize=7, va='center', ha='right', color='#666', family='monospace')
    return y - h


def make(ax):
    ax.text(0.8, H - 0.95, '6. Klemens bağlantı planı (4 × Wago 5\'li)', fontsize=15, weight='bold', va='center')
    ax.text(0.8, H - 1.32, '4 tane Wago 221-415. Aynı Wago\'nun 5 deliği birbirine bağlıdır. Kalın kablo 11 mm soyulur. Jumper\'ın erkek pini doğrudan girer. '
            '"2 uç": iki jumper pini (plastiği sökülmüş, yan yana, makaronlu) aynı deliğe girer, lehim gerekmez. Her deliği çekerek ve multimetreyle kontrol et.', fontsize=8.5, color='#444', va='center')
    x0, x1 = 0.9, 0.9 + CW + 0.3
    Y = H - 1.75
    ax.text(x0, Y, 'GÜÇ  ·  orta kat', fontsize=9, weight='bold', color=RED)
    b = block(ax, x0, Y - 0.15, 'X1 · Wago 5\'li', '+12V, anahtardan sonra', [
        ('1', '← SW1 anahtar çıkışı', '16AWG', RED),
        ('2', 'Sol BTS7960 B+', '16AWG', RED),
        ('3', 'Sağ BTS7960 B+', '16AWG', RED),
        ('4', '→ F2 2 A → LM2596 IN+', '20AWG', RED),
        ('5', 'A0926 V+ (üst kat)  +  R1 100 kΩ   2 uç', '20AWG', RED)])
    block(ax, x1, Y - 0.15, 'X2 · Wago 5\'li', 'GND (güç)', [
        ('1', 'XT30 − (alt kat)  +  A0831 OUT−   2 uç', '16AWG', BLK),
        ('2', 'Sol BTS7960 B−', '16AWG', BLK),
        ('3', 'Sağ BTS7960 B−', '16AWG', BLK),
        ('4', 'LM2596 IN−', '20AWG', BLK),
        ('5', 'A0926 GND (üst kat)  +  R2 27 kΩ   2 uç', '20AWG', BLK)])
    Y2 = b - 0.35
    ax.text(x0, Y2, 'SİNYAL  ·  orta kat, ESP32\'nin yanı', fontsize=9, weight='bold', color=PUR)
    b2 = block(ax, x0, Y2 - 0.15, 'X3 · Wago 5\'li', '+3V3 (VCC)', [
        ('1', '← ESP32 3V3 pini', '24AWG', PUR),
        ('2', 'U3 VCC + U4 VCC (alt kat)   2 uç', 'jumper', PUR),
        ('3', 'M1 mavi + M2 mavi (alt kat)   2 uç', '', BLU),
        ('4', 'MPU6050 VCC (alt kat)', 'jumper', PUR),
        ('5', 'U6 VS + U7 VS (üst kat)   2 uç', '24AWG', PUR)], fc='#f3f0fa')
    block(ax, x1, Y2 - 0.15, 'X4 · Wago 5\'li', 'GND (sinyal)', [
        ('1', '← ESP32 GND pini', '24AWG', BLK),
        ('2', 'U3 GND + U4 GND + R5 alt bacağı   3 uç', 'jumper', BLK),
        ('3', 'M1 siyah + M2 siyah (alt kat)   2 uç', '', BLK),
        ('4', 'MPU6050 GND (alt kat)', 'jumper', BLK),
        ('5', 'U6 GND + U7 GND (üst kat)   2 uç', '24AWG', BLK)], fc='#f3f0fa')

    xr = x1 + CW + 0.45
    ax.text(xr, Y, 'Wago dışındaki ekler (sadece 4 tane)', fontsize=10.5, weight='bold')
    ax.text(xr, Y - 0.3, 'A lehimlenir (16 AWG güç). C, EN ve DOCK bükülüp makaronlanabilir.', fontsize=8, color='#444')
    spl = [
        ('A', 'XT30 + ile F3 5 A\'dan gelen A0831 OUT+ birleşir,\n→ F1 7.5 A → SW1 → X1.1. Lehimle.\n(12 V adaptör testinde: adaptör + buraya)'),
        ('C', 'Pil ölçüm bölücüsü: R1\'in üst bacağı X1.5\'e, R2\'nin\nalt bacağı X2.5\'e girer. R1 ve R2\'nin boşta kalan\nbacakları + U1 VN (GPIO39) jumper\'ı birleşir.'),
        ('EN', 'Her sürücüden R_EN ve L_EN jumper\'ı (toplam 4),\nR5\'in üst bacağı ve acil stop NC kablosu birleşir.\nR5\'in alt bacağı X4.2\'ye. Acil stop C → U1 D4.'),
        ('DOCK', 'R3 10k ve R4 18k A0831\'in IN+ / IN− uçlarına,\npogo kablolarıyla birlikte. R3–R4 birleşimi\n→ U1 VP (GPIO36).'),
        ('X', 'Eskiden D–I olan ekler artık yok: o kablolar\n"2 uç" olarak doğrudan Wago deliğine giriyor.'),
    ]
    yy = Y - 0.7
    for kk, t in spl:
        ax.text(xr, yy, kk, fontsize=8.5, weight='bold', family='monospace', va='top')
        ax.text(xr + 0.6, yy, t, fontsize=8, va='top')
        yy -= 0.2 + 0.2 * (t.count('\n') + 1)

    yb = b2 - 0.4
    ax.text(x0, yb, 'ESP32\'ye doğrudan giden kablolar', fontsize=10.5, weight='bold')
    direct = [('Sol RPWM → GPIO25', 'Sol LPWM → GPIO26', 'Sağ RPWM → GPIO27', 'Sağ LPWM → GPIO14'),
              ('Sol enk. sarı → GPIO32', 'Sol enk. yeşil → GPIO33', 'Sağ enk. sarı → GPIO18', 'Sağ enk. yeşil → GPIO19'),
              ('MPU SDA → GPIO21', 'MPU SCL → GPIO22', 'TSOP sol OUT → GPIO34', 'TSOP sağ OUT → GPIO35'),
              ('LM2596 OUT+ → 5V', 'LM2596 OUT− → GND', 'EN (acil stop C) → GPIO4', 'Bölücüler → GPIO36 / 39')]
    for j, col in enumerate(direct):
        for i, t in enumerate(col):
            ax.text(x0 + j * 2.4, yb - 0.32 - i * 0.25, t, fontsize=7.8)
    ax.text(x0, yb - 1.45, 'Motor kırmızı / beyaz kabloları doğrudan sürücünün M+ / M− vidalı ucuna (20 AWG). '
            'ESP32\'nin iki GND pini var: 3V3 yanındaki X4.1\'e, VIN yanındaki LM2596 OUT−\'a.', fontsize=8, color='#444')

if __name__ == '__main__':
    fig = plt.figure(figsize=(W, H)); ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(0, W); ax.set_ylim(0, H); ax.axis('off'); make(ax); fig.savefig('k.png', dpi=70)
