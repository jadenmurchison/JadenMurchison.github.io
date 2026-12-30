"""Build the PDF portfolio: HTML pages rendered to a landscape-letter PDF with Chromium."""
import html
from playwright.sync_api import sync_playwright

SITE = "https://jadenmurchison.github.io"
IMG = "file:///home/claude/jadenmurchison.github.io/public/images/"
LOC = "file:///home/claude/pdf/"
FONT = "file:///home/claude/pf/tpl/node_modules/@fontsource-variable/montserrat/files/montserrat-latin-wght-normal.woff2"
E = html.escape


def fig(src, cap, cls=""):
    return f'<figure class="{cls}"><img src="{src}" alt=""><figcaption>{cap}</figcaption></figure>'


def stats(items):
    return '<div class="stats">' + "".join(
        f"<div><b>{E(v)}</b><span>{E(l)}</span></div>" for v, l in items) + "</div>"


def project(n, slug, eyebrow, title, sub, outcome, st, role, visuals, layout, extra="", nexts=None):
    role_html = "".join(f"<li>{r}</li>" for r in role)
    if nexts:
        extra += '<div class="next"><b>What I\'d do differently</b><ul>' + "".join(f"<li>{x}</li>" for x in nexts) + "</ul></div>"
    return f"""
<section class="page project">
  <div class="text">
    <p class="eyebrow">{E(eyebrow)}</p>
    <h1>{E(title)}</h1>
    <p class="sub">{E(sub)}</p>
    <p class="outcome">{outcome}</p>
    {stats(st)}
    <h2>My role</h2>
    <ul>{role_html}</ul>
    {extra}
  </div>
  <div class="vis {layout}">{visuals}</div>
  <footer><span>Jaden Murchison · Engineering Portfolio</span>
  <a href="{SITE}/projects/{slug}/">Full project, videos and code: jadenmurchison.github.io/projects/{slug}</a><span>{n}</span></footer>
</section>"""


CSS = f"""
@font-face{{font-family:Mont;src:url({FONT}) format('woff2');font-weight:100 900}}
@page{{size:11in 8.5in;margin:0}}
*{{box-sizing:border-box;margin:0;padding:0}}
body{{font-family:Mont,sans-serif;color:#18181b;-webkit-print-color-adjust:exact;print-color-adjust:exact}}
a{{color:#cc0000;text-decoration:none}}
.page{{width:11in;height:8.5in;padding:.5in .55in .7in;position:relative;overflow:hidden;page-break-after:always;break-after:page}}
footer{{position:absolute;left:.55in;right:.55in;bottom:.32in;display:flex;justify-content:space-between;gap:20px;font-size:8.5pt;color:#71717a;border-top:1px solid #e4e4e7;padding-top:7px}}
footer a{{font-weight:600}}
.project{{display:grid;grid-template-columns:3.55in 1fr;gap:.35in}}
.eyebrow{{font-size:8pt;font-weight:600;color:#71717a;text-transform:none;margin-bottom:6px}}
h1{{font-size:24pt;line-height:1.05;font-weight:800;color:#cc0000}}
.sub{{font-size:11pt;font-weight:600;margin:6px 0 10px;line-height:1.25}}
.outcome{{font-size:9.5pt;line-height:1.45;color:#27272a}}
.stats{{display:grid;grid-template-columns:1fr 1fr;gap:7px;margin:12px 0 4px}}
.stats div{{border:1px solid #f3c4c4;border-radius:8px;padding:7px 9px;background:#fff}}
.stats b{{display:block;font-size:15pt;font-weight:800;color:#cc0000;line-height:1.1}}
.stats span{{display:block;font-size:7.5pt;color:#52525b;margin-top:2px;line-height:1.25}}
h2{{font-size:10.5pt;font-weight:700;color:#cc0000;margin:12px 0 5px}}
ul{{padding-left:14px}}
li{{font-size:9pt;line-height:1.38;margin-bottom:4px}}
li::marker{{color:#cc0000}}
.next{{margin-top:9px;font-size:8.2pt;line-height:1.38;background:#fdf2f2;border-left:3px solid #cc0000;padding:6px 9px;border-radius:0 6px 6px 0}}
.next ul{{margin-top:3px;padding-left:12px}}
.next li{{font-size:8pt;line-height:1.35;margin-bottom:2px}}
.next b{{color:#cc0000}}
.L-desk2{{grid-template-columns:1fr 1fr 1fr;grid-template-rows:1fr 1fr}}
.L-desk2 figure:nth-child(4){{grid-column:1}}
.L-desk2 figure:nth-child(5){{grid-column:2/4}}
.L-tram{{grid-template-columns:1fr 1fr;grid-template-rows:3.9in 1fr}}
.L-tram figure:first-child{{grid-column:1/3}}
.svgbox{{flex:1;min-height:0;border:1px solid #e4e4e7;border-radius:8px;background:#fff;display:flex;align-items:center;justify-content:center;padding:4px;color:#18181b}}
.svgbox svg{{width:100%;height:100%}}
.cols2{{display:grid;grid-template-columns:1fr 1fr;gap:.3in;height:6.35in}}
.cols2 .col .imgs{{height:3.35in}}
.col .imgs.four{{grid-template-columns:1fr 1fr;grid-template-rows:1fr 1fr}}
.col .nx{{margin-top:8px;font-size:8.2pt;line-height:1.38;background:#fdf2f2;border-left:3px solid #cc0000;padding:5px 8px;border-radius:0 6px 6px 0}}
.col .nx b{{color:#cc0000}}
.looking{{margin-top:14px;max-width:7.6in;font-size:9.5pt;line-height:1.45;background:#fdf2f2;border-left:3px solid #cc0000;padding:7px 10px;border-radius:0 6px 6px 0}}
.looking b{{color:#cc0000}}
.rgrid{{display:grid;grid-template-columns:repeat(4,1fr);grid-template-rows:1fr 1fr;gap:.16in;height:6.35in}}
.rcard{{border:1px solid #f3c4c4;border-radius:10px;padding:8px;display:flex;flex-direction:column;min-height:0;color:inherit}}
.rcard img,.rcard .ph{{width:100%;height:1.35in;object-fit:contain;background:#fff;border:1px solid #e4e4e7;border-radius:6px}}
.rcard .ph{{display:flex;flex-direction:column;align-items:center;justify-content:center;background:#fdf2f2}}
.rcard .ph b{{font-size:15pt;color:#cc0000}}
.rcard .ph span{{font-size:7.5pt;color:#52525b}}
.rcard i{{font-style:normal;font-size:7pt;color:#71717a;font-weight:600;margin-top:6px}}
.rcard h3{{font-size:10pt;font-weight:800;color:#cc0000;line-height:1.15;margin-top:2px}}
.rcard p{{font-size:7.8pt;line-height:1.38;margin-top:4px}}
.rcard .kr{{margin-top:auto;padding-top:5px;font-size:7.8pt}}
.rcard .kr b{{color:#cc0000}}
.vis{{display:grid;gap:.14in;height:7.2in;min-width:0}}
figure{{display:flex;flex-direction:column;min-height:0;min-width:0}}
figure img{{width:100%;flex:1;min-height:0;object-fit:cover;border-radius:8px;border:1px solid #e4e4e7;background:#f4f4f5}}
figure.fit img{{object-fit:contain;background:#fff}}
figcaption{{font-size:7.5pt;color:#52525b;margin-top:4px;line-height:1.3}}
figcaption b{{color:#cc0000}}
/* layouts */
.L-zen{{grid-template-columns:1fr 1fr 1fr;grid-template-rows:3.85in 1fr}}
.L-zen figure:first-child{{grid-column:1/4}}
.L-ras{{grid-template-columns:1.3fr 1fr;grid-template-rows:1.25fr 1fr}}
.L-truss{{grid-template-columns:1fr 1fr;grid-template-rows:2.3in 1fr 1fr}}
.L-truss figure:first-child{{grid-column:1/3}}
.L-desk{{grid-template-columns:1.45fr 1fr;grid-template-rows:1fr 1fr}}
.L-desk figure:nth-child(1){{grid-column:1;grid-row:1}}
.L-desk figure:nth-child(2){{grid-column:2;grid-row:1/3}}
.L-desk figure:nth-child(3){{grid-column:1;grid-row:2}}
/* cover */
.cover{{display:grid;grid-template-columns:1fr;grid-template-rows:auto 1fr;gap:.3in .45in}}
.cover h1{{font-size:46pt;margin-top:.25in}}
.cover .role{{font-size:15pt;font-weight:700;margin:10px 0 4px}}
.cover .school{{font-size:11pt;color:#52525b;font-weight:600}}
.cover .bio{{font-size:10.5pt;line-height:1.5;margin-top:16px;max-width:7.6in}}
.contact{{margin-top:16px;display:grid;grid-template-columns:auto 1fr;gap:4px 14px;font-size:9.5pt}}
.contact dt{{color:#71717a;font-weight:600}}
.contact dd a{{font-weight:600}}
.photo{{width:2.9in;height:2.9in;border-radius:50%;border:6px solid #cc0000;object-fit:cover;margin-top:.2in;justify-self:end}}
.index{{grid-column:1/-1;display:grid;grid-template-columns:repeat(4,1fr);gap:.16in;align-self:end}}
.index a{{color:inherit;display:block}}
.index img{{width:100%;height:1.35in;object-fit:cover;border-radius:8px;border:1px solid #e4e4e7}}
.index b{{display:block;font-size:10pt;margin-top:5px;color:#cc0000}}
.index span{{font-size:8pt;color:#52525b;line-height:1.3;display:block}}
.index i{{font-style:normal;font-size:8pt;color:#71717a;font-weight:600}}
.more-note{{grid-column:1/-1;font-size:8.5pt;color:#52525b;margin-top:-6px}}
/* more projects */
.more h1{{font-size:24pt}}
.more .lead{{font-size:10pt;color:#52525b;margin:4px 0 14px}}
.cols{{display:grid;grid-template-columns:1fr 1fr 1fr;gap:.25in;height:6.35in}}
.col{{display:flex;flex-direction:column;min-height:0;border:1px solid #f3c4c4;border-radius:10px;padding:10px}}
.col .imgs{{display:grid;grid-template-columns:1fr 1fr;gap:6px;height:2.9in}}
.col .imgs.one{{grid-template-columns:1fr}}
.col .imgs.stack{{grid-template-columns:1fr;grid-template-rows:1fr 1fr}}
.col .imgs img{{width:100%;height:100%;object-fit:cover;border-radius:6px;border:1px solid #e4e4e7;min-height:0}}
.col .imgs img.fit{{object-fit:contain;background:#fff}}
.col h3{{font-size:13pt;font-weight:800;color:#cc0000;margin-top:10px;line-height:1.1}}
.col .ey{{font-size:7.5pt;font-weight:600;color:#71717a;margin:3px 0 6px}}
.col p{{font-size:8.6pt;line-height:1.42}}
.col .k{{margin-top:8px;font-size:8.6pt}}
.col .k b{{color:#cc0000}}
.col .go{{margin-top:auto;padding-top:8px;font-size:8pt;font-weight:600}}
"""

TRACE_SVG = open("/home/claude/swivel/trace.svg").read()
TRACE_CAD = "file:///mnt/user-data/uploads/8b7dca03-image.png"

cover = f"""
<section class="page cover">
  <div>
    <h1>Jaden Murchison</h1>
    <p class="role">Mechanical Engineering · Robotics</p>
    <p class="school">Boston University · B.S. Mechanical Engineering, Robotics concentration · Expected May 2028</p>
    <p class="bio">I build projects that cross disciplines: designing the part in CAD, fabricating it, wiring the circuit,
    and writing the code that makes it move. This portfolio covers four main projects, three more projects, and my lab
    reports and writing. Every project links to its full page with videos, documents and code.</p>
    <p class="looking"><b>Looking for:</b> a summer 2027 mechanical engineering internship in mechanical and product design,
    manufacturing and process engineering, building systems (HVAC and MEP), aerospace and defense, or robotics and automation.</p>
    <dl class="contact">
      <dt>Email</dt><dd><a href="mailto:jaden.murchison7@gmail.com">jaden.murchison7@gmail.com</a></dd>
      <dt>Website</dt><dd><a href="{SITE}/">jadenmurchison.github.io</a></dd>
      <dt>LinkedIn</dt><dd><a href="https://www.linkedin.com/in/jaden-murchison">linkedin.com/in/jaden-murchison</a></dd>
      <dt>GitHub</dt><dd><a href="https://github.com/jadenmurchison">github.com/jadenmurchison</a></dd>
    </dl>
  </div>
  <div class="index">
    <a href="#p2"><img src="{IMG}zen-garden.jpg"><i>Page 2</i><b>Robotic Zen Garden</b><span>Magnet arm that draws in sand · ESP32-S3, steppers</span></a>
    <a href="#p3"><img src="{IMG}rasticrane-setup.jpg"><i>Page 3</i><b>RASTICrane</b><span>Vision-guided stamping arm · IK, AprilTags</span></a>
    <a href="#p4"><img src="{IMG}truss-physical.jpg"><i>Page 4</i><b>Truss Solver</b><span>MATLAB analysis checked by load test</span></a>
    <a href="#p5"><img src="{IMG}deskinator.png"><i>Page 5</i><b>The Deskinator</b><span>Autonomous desk-cleaning robot · Arduino</span></a>
  </div>
  <p class="more-note">Page 6: Trammel of Archimedes (Swivel Arm Toy), with CAD and motion study · Page 7: Rocket nozzle test and Room Temperature Monitor · Page 8: Lab reports and writing.</p>
  <footer><span>Jaden Murchison · Engineering Portfolio</span><a href="{SITE}/">jadenmurchison.github.io</a><span>1</span></footer>
</section>"""

zen = project(2, "zen-garden", "ME416 Introduction to Robotics · Team Zen Gardners · Fall 2026",
    "Robotic Zen Garden", "A hidden two-link magnet arm that draws patterns in sand",
    "A tabletop kinetic sculpture with no visible moving parts. Two NEMA 17 steppers drive a two-link arm under a clear "
    "acrylic plate, and a magnet at its tip pulls a steel ball through the sand above. Patterns are sent from a browser "
    "app over Wi-Fi, and an auto mode scales them to the sound in the room.",
    [("3,200", "Microsteps per motor revolution"), ("6 in", "Arm reach from two 3 in links"),
     ("12 in", "Circular housing diameter"), ("8", "Preset drawing patterns")],
    ["<b>Built the full circuit:</b> 12 V supply and LM2596 buck converter, two DRV8825 stepper drivers, ESP32-S3, I2C LCD, LED strip and I2S microphone.",
     "<b>Drew the wiring diagram</b> for the whole build (bottom left). A teammate made the KiCad schematic from it.",
     "<b>Laser cut</b> the clear acrylic plate the sand sits on.",
     "The CAD, housing and control app were my teammates' work."],
    fig(IMG + "zen-garden.jpg", "The finished garden, powered on, with the LED ring lit.")
    + fig(LOC + "wiring-zen-garden.jpg", "<b>My wiring diagram</b> for the ESP32-S3, drivers, LCD, LEDs and mic.", "fit")
    + fig(LOC + "zen-arm.jpg", "Testing with the housing off: the arm and <b>my circuit</b>.")
    + fig(IMG + "zen-garden-exploded.jpg", "Exploded view of the housing (team CAD).", "fit"),
    "L-zen",
    '<p class="next"><b>Iteration:</b> the electronics went through A4988 and L298N drivers and a DevKitC board before the final DRV8825 and SuperMini build ran motors, LEDs, LCD and mic together.</p>')

ras = project(3, "rasticrane", "ME416 Introduction to Robotics · Lab partner project · Fall 2026",
    "RASTICrane Stamp Machine", "A vision-guided arm that spells words with rubber stamps",
    "A 3-DOF arm built from 22 laser-cut wood parts and three servos. A phone photo with AprilTags locates the arm, "
    "stamps, ink pad and paper; a homography converts pixels to millimetres, and inverse kinematics turns each target "
    "into joint angles.",
    [("2.85 mm", "Miss distance, J/D letter pair"), ("4.48 mm", "Miss distance, R/C letter pair"),
     ("3.67 mm", "Average systematic offset"), ("22", "Laser-cut parts, 3 servos")],
    ["<b>Split of work:</b> I did the inverse kinematics and the 3D simulator; my lab partner did the homography and the stamp simulation.",
     "<b>Derived the IK</b> by hand and implemented it in Python.",
     "<b>Built and hand-soldered the protoboard</b> and wrote the servo firmware using hardware PWM.",
     "<b>Measured every offset</b>, corrected the servo calibration, and ran the final tests."],
    fig(IMG + "rasticrane-arm.jpg", "The assembled arm, built from the RASTIC lab's kit (a modified MeArm v3.0).", "fit")
    + fig(IMG + "rasticrane-protoboard.jpg", "<b>My hand-soldered protoboard</b>: removable ESP32-S3 and plug-in servo headers.", "fit")
    + fig(IMG + "rasticrane-setup.jpg", "Test setup from above: origin, ink pad, paper and stamp targets.")
    + fig(IMG + "rasticrane-simulation.png", "<b>My 3D simulator</b>; it also drives the real arm live over USB.", "fit"),
    "L-ras",
    nexts=["<b>Press harder:</b> raise torque and slow the stamping move, since prints came out faint.",
           "<b>Better homography:</b> average several setup photos, or capture images during the run.",
           "<b>Next step:</b> drive the real arm to 10 positions from the simulator and report the percent error."])

truss = project(4, "truss-solver", "EK301 Engineering Mechanics · Spring 2026 · Solver rebuilt and extended on my own",
    "Truss Design & MATLAB Solver", "Structural analysis, checked against a truss loaded to failure",
    "The solver predicted the truss would buckle at 80 oz (±25 oz) and flagged members 11 and 13 as critical. The acrylic "
    "truss failed at 70.5 oz, at member 13, inside the model's uncertainty range, earning full marks for the test results.",
    [("70.5 oz", "Measured failure load"), ("80 oz", "Predicted buckling load (±25 oz)"),
     ("13", "Predicted critical member, and where it failed"), ("0.34 oz/$", "Load-to-cost ratio (0.384 predicted)")],
    ["<b>Rewrote the MATLAB solver from scratch</b> on my own after the group lab.",
     "<b>Extended it</b> into a 2D truss and frame analyzer: direct stiffness, combined axial and bending stress, Euler/Johnson buckling, and shear, moment and deformed-shape plots.",
     "<b>Built and load-tested</b> the acrylic truss with my lab group."],
    fig(IMG + "truss-physical.jpg", "The acrylic truss that was loaded to failure.")
    + fig(IMG + "truss-diagram.png", "Solver output: reactions, load, tension and compression, critical members.", "fit")
    + fig(IMG + "truss-deformed-shape.png", "Deformed shape over the original, displacements magnified.", "fit")
    + fig(IMG + "truss-critical-shear-moment.png", "Shear and moment diagrams for the critical member.", "fit")
    + fig(IMG + "truss-critical-deflection-slope.png", "Deflection and slope of the critical member.", "fit"),
    "L-truss",
    nexts=["<b>Use real supports:</b> the truss rested on two table edges over a contact area, not on a pin and a roller at its end joints as the solver models. Proper pin and roller fixtures would match the test to the model."])

desk = project(5, "deskinator", "EK210 Engineering Design · Team of three · Spring 2026",
    "The Deskinator", "An autonomous robot that vacuums a desk in two minutes",
    "A hand wave over an IR sensor starts it. It drives a snake pattern across a 4 × 4 ft desk, ultrasonic sensors keep "
    "it from the edges, and a MOSFET-switched 12 V blower pulls debris into a 3D-printed chamber.",
    [("2 min", "Full cleaning cycle"), ("~90%", "Hand-wave start reliability"),
     ("7 of 10", "Successful cleaning cycles"), ("$105.19", "Final cost, $200 budget")],
    ["<b>Designed and wired the circuit</b> and <b>wrote all the C++</b>: motors, sensors, timing and the snake pattern.",
     "<b>Designed the vacuum system</b>: collection chamber, tray and printed funnel, with filter mesh, bolted to the blower.",
     "<b>Modeled the parts in SolidWorks</b> with drawings for the chamber, tray and 12 V battery holder, and made the full assembly drawing with a bill of materials."],
    fig(IMG + "deskinator.png", "The finished robot.", "fit")
    + fig(IMG + "deskinator-vacuum-system.jpg", "<b>My vacuum system</b>: blower, funnel and pickup tube.")
    + fig(LOC + "wiring-deskinator.jpg", "<b>My wiring sheet</b> for the full circuit.", "fit")
    + fig(IMG + "deskinator-cad-top.jpg", "SolidWorks assembly, top view inside the housing.", "fit")
    + fig(IMG + "deskinator-assembly-drawing.jpg", "<b>My assembly drawing</b> with item balloons and bill of materials.", "fit"),
    "L-desk2",
    nexts=["<b>Drivetrain:</b> drive wheels at the back with one caster, a level chassis, balanced weight and a smaller housing.",
           "<b>Sensing:</b> downward-facing IR sensors for edge detection, wheel encoders, and a printed IR sensor mount.",
           "<b>v2 wiring (proposed):</b> a TB6612FNG driver, two IR sensors, wheel encoders, an MPU-6050 gyro, and pre-cut breadboard wiring instead of jumpers."])

tram = project(6, "swivel-arm", "ME358 Manufacturing Processes · Fall 2026",
    "Trammel of Archimedes (Swivel Arm Toy)", "Machined by hand, then rebuilt in CAD and checked with a motion study",
    "Turning the brass knob drives two T-nuts along a plus-shaped channel, so the knob traces an ellipse. After making the "
    "parts, I rebuilt the toy as a SolidWorks assembly and exported the knob's trace path from a motion study. Its "
    "semi-axes match the hole spacing on my arm drawing, which is what the trammel geometry predicts.",
    [("64.6 × 34.7", "Ellipse semi-axes from the motion study, mm"), ("< 0.01 mm", "Trace path vs. arm-drawing hole spacing"),
     ("≈ 62 × 31.6", "Same distances measured on the real toy, mm"), ("6", "Fabrication processes")],
    ["<b>Made every fabricated part myself</b> on the CNC and manual lathes, mill, laser cutter, injection molder and drill press, with guidance from the TAs, to given dimensions. The T-nuts and screws were ready-made.",
     "<b>Rebuilt the assembly in SolidWorks</b>, ran the motion study and exported the trace path.",
     "<b>Made the drawing set:</b> assembly, exploded view with bill of materials, and a drawing for every part."],
    fig(IMG + "swivel-arm-parts.jpg", "The toy taken apart, each part labeled with its bill-of-materials item number.", "fit")
    + fig(TRACE_CAD, "<b>My SolidWorks assembly</b> with the knob's traced ellipse.", "fit")
    + f'<figure><div class="svgbox">{TRACE_SVG}</div><figcaption>Trace path from the motion study: a = 64.6 mm, b = 34.7 mm.</figcaption></figure>',
    "L-tram",
    '<p class="next">The real-toy numbers were measured edge to edge, not center to center, so they run a few millimetres short of the CAD values.</p>')

more = f"""
<section class="page more">
  <h1>More projects</h1>
  <p class="lead">Propulsion and embedded electronics. Each links to its full page.</p>
  <div class="cols2">
    <div class="col">
      <div class="imgs"><img src="{LOC}nozzle-fire.jpg"><img class="fit" src="{LOC}nozzle-iso.jpg"></div>
      <h3>Rocket Nozzle Test</h3>
      <p class="ey">BU Rocket Propulsion Group · Hybrid Introductory Project · Spring 2026</p>
      <p>Bell nozzle for a hybrid rocket engine, designed from first principles for a 45,000 ft target and taken through CoDR, PDR and CDR to a live test fire (left; right, the team CAD). I derived every nozzle parameter by hand and wrote the Arduino test-stand firmware: load cell, SD logging, solenoid and e-match. Senior members cleared the firmware for the test.</p>
      <p class="k"><b>34.98 N</b> design thrust · <b>274.3 s</b> calculated specific impulse · <b>6.52</b> area ratio</p>
      <p class="nx"><b>What I'd do differently:</b> the test circuit wasn't finished in time, so my firmware never ran and there is no measured thrust. I'd get the stand wired and bench-tested well before test day. Our nozzle was also printed in a different material from the other groups' and partly melted, so I'd check the material against the chamber temperature before printing.</p>
      <a class="go" href="{SITE}/projects/burpg-nozzle/">jadenmurchison.github.io/projects/burpg-nozzle</a>
    </div>
    <div class="col">
      <div class="imgs four"><img src="{IMG}temp-monitor-outside.jpg"><img class="fit" src="{LOC}wiring-temp-monitor.jpg"><img class="fit" src="{IMG}temp-monitor-sketch-enclosure.jpg"><img class="fit" src="{IMG}temp-monitor-cad-battery-holder.jpg"></div>
      <h3>Room Temperature Monitor</h3>
      <p class="ey">EK131 Introduction to Engineering · Spring 2025</p>
      <p>Battery-powered handheld monitor: a TMP36 read by an Arduino Uno, a 16×2 I2C LCD, and a buzzer and red LED alarm outside the set range. I measured the provided ABS enclosure and every component by hand, sketched them in orthographic views (bottom left), and recreated the enclosure in Onshape. I designed and 3D printed the 9 V battery holder (bottom right).</p>
      <p class="k"><b>80–90 °F</b> comfort range · <b>65 mA</b> total draw · <b>9 V</b> battery</p>
      <p class="nx"><b>What I'd do differently:</b> mount the Arduino on its own 3D-printed plate with built-in standoffs, attached to the main plate, instead of loose risers screwed through to the acrylic, for a cleaner, more organized interior.</p>
      <a class="go" href="{SITE}/projects/temp-monitor/">jadenmurchison.github.io/projects/temp-monitor</a>
    </div>
  </div>
  <footer><span>Jaden Murchison · Engineering Portfolio</span><a href="{SITE}/projects/">All projects: jadenmurchison.github.io/projects</a><span>7</span></footer>
</section>"""

R = [
 ("comsol-sphere","comsol-drag.jpg","ME303 Fluid Mechanics · Fall 2026","CFD of Flow Past a Sphere","COMSOL Navier–Stokes model checked against Stokes and potential-flow theory from Re = 0.001 to 1000.","<b>0.447</b> drag coefficient at Re = 1000, matching the experimental curve"),
 ("chiller","chiller-ts.jpg","ME304 Thermodynamics · Fall 2026","Commercial Chiller (HVAC) Analysis","Mapped a campus R-410A chiller to its cycle, chose the sensor set, and modeled heat-exchanger sizing.","<b>COP 4.37 → 5.46</b> when ΔT drops from 10 °F to 5 °F"),
 ("boiling","boiling-run1.jpg","ME304 Thermodynamics · Fall 2026","Properties of Water and the First Law","Energy balance on a boiling pot: latent heat, hot-plate power, and where the energy goes.","<b>20–40%</b> below the textbook latent heat, traced to heat losses"),
 ("water-jet",None,"ME303 Fluid Mechanics · Fall 2026","Force of a Falling Water Jet","Control-volume momentum plus Bernoulli against a scale reading.","<b>85%</b> higher than predicted, traced to systematic error"),
 ("diffusion","diffusion-cuvettes.jpg","ME306 Materials Science · Spring 2026","Diffusion in Agar Gels","Image-based diffusion coefficients fit to Fick's second law in MATLAB, with Arrhenius plots.","<b>9.08 kJ/mol</b> activation energy, 0.50% gel (R² = 0.996)"),
 ("diffraction","diffraction-pattern.jpg","ME306 Materials Science · Spring 2026","Laser Diffraction from a 2D Grating","Used visible-light diffraction as a stand-in for X-ray diffraction.","<b>Square lattice</b> identified from three lasers at two angles"),
 ("ecg-analysis","ecg-overlay-rest.jpg","EK122 Programming for Engineers · Fall 2024","ECG Heart Rate Analysis in MATLAB","Signal-processing pipeline that finds every heartbeat in real ECG data.","<b>75.3 → 97.6 BPM</b> rest to exercise; box breathing 65–82 BPM"),
 ("green-spaces","greenspaces-thumb.jpg","WR152 Writing, Research and Inquiry · Spring 2025","Green Spaces at BU (Research Paper)","Research paper, annotated bibliography and interactive StoryMap on campus green space.","<b>5</b> campus spaces analyzed · <b>14</b> mapped"),
]
cards = ""
for rid, img, course, title, desc, kr in R:
    pic = f'<img src="{IMG}reports/{img}">' if img else '<div class="ph"><b>0.052 → 0.097 N</b><span>predicted → measured</span></div>'
    cards += f'<a class="rcard" href="{SITE}/reports/#{rid}">{pic}<i>{E(course)}</i><h3>{E(title)}</h3><p>{E(desc)}</p><p class="kr">{kr}</p></a>'
reports = f"""
<section class="page more">
  <h1>Lab reports and writing</h1>
  <p class="lead">Analysis work: setting up a model, comparing it with theory or measurement, and explaining the gap. Most were group lab reports.</p>
  <div class="rgrid">{cards}</div>
  <footer><span>Jaden Murchison · Engineering Portfolio</span><a href="{SITE}/reports/">Full summaries: jadenmurchison.github.io/reports</a><span>8</span></footer>
</section>"""

pages = [cover, zen, ras, truss, desk, tram, more, reports]
for i in range(2, 7):
    pages[i - 1] = pages[i - 1].replace('<section class="page project">', f'<section class="page project" id="p{i}">', 1)
doc = f"<!DOCTYPE html><html><head><meta charset='utf-8'><title>Jaden Murchison · Engineering Portfolio</title><style>{CSS}</style></head><body>{''.join(pages)}</body></html>"
open("/home/claude/pdf/portfolio.html", "w").write(doc)

with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome")
    pg = b.new_page()
    pg.goto("file:///home/claude/pdf/portfolio.html", wait_until="networkidle")
    pg.wait_for_timeout(500)
    over = pg.evaluate("""[...document.querySelectorAll('.page')].map((p,i)=>{const t=p.querySelector('.text')||p; const c=p.querySelector('.cols2,.rgrid');
      const bad=[...p.querySelectorAll('.text, .col, .rcard')].filter(e=>e.scrollHeight>e.clientHeight+2).length; return i+1+':'+bad})""")
    print("overflow", over)
    pg.pdf(path="/home/claude/pdf/Jaden_Murchison_Portfolio.pdf", width="11in", height="8.5in",
           print_background=True, prefer_css_page_size=True)
    b.close()
print("ok")
