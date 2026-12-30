import re,html
v1=open('/home/claude/jadenmurchison.github.io/public/projects/deskinator-wiring.html').read()
body=open('/home/claude/gen2/body.svg').read()
E=html.escape
t=v1
# title + search meta
t=t.replace('<title>Deskinator wiring</title>','<title>Deskinator v2: proposed wiring</title>')
t=re.sub(r'<meta name="claude:search" content="[^"]*">','<meta name="claude:search" content="A printed-style wiring sheet for a proposed second version of an autonomous desk-cleaning robot: Arduino Uno, TB6612FNG dual motor driver, two wheel encoders, an MPU-6050 gyro, two buck converters on a rechargeable 12 V Li-ion pack, two IR sensors and a MOSFET-switched blower. Pin-level schematic, colour legend, explanations, a tickable pin checklist, a wire list and pin constants. Like a bench reference for a student robotics project.">',t)
# header
i=t.index('<header class="band"');j=t.index('</header>')+len('</header>')
hdr='''<header class="band" style="padding-bottom:18px">
<p style="margin:0 0 10px"><a href="deskinator/" style="color:inherit">&larr; Back to The Deskinator</a> · <a href="deskinator-wiring.html" style="color:inherit">v1 wiring as built</a></p>
<h1>Deskinator v2: proposed wiring</h1>
<p class="lede">A planned second revision of the Deskinator circuit. It swaps the L298N for a TB6612FNG dual motor driver, adds wheel encoders and an MPU-6050 gyro for measured distance and turns, replaces the 9 V battery with one rechargeable 12 V Li-ion pack and two buck converters, and uses two IR sensors: one for the hand-wave start and one facing down for edge detection. Everything sits on a breadboard with short pre-cut wires instead of jumpers, for a cleaner build. The Uno is drawn with USB on the left: digital pins 13–2 along the top edge, power and analog pins along the bottom.</p>
<p class="lede" style="margin-top:14px;padding:10px 14px;background:var(--card);border-left:4px solid #f08c00;border-radius:6px;color:var(--ink)"><b>Not yet built or tested.</b> This sheet is drawn from a pin plan. Part values are starting points to check against your own modules and datasheets.</p>
</header>'''
t=t[:i]+hdr+t[j:]
# svg
i=t.index('<svg viewBox="0 0 1400 1100"');j=t.index('</svg>')+6
svg=('<svg viewBox="0 0 1400 1190" role="img" aria-label="Proposed Deskinator v2 wiring: a rechargeable 12 V Li-ion pack with a charge jack, fuse and switch feeds two buck converters (5 V logic, 6 V motors) and a MOSFET-switched blower. An Arduino Uno drives a TB6612FNG dual motor driver for two DC motors, reads two wheel encoders, an MPU-6050 gyro over I2C, a gesture IR sensor and a downward edge IR sensor, and drives a green LED and an active buzzer." xmlns="http://www.w3.org/2000/svg" font-family="Inter, Arial, sans-serif">'
     '<defs><pattern id="grid" width="20" height="20" patternUnits="userSpaceOnUse"><circle cx="1" cy="1" r="0.9" fill="#d9dde2"/></pattern></defs>'+body+'</svg>')
t=t[:i]+svg+t[j:]
t=t.replace('<figcaption class="hint">Swipe sideways to see the whole sheet.</figcaption>','<figcaption class="hint">Swipe sideways to see the whole sheet.</figcaption><p class="lede" style="font-size:13px;margin-top:8px">The TB6612FNG control pins are drawn in routing order. Real modules list them in a different order, so follow the printed labels.</p>')
# legend
i=t.index('<div class="legend"');j=t.index('</div>',i)+6
L=[("#f08c00","5 V (Buck 1)"),("#1b1b1b","Ground"),("#d62828","12 V trunk"),("#868e96","6 V motor rail (Buck 2)"),("#1c7ed6","PWMA / PWMB (speed)"),("#7048e8","AIN, BIN, STBY (direction, enable)"),("#0c8599","Encoder pulses"),("#d9a400","I2C (SDA, SCL)"),("#2b9348","IR signal"),("#d6336c","MOSFET gate"),("#1971c2","Blower −, switched"),("#5c940d","LED"),("#9c36b5","Buzzer"),("#212529","Motor black"),("#e03131","Motor red")]
leg='<div class="legend" aria-label="Wire colour legend">'+''.join(f'<span><i style="background:{c}{";outline:1px solid var(--rule)" if c in ("#1b1b1b","#212529") else ""}"></i>{E(n)}</span>' for c,n in L)+'</div>'
t=t[:i]+leg+t[j:]
# why
i=t.index('<div class="why">');j=t.index('</div>\n</section>',i)
W=[
("#d62828","One pack, two buck converters",["One 12 V Li-ion pack feeds everything. It passes through a 5 A fuse and switch SW1 onto a +12 V trunk. Buck 1 drops that to 5.0 V for the Uno's 5V pin and every 5 V part; Buck 2 drops it to 6.0 V for the motors only, so drive speed stays steady as the pack sags and the blower starts. The blower runs straight from the trunk.","Size Buck 2 for 3 A or more, because small gear motors can draw well over an amp when a wheel stalls. Buck 1 needs about 1 A; the 5 V parts together should draw roughly 250 mA (an estimate, not a measurement). All grounds meet at one star point at the battery negative."]),
("#f08c00","Charging",["The barrel jack connects to the pack's BMS charge input (dashed line), so the BMS still controls cell voltage. Use a 12.6 V charger made for 3S Li-ion, switch SW1 off while charging, and stay nearby.","If a pack has no BMS, don't wire a jack into it: charge it outside the robot with a proper balance charger."]),
("#7048e8","TB6612FNG motor driver",["Seven Uno pins drive it: two PWM speed pins (D9 and D10, both on Timer1 so the motors share one PWM frequency), four direction pins, and STBY, which must be HIGH for the motors to move. VM takes the 6 V rail and VCC takes 5 V. Setting both inputs of a channel HIGH gives a short brake, which stops a wheel faster than reversing it.","Compared with the L298N it drops far less voltage and runs cooler. Direction pins avoid D13, because the bootloader blinks it at reset and could twitch a wheel."]),
("#0c8599","Wheel encoders",["Single-channel slotted-disc encoders give one pulse train per wheel. Their outputs go to D3 and D2, the Uno's only two external-interrupt pins. That counts distance and speed; direction comes from the last command sent.","Quadrature encoders with A and B channels would need one more pin each, and D11 and D13 are free for that."]),
("#d9a400","MPU-6050 gyro",["I2C on the Uno is fixed to A4 (SDA) and A5 (SCL). The GY-521 breakout runs from 5 V with its own regulator and pull-ups, and AD0 to GND sets address 0x68.","Mounted flat near the middle of the chassis, it measures yaw: the code takes the gyro bias with the robot still for about a second at startup, then integrates yaw to turn exactly 90 degrees and hold a straight heading. That replaces the hand-tuned drift correction in v1."]),
("#2b9348","Two IR sensors",["The gesture sensor keeps the v1 hand-wave start on A0. The edge sensor faces down at the front on A3 and replaces the ultrasonic sensors, which missed the edge in testing.","Reflective IR modules differ a lot in range (a TCRT5000 reaches about 1 cm, many obstacle modules several centimetres), so pick one that matches the mounting height and shade it from direct sunlight."]),
("#d6336c","Blower stage and capacitors",["Q1, a logic-level N-channel MOSFET, switches the blower's negative side. D12 drives the gate through R1, and R2 pulls the gate low so the blower stays off while the Uno resets. D1 sits across the blower, stripe toward +12 V, to absorb the spike at switch-off.","C1, C2 and C5 are polarised: long leg to the positive net, voltage rating at least double the rail. C3 and C4 are 0.1 µF ceramics across each motor's terminals to cut brush noise."]),
("#adb5bd","Breadboard and spare pins",["Everything except the motors and blower sits on one breadboard, wired with short pre-cut wires that lie flat instead of long jumpers, so the circuit is easier to check and less likely to shake loose.","D11 and D13 are free. D0 and D1 stay clear so USB uploads and the Serial Monitor keep working."]),
]
why='<div class="why">\n'+'\n'.join(f'<article><h3><i style="background:{c}"></i>{E(h)}</h3>'+''.join(f'<p>{E(p)}</p>' for p in ps)+'</article>' for c,h,ps in W)+'\n'
t=t[:i]+why+t[j:]
# JS data
i=t.index("const C={");j=t.index("const esc=")
t=t[:i]+"""const C={v12:'#d62828',gnd:'#1b1b1b',v5:'#f08c00',v6:'#868e96',pwm:'#1c7ed6',dir:'#7048e8',enc:'#0c8599',i2c:'#d9a400',ir:'#2b9348',gate:'#d6336c',blu:'#1971c2',led:'#5c940d',buz:'#9c36b5',mbk:'#212529',mrd:'#e03131',none:'#adb5bd'};
const names={v12:'12 V',gnd:'Ground',v5:'5 V',v6:'6 V',pwm:'PWM speed',dir:'Direction',enc:'Encoder',i2c:'I2C',ir:'IR signal',gate:'Gate drive',blu:'Switched −',led:'LED',buz:'Buzzer',mbk:'Motor',mrd:'Motor',none:'—'};
"""+t[j:]
i=t.index("const edges=[");j=t.index("const KEY=")
t=t[:i]+"""const edges=[
 ['Top edge','Digital pins 13–2 and GND',[
  ['GND','gnd',[['Star ground','Common ground']]],
  ['Pin 12','gate',[['R1 1 kΩ → Q1 gate','Blower on/off']]],
  ['Pin 10','pwm',[['TB6612 PWMB','Right motor speed']]],
  ['Pin 9','pwm',[['TB6612 PWMA','Left motor speed']]],
  ['Pin 8','dir',[['TB6612 AIN2','Left motor direction']]],
  ['Pin 7','dir',[['TB6612 AIN1','Left motor direction']]],
  ['Pin 6','dir',[['TB6612 STBY','HIGH enables the driver']]],
  ['Pin 5','dir',[['TB6612 BIN1','Right motor direction']]],
  ['Pin 4','dir',[['TB6612 BIN2','Right motor direction']]],
  ['Pin 3','enc',[['Encoder L OUT','Interrupt 1']]],
  ['Pin 2','enc',[['Encoder R OUT','Interrupt 0']]],
  ['Spare','none',[['13, 11, 0, 1 left empty','Nothing connected']]]
 ]],
 ['Bottom edge','Power and analog pins',[
  ['5V','v5',[['5 V rail from Buck 1','No USB while live']]],
  ['GND','gnd',[['Star ground','Common ground']]],
  ['A0','ir',[['IR gesture OUT','Hand-wave start']]],
  ['A1','led',[['R3 220 Ω → green LED','Done light']]],
  ['A2','buz',[['Buzzer +','Active buzzer']]],
  ['A3','ir',[['IR edge OUT','Faces the desk']]],
  ['A4','i2c',[['MPU-6050 SDA','Fixed I2C pin']]],
  ['A5','i2c',[['MPU-6050 SCL','Fixed I2C pin']]],
  ['Spare','none',[['VIN and the DC jack unused','Uno fed at 5V']]]
 ]]
];
"""+t[j:]
t=t.replace("const KEY='deskinator-pin-checklist-v1';","const KEY='deskinator-v2-pin-checklist';")
i=t.index("const rows=[");j=t.index("document.getElementById('wl')")
t=t[:i]+"""const rows=[
['Power chain'],
['DC jack','Pack BMS charge input','v12','12.6 V charger in. Never across the discharge output.'],
['12 V pack +','F1 5 A fuse','v12','Fuse as close to the pack as possible'],
['F1','SW1','v12','Rate the switch for 5 A or more'],
['SW1','+12 V trunk','v12','Feeds Buck 1, Buck 2 and the blower'],
['12 V pack −','Star ground','gnd','Every ground returns here'],
['Buck converters'],
['+12 V trunk / GND','Buck 1 IN+ / IN−','v12',''],
['Buck 1 OUT+','5 V rail, Uno 5V pin','v5','Set to 5.0 V with a multimeter first'],
['C1 470 µF','5 V rail to GND','v5','Long leg to +5 V'],
['+12 V trunk / GND','Buck 2 IN+ / IN−','v12',''],
['Buck 2 OUT+','TB6612 VM','v6','Set to 6.0 V; module rated 3 A or more'],
['C2 470 µF','VM to GND, at the driver','v6',''],
['TB6612FNG motor driver'],
['VCC / GND','5 V rail / ground','v5','Logic supply'],
['PWMA / PWMB','Pins 9 / 10','pwm','Speed, both on Timer1'],
['AIN1 / AIN2','Pins 7 / 8','dir','Left motor direction'],
['BIN1 / BIN2','Pins 5 / 4','dir','Right motor direction'],
['STBY','Pin 6','dir','Set HIGH in setup()'],
['AO1 / AO2','Motor A red / black','mrd','Swap the pair if the wheel turns backward'],
['BO1 / BO2','Motor B red / black','mrd',''],
['C3, C4 0.1 µF','Across each motor’s terminals','mbk','Ceramic, soldered on the tabs'],
['Encoders and gyro'],
['Encoder L / R OUT','Pins 3 / 2','enc','External interrupts'],
['Encoder VCC / GND','5 V rail / ground','v5',''],
['MPU-6050 SDA / SCL','A4 / A5','i2c','Fixed I2C pins'],
['MPU-6050 VCC / GND / AD0','5 V rail / ground / ground','v5','AD0 low gives address 0x68'],
['Sensors and feedback'],
['IR gesture OUT','A0','ir','Same threshold logic as v1'],
['IR edge OUT','A3','ir','Faces down at the front'],
['IR sensors VCC / GND','5 V rail / ground','v5',''],
['A1','R3 220 Ω → green LED anode','led','Cathode to ground'],
['A2','Buzzer +','buz','− to ground'],
['Blower switch'],
['+12 V trunk','Blower +, D1 stripe','v12',''],
['Blower −','Q1 drain, D1 anode','blu','Switched low side'],
['Q1 source','Ground','gnd','Check the pin order in the datasheet'],
['Pin 12','R1 1 kΩ → Q1 gate','gate',''],
['Q1 gate','R2 10 kΩ → ground','gate','Keeps the blower off at reset'],
['C5 470 µF, 25 V','+12 V to ground, at the blower','v12','Absorbs start-up surges']
];
"""+t[j:]
i=t.index("const notes=[");j=t.index("document.getElementById('notes')")
t=t[:i]+"""const notes=[
['#f08c00','Set the bucks first','Set Buck 1 to 5.0 V and Buck 2 to 6.0 V with a multimeter before connecting anything else. Without a meter, buy fixed-output modules.'],
['#1b1b1b','Check for shorts','With SW1 off and the pack unplugged, check there is no continuity between the +12 V trunk and ground.'],
['#d62828','Polarity','Check the electrolytic capacitors, the flyback diode (stripe to +12 V), the fuse holder and the barrel jack before power-up.'],
['#d6336c','MOSFET pinout','Confirm Q1’s gate, drain and source from its datasheet: the order differs between parts.'],
['#7048e8','Wheels up','Lift the drive wheels off the table for the first power-up. Run each motor alone and swap its leads if it turns backward. Set STBY HIGH in setup(), or nothing moves.'],
['#0c8599','Uploading code','Switch SW1 off when programming over USB, so Buck 1 is not feeding the 5V pin at the same time.'],
['#868e96','Charging','Charge only with SW1 off, with a 12.6 V Li-ion charger, and stay nearby.']
];
"""+t[j:]
# code
i=t.index('<pre id="code"');j=t.index('</pre>',i)+6
code="""// Deskinator v2: Arduino Uno pin map (proposed)
#define PIN_ENC_R      2   // right wheel encoder OUT (interrupt 0)
#define PIN_ENC_L      3   // left wheel encoder OUT (interrupt 1)
#define PIN_BIN2       4   // TB6612 BIN2
#define PIN_BIN1       5   // TB6612 BIN1
#define PIN_STBY       6   // TB6612 STBY, HIGH = enabled
#define PIN_AIN1       7   // TB6612 AIN1
#define PIN_AIN2       8   // TB6612 AIN2
#define PIN_PWMA       9   // left motor speed (PWM, Timer1)
#define PIN_PWMB      10   // right motor speed (PWM, Timer1)
#define PIN_BLOWER    12   // MOSFET gate through 1 k
#define PIN_IR_START  A0   // IR gesture sensor
#define PIN_LED       A1   // green LED through 220 ohm
#define PIN_BUZZER    A2   // active buzzer
#define PIN_IR_EDGE   A3   // IR edge sensor, faces the desk
// A4 = SDA, A5 = SCL: MPU-6050 on the Wire library, fixed pins.
// Free: 11, 13. Keep 0 and 1 clear for serial.
#define RUN_MS 120000UL    // 2-minute cleaning cycle"""
t=t[:i]+'<pre id="code" style="background:var(--card);border-radius:10px;padding:18px 20px;margin:0"><code>'+E(code)+'</code></pre>'+t[j:]
t=re.sub(r'<footer class="band"[^>]*>.*?</footer>','<footer class="band" style="padding-top:0;font-size:13px;color:var(--mute)">Deskinator v2 · proposed revision of the EK210 Deskinator circuit · Jaden Murchison · drawn from a pin plan, not yet built or tested.</footer>',t,flags=re.S)
open('/home/claude/jadenmurchison.github.io/public/projects/deskinator-v2-wiring.html','w').write(t)
# sanity
for s in ['L298N','HC-SR04','9 V battery','Ultrasonic']:
    print(s, t.count(s))
