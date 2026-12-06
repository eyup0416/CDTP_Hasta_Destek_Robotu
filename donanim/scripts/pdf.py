import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.patches import Rectangle
from PIL import Image
W,H=16.54,11.69
PROJ='ÇDTP · Ev İçi Hasta Destek Robotu (iki tekerlekli denge robotu)'
sheets=[('TOPLU','Toplu bağlantı şeması'),('s1.png','Güç dağıtımı ve şarj'),('s2.png','Motor sürücüler, motorlar ve acil stop'),('s3.png','Kontrolcü ve sensörler'),(None,'Net listesi'),('KLEMENS','Klemens bağlantı planı')]
nets=[
('+BATT','BMS P+ (J1 üzerinden), F1, F3','Anahtardan önceki pil hattı'),
('+12V','SW1 çıkışı','U3 B+, U4 B+, F2→U2 IN+, U9 V+, R1'),
('+5V','U2 OUT+','U1 5V/VIN'),
('+3V3','U1 3V3','U3/U4 VCC, M1/M2 enkoder VCC, U5 VCC, R6, R7'),
('GND','J1 −, BMS P−','Tüm GND sembolleri ortak'),
('VDOCK','J2 pin 1','U8 IN+, R3'),
('PWM_SOL_R / _L','U1 GPIO25 / GPIO26','U3 RPWM / LPWM'),
('PWM_SAG_R / _L','U1 GPIO27 / GPIO14','U4 RPWM / LPWM'),
('EN_CTRL','U1 GPIO4','SW2 (NC) girişi'),
('EN','SW2 çıkışı, R5','U3 R_EN, L_EN, U4 R_EN, L_EN'),
('ENC_SOL_A / _B','M1 C1 sarı / C2 yeşil','U1 GPIO32 / GPIO33'),
('ENC_SAG_A / _B','M2 C1 sarı / C2 yeşil','U1 GPIO18 / GPIO19'),
('SDA / SCL','U5 SDA / SCL','U1 GPIO21 / GPIO22'),
('IMU_INT','U5 INT','U1 GPIO23 (isteğe bağlı)'),
('IR_L / IR_R','U6 OUT / U7 OUT','U1 GPIO34 / GPIO35'),
('DOCK_SENSE','R3–R4 orta noktası','U1 GPIO36'),
('BAT_SENSE','R1–R2 orta noktası','U1 GPIO39'),
]
parts=[('BT1','3S1P Li-ion, 3× Aspilsan INR18650A28'),('U10','A0703 3S 10 A BMS'),('J1','XT30 konnektör'),('J2','2 pinli manyetik pogo pin'),
('F1 / F2 / F3','Mini bıçak sigorta 7.5 A / 2 A / 5 A'),('SW1','Rocker anahtar 10 A'),('SW2','Acil stop, NC kontak'),
('U1','ESP32-WROOM-32 DevKit 30 pin + shield (orta kat)'),('U2','LM2596 düşürücü, 5.0 V ayarlı'),('U3, U4','BTS7960 motor sürücü (alt kat)'),
('U5','MPU6050 (GY-521, alt kat)'),('U6, U7','TSOP38238 IR alıcı'),('U8','A0831 şarj modülü'),('U9','A0926 voltmetre'),
('M1, M2','JGB37-520 12 V enkoderli motor'),('R1 / R2','100 kΩ / 27 kΩ'),('R3 / R4','10 kΩ / 18 kΩ'),('R5','10 kΩ'),('R6, R7','100 Ω'),('C1, C2','4.7 µF elektrolitik'),('X1–X4','Wago 221-415, 5\'li (orta kat)')]
def frame(fig,n,title):
    ax=fig.add_axes([0,0,1,1]); ax.set_xlim(0,W); ax.set_ylim(0,H); ax.axis('off')
    ax.add_patch(Rectangle((0.4,0.4),W-0.8,H-0.8,fill=False,lw=1.6))
    ax.add_patch(Rectangle((0.55,0.55),W-1.1,H-1.1,fill=False,lw=0.6))
    bx,by,bw,bh=W-7.55,0.55,7.0,1.5
    ax.add_patch(Rectangle((bx,by),bw,bh,fill=False,lw=1.2))
    for yy in (by+0.5,by+1.0): ax.plot([bx,bx+bw],[yy,yy],lw=0.6,c='k')
    for xx in (bx+4.6,): ax.plot([xx,xx],[by,by+1.0],lw=0.6,c='k')
    ax.text(bx+0.1,by+1.25,PROJ,fontsize=9,va='center',weight='bold')
    ax.text(bx+0.1,by+0.75,'Başlık: '+title,fontsize=9.5,va='center')
    ax.text(bx+4.7,by+0.75,'Sayfa: %d / %d'%(n,len(sheets)),fontsize=9,va='center')
    ax.text(bx+0.1,by+0.25,'ÇDTP Ekibi',fontsize=7.6,va='center')
    ax.text(bx+4.7,by+0.25,'Tarih: 01.12.2026   Rev: B',fontsize=8,va='center')
    ax.text(0.75,0.75,'Semboller: IEEE Std 315 / IEC 60617. Aynı isimli net etiketleri ve aynı güç sembolleri (+12V, +5V, +3V3, GND) birbirine bağlıdır.\nNC: bağlantı yok. Kablo: güç hattı 16 AWG, motor ve 5 V hattı 20 AWG, sinyaller 24 AWG / jumper.',fontsize=8,va='bottom')
    return ax
with PdfPages('CDTP_Denge_Robotu_Devre_Semasi.pdf') as pdf:
    for i,(img,title) in enumerate(sheets,1):
        fig=plt.figure(figsize=(W,H)); ax=frame(fig,i,title)
        (img not in ('KLEMENS','TOPLU')) and ax.text(0.8,H-0.95,'%d. %s'%(i,title),fontsize=15,weight='bold',va='center')
        if img=='TOPLU':
            import toplu; toplu.make(ax)
        elif img=='KLEMENS':
            import klemens; klemens.make(ax)
        elif img:
            im=Image.open(img); iw,ih=im.size
            x0,y0,x1,y1=0.9,2.4,W-0.9,H-1.35
            s=min((x1-x0)/iw,(y1-y0)/ih); w,h=iw*s,ih*s
            iax=fig.add_axes([(x0+(x1-x0-w)/2)/W,(y0+(y1-y0-h)/2)/H,w/W,h/H]); iax.imshow(im); iax.axis('off')
        else:
            y=H-1.6
            ax.text(0.9,y,'Net',weight='bold',fontsize=10); ax.text(3.6,y,'Kaynak',weight='bold',fontsize=10); ax.text(7.0,y,'Gittiği yerler',weight='bold',fontsize=10)
            for n_,a,b in nets:
                y-=0.42; ax.plot([0.9,10.9],[y+0.28,y+0.28],lw=0.3,c='#999')
                ax.text(0.9,y,n_,fontsize=9,family='monospace'); ax.text(3.6,y,a,fontsize=9); ax.text(7.0,y,b,fontsize=9)
            y=H-1.6; X=11.4
            ax.text(X,y,'Ref',weight='bold',fontsize=10); ax.text(X+1.5,y,'Parça',weight='bold',fontsize=10)
            for r,p in parts:
                y-=0.38; ax.text(X,y,r,fontsize=8.8,family='monospace'); ax.text(X+1.5,y,p,fontsize=8.8)
        pdf.savefig(fig); 
        fig.savefig('page%d.png'%i,dpi=60); plt.close(fig)
