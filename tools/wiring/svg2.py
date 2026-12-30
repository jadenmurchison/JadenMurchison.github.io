exec(open('/home/claude/gen2/helpers.py').read())
W,H=1400,1190
V5="#f08c00";G="#1b1b1b";V12="#d62828";V6="#868e96";PWM="#1c7ed6";DIR="#7048e8"
ENC="#0c8599";I2C="#d9a400";IRC="#2b9348";GATE="#d6336c";LED="#5c940d";BUZ="#9c36b5";BLU="#1971c2";MBK="#212529";MRD="#e03131"
def cap(x,y,label,lx=None,anchor="start",pol=True):
    # vertical capacitor symbol centred at x, top lead at y (lead 8, plates, lead 8)
    a(f'<path d="M{x} {y}v9M{x-9} {y+9}h18M{x-9} {y+15}h18M{x} {y+15}v9" stroke="#1b1b1b" stroke-width="2" fill="none"/>')
    if pol: t(x-12,y+9,"+",10,"#1b1b1b","middle",700)
    t(lx if lx is not None else x+14,y+17,label,10,"#495057",anchor)
def vres(x,y1,y2,label,lx,anchor="start"):
    a(f'<rect x="{x-6}" y="{y1}" width="12" height="{y2-y1}" rx="2" fill="#f3e6c8" stroke="#5a4a2a" stroke-width="1.2"/>')
    for k in (0.3,0.5,0.7):
        yy=y1+(y2-y1)*k;a(f'<line x1="{x-6}" y1="{yy}" x2="{x+6}" y2="{yy}" stroke="#8a5a2a" stroke-width="2"/>')
    t(lx,(y1+y2)/2+4,label,11,"#1b1b1b",anchor)

a(f'<rect width="{W}" height="{H}" fill="#ffffff"/><rect width="{W}" height="{H}" fill="url(#grid)"/>')
# ================= wires =================
# 5 V rails: top (y30) and bottom (y1040), joined down the left edge
wire([(40,30),(1210,30)],V5,6); t(600,22,"5 V rail from Buck 1",11,V5,"start",600)
wire([(40,1040),(1380,1040)],V5,6); t(1000,1060,"5 V rail from Buck 1",11,V5,"start",600)
wire([(40,30),(40,1040)],V5)
# Buck 1 OUT+ -> top rail
wire([(560,75),(600,75)],V5);wire([(590,75),(590,30)],V5);dot(590,30,V5);dot(590,75,V5)
# TB6612 VCC -> top rail (crosses the 12 V trunk, no dot)
wire([(180,290),(180,30)],V5);dot(180,30,V5)
# encoder VCC
wire([(880,170),(880,190),(850,190),(850,30)],V5);dot(850,30,V5)
wire([(1170,170),(1170,190),(1200,190),(1200,30)],V5);dot(1200,30,V5)
# Arduino 5V pin -> bottom rail
wire([(580,720),(580,1040)],V5);dot(580,1040,V5)
# bottom module VCC
for x in (620,1060,1230):wire([(x,950),(x,1040)],V5);dot(x,1040,V5)
# 12 V chain: battery+ -> fuse -> switch -> trunk
wire([(220,140),(240,140)],V12);wire([(290,140),(310,140)],V12);wire([(360,140),(380,140)],V12)
wire([(380,80),(380,260),(70,260),(70,720),(360,720)],V12)
wire([(380,80),(400,80)],V12);dot(380,140,V12);wire([(380,200),(400,200)],V12);dot(380,200,V12)
t(232,276,"+12 V trunk",11,V12,"start",600)
dot(110,720,V12);dot(200,720,V12);dot(330,720,V12)
# charge jack -> BMS (dashed)
a('<path d="M145 90 L145 110" fill="none" stroke="#d62828" stroke-width="2.4" stroke-dasharray="6 5" stroke-linecap="round"/>')
t(152,104,"charge via BMS",9.5,"#495057","start")
# Buck 2 OUT+ (6 V) -> TB6612 VM
wire([(560,195),(590,195),(590,275),(300,275),(300,290)],V6)
t(470,290,"+6 V motor rail",11,"#495057","middle",600)
dot(330,275,V6);cap(330,275,"C2 470 µF",344);gwire(330,299,6)
# grounds of buck modules and battery
gwire(400,115,10);gwire(400,235,10);gwire(560,115,10);gwire(560,235,10)
wire([(220,200),(232,200)],G);gnd(232,200)
cap(600,75,"C1 470 µF",614);gwire(600,99,6)
# TB6612 control pins (right edge x=350) -> Arduino top pins
ctl=[("BIN2",960,DIR),("BIN1",920,DIR),("STBY",880,DIR),("AIN1",840,DIR),("AIN2",760,DIR),("PWMA",720,PWM),("PWMB",680,PWM)]
for k,(l,px,c) in enumerate(ctl):
    y=310+27*k; wire([(350,y),(px,y),(px,560)],c)
# motor outputs
for x,c in ((150,MRD),(185,MBK),(245,MRD),(280,MBK)):wire([(x,500),(x,560)],c,3)
gwire(325,500,12)
# encoders -> D3 / D2
wire([(1000,170),(1000,560)],ENC);wire([(1040,170),(1040,560)],ENC)
gwire(940,170,12);gwire(1110,170,12)
# blower gate: D12 up and around to the left
wire([(600,560),(600,528),(440,528),(440,902),(410,902)],GATE)
t(500,520,"pin 12 → gate",10,GATE,"middle",600)
# Arduino ground and VIN
gwire(520,560,12,True);gwire(620,720,14)
# bottom signal routing
wire([(820,720),(820,790),(690,790),(690,850)],IRC)          # A0 IR gesture
wire([(860,720),(860,812),(760,812),(760,830)],LED)          # A1 LED via R3
wire([(900,720),(900,850)],BUZ)                               # A2 buzzer
wire([(940,720),(940,780),(1100,780),(1100,850)],IRC)        # A3 IR edge
wire([(980,720),(980,765),(1260,765),(1260,850)],I2C)        # A4 SDA
wire([(1020,720),(1020,750),(1300,750),(1300,850)],I2C)      # A5 SCL
# blower stage
cap(110,720,"",0);gwire(110,744,8);t(80,780,"C5 470 µF",10,"#495057","start");t(80,793,"25 V",10,"#495057","start")
wire([(200,720),(200,750)],V12)
wire([(330,720),(330,760)],V12);wire([(330,800),(330,850)],BLU)
a('<rect x="321" y="760" width="18" height="40" rx="2" fill="#2b2b2b"/><rect x="321" y="762" width="18" height="6" fill="#adb5bd"/>')
t(348,778,"D1 1N4007",10,"#495057","start",600);t(348,791,"stripe to +12 V",9.5,"#495057","start")
wire([(200,830),(200,850),(330,850)],BLU);dot(265,850,BLU);dot(330,850,BLU);wire([(265,850),(265,870)],BLU)
t(345,846,"switched blower −",9.5,"#1971c2","start",600)
gwire(265,935,12)
wire([(300,902),(310,902)],GATE);res(310,350,902,"R1 1 kΩ",889)
wire([(350,902),(410,902)],GATE);dot(380,902,GATE)
wire([(380,902),(380,915)],GATE);vres(380,915,950,"R2 10 kΩ",392);wire([(380,950),(380,958)],G);gnd(380,958)
# LED
vres(760,830,866,"R3 220 Ω",772);wire([(760,866),(760,880)],LED)
a('<path d="M749 880 L771 880 L760 898 Z" fill="#69db7c" stroke="#2b8a3e" stroke-width="1.5"/><line x1="749" y1="899" x2="771" y2="899" stroke="#2b8a3e" stroke-width="2.4"/>')
gwire(760,899,12);t(776,904,"green LED",11,"#1b1b1b","start",600)
# buzzer and module grounds
wire([(940,850),(975,850),(975,860)],G);gnd(975,860)
gwire(670,950,12);gwire(1120,950,12);gwire(1290,950,12);gwire(1350,950,12)
# ================= parts =================
# charge jack
rect(95,48,100,42,"#343a40","#212529");t(145,66,"DC jack",11,"#fff","middle",600);t(145,81,"12.6 V charger",9,"#ced4da")
# battery
rect(70,110,150,120,"#343a40","#212529")
a('<rect x="70" y="110" width="40" height="120" rx="6" fill="#e8a33d"/>')
t(165,150,"12 V",18,"#fff","middle",700);t(165,170,"Li-ion pack",11,"#dee2e6");t(165,186,"3S, built-in BMS",10,"#dee2e6");t(165,202,"rechargeable",10,"#dee2e6")
t(212,135,"+",13,"#ff8787","end",700);t(212,205,"−",15,"#fff","end",700)
pin(220,140);pin(220,200)
# fuse and switch
rect(240,128,50,24,"#fff","#343a40",4);t(265,144,"F1 5 A",10,"#1b1b1b","middle",600)
rect(310,128,50,24,"#fff","#343a40",4);t(335,144,"SW1",10,"#1b1b1b","middle",600)
t(265,170,"fuse",9.5,"#495057");t(335,170,"switch",9.5,"#495057")
pin(240,140,);pin(290,140);pin(310,140);pin(360,140)
# buck converters
for y0,name,out,amps in ((45,"Buck 1, logic","12 V → 5.0 V","1 A or more"),(165,"Buck 2, motors","12 V → 6.0 V","3 A or more")):
    rect(400,y0,160,80,"#1c4f9c","#0f2f63")
    a(f'<rect x="455" y="{y0+18}" width="34" height="34" rx="3" fill="#212529"/><circle cx="525" cy="{y0+40}" r="12" fill="#495057" stroke="#adb5bd"/>')
    t(480,y0+14,name,10.5,"#fff","middle",700);t(472,y0+66,out,9.5,"#dbe4ff");t(472,y0+77,amps,8.5,"#bac8ff")
    t(410,y0+38,"IN+",8,"#fff","start");t(410,y0+68,"IN−",8,"#fff","start")
    t(550,y0+33,"OUT+",8,"#fff","end");t(550,y0+68,"OUT−",8,"#fff","end")
    pin(400,y0+35);pin(400,y0+70);pin(560,y0+30);pin(560,y0+70)
# TB6612FNG
rect(120,290,230,210,"#6741d9","#3b1f8f")
rect(170,330,70,70,"#212529","#000",3)
t(205,425,"TB6612FNG",15,"#fff","middle",700);t(205,442,"dual motor driver",11,"#e5dbff")
t(205,458,"STBY must be HIGH",9.5,"#d0bfff");t(205,365,"chip",9.5,"#adb5bd")
for k,(l,px,c) in enumerate(ctl):
    y=310+27*k; t(340,y+4,l,10,"#fff","end");pin(350,y)
t(180,308,"VCC",9,"#fff");pin(180,290);t(300,308,"VM",9,"#fff");pin(300,290)
for x,l in ((150,"AO1"),(185,"AO2"),(245,"BO1"),(280,"BO2"),(325,"GND")):t(x,489,l,8.5,"#fff");pin(x,500)
# motors
for x0,n,px,cl in ((115,"A",(150,185),"C3"),(225,"B",(245,280),"C4")):
    rect(x0,560,95,95,"#ced4da","#495057",10)
    a(f'<circle cx="{x0+47}" cy="618" r="14" fill="#adb5bd" stroke="#495057"/><circle cx="{x0+47}" cy="618" r="4" fill="#343a40"/>')
    t(x0+47,584,f"motor {n}",11,"#212529","middle",600);t(x0+47,646,"left wheel" if n=="A" else "right wheel",9.5,"#495057")
    t(x0+47,672,f"{cl} 0.1 µF across tabs",8.5,"#495057")
    for p in px:pin(p,560)
# Arduino (same drawing as v1)
rect(480,560,600,160,"#0f6e8c","#083d4f",8)
a('<rect x="448" y="575" width="36" height="38" rx="3" fill="#adb5bd" stroke="#495057"/><rect x="448" y="625" width="34" height="80" rx="4" fill="#212529" stroke="#000"/>')
t(466,598,"USB",9,"#212529","middle",600);t(500,656,"DC jack",9.5,"#bfe3ee","start")
t(780,632,"Arduino Uno",17,"#fff","middle",700);t(780,652,"ATmega328P · ~ = PWM",11,"#bfe3ee")
t(780,670,"fed at the 5V pin · USB for programming only",9.5,"#bfe3ee")
t(1060,630,"0, 1 = serial",9.5,"#bfe3ee","end");t(1060,643,"(left free)",9.5,"#bfe3ee","end")
top=[(520,"GND",1),(560,"13",0),(600,"12",1),(640,"11",0),(680,"~10",1),(720,"~9",1),(760,"8",1),(840,"7",1),(880,"~6",1),(920,"~5",1),(960,"4",1),(1000,"~3",1),(1040,"2",1)]
for x,l,u in top:pin(x,560,u);t(x,580,l,11,"#fff")
bot=[(580,"5V",1),(620,"GND",1),(660,"VIN",0),(820,"A0",1),(860,"A1",1),(900,"A2",1),(940,"A3",1),(980,"A4",1),(1020,"A5",1)]
for x,l,u in bot:pin(x,720,u);t(x,707,l,11,"#fff")
# encoders
for x0,name,shaft,ps in ((860,"Encoder L","on motor A",((880,"VCC"),(940,"GND"),(1000,"OUT"))),(1030,"Encoder R","on motor B",((1040,"OUT"),(1110,"GND"),(1170,"VCC")))):
    rect(x0,60,155,110,"#212529","#000")
    a(f'<circle cx="{x0+77}" cy="100" r="22" fill="#495057" stroke="#868e96" stroke-width="2"/><circle cx="{x0+77}" cy="100" r="6" fill="#ced4da"/>')
    for k in range(8):
        import math
        ang=k*math.pi/4;a(f'<rect x="{x0+77+15*math.cos(ang)-2}" y="{100+15*math.sin(ang)-2}" width="4" height="4" fill="#212529"/>')
    t(x0+77,138,name,11,"#fff","middle",600);t(x0+77,151,shaft,9,"#adb5bd")
    for p,l in ps:t(p,166,l,8,"#fff");pin(p,170)
# blower
rect(150,750,130,80,"#2b2b2b","#000")
a('<circle cx="240" cy="790" r="24" fill="#495057" stroke="#adb5bd"/><circle cx="240" cy="790" r="8" fill="#ced4da"/>')
t(162,786,"Blower",12,"#fff","start",600);t(162,802,"12 V",10,"#ced4da","start")
t(193,764,"+",11,"#ff8787","end",700);t(193,826,"−",12,"#fff","end",700)
pin(200,750);pin(200,830)
# MOSFET
rect(232,870,68,65,"#212529","#000",4)
t(266,898,"Q1 N-MOSFET",8.5,"#fff","middle",600);t(266,911,"logic-level",8,"#adb5bd");t(266,923,"STP40NF03L",8,"#adb5bd")
t(256,866,"D",9,"#495057","end",600);t(256,950,"S",9,"#495057","end",600);t(306,894,"G",9,"#495057","start",600)
pin(265,870);pin(265,935);pin(300,902)
t(84,700,"Blower stage",13,"#1b1b1b","start",700)
# IR gesture
rect(600,850,110,100,"#212529","#000")
a('<circle cx="655" cy="884" r="14" fill="#495057" stroke="#868e96"/><circle cx="655" cy="884" r="6" fill="#7950f2" opacity=".7"/>')
t(655,914,"IR gesture",10.5,"#fff","middle",600);t(655,927,"top of housing",8.5,"#adb5bd")
pin(690,850);t(690,866,"OUT",8,"#fff")
for p,l in ((620,"VCC"),(670,"GND")):t(p,944,l,8,"#fff");pin(p,950)
# buzzer
a('<circle cx="920" cy="895" r="32" fill="#212529"/><circle cx="920" cy="895" r="8" fill="#e9d8a6"/>')
t(920,945,"buzzer, active 5 V",10.5,"#1b1b1b","middle",600)
t(902,874,"+",11,"#fff","middle",700);t(938,874,"−",13,"#fff","middle",700)
pin(900,850);pin(940,850)
# IR edge
rect(1040,850,120,100,"#212529","#000")
a('<circle cx="1100" cy="884" r="14" fill="#495057" stroke="#868e96"/><circle cx="1100" cy="884" r="6" fill="#7950f2" opacity=".7"/>')
t(1100,914,"IR edge",10.5,"#fff","middle",600);t(1100,927,"faces down, front",8.5,"#adb5bd")
t(1100,866,"OUT",8,"#fff");pin(1100,850)
for p,l in ((1060,"VCC"),(1120,"GND")):t(p,944,l,8,"#fff");pin(p,950)
# MPU-6050
rect(1200,850,180,100,"#1c4f9c","#0f2f63")
rect(1335,862,26,26,"#212529","#000",2)
t(1290,904,"MPU-6050 gyro",11,"#fff","middle",700);t(1290,918,"GY-521 · I2C 0x68",8.5,"#dbe4ff")
for p,l in ((1260,"SDA"),(1300,"SCL")):t(p,866,l,8,"#fff");pin(p,850)
for p,l in ((1230,"VCC"),(1290,"GND"),(1350,"AD0")):t(p,944,l,8,"#fff");pin(p,950)
# title block
a('<rect x="1060" y="1078" width="320" height="100" rx="2" fill="#fff" stroke="#343a40" stroke-width="1.5"/><line x1="1060" y1="1116" x2="1380" y2="1116" stroke="#343a40"/>')
t(1075,1104,"Deskinator v2: proposed wiring",15,"#1b1b1b","start",700)
t(1075,1135,"Uno · TB6612FNG · encoders · MPU-6050 · 2 bucks",11,"#343a40","start")
t(1075,1151,"Dot = joined. Crossing, no dot = not joined.",11,"#343a40","start")
t(1075,1167,"Every ground symbol joins the star ground.",11,"#343a40","start")
print("\n".join(O))
