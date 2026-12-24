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


def project(n, slug, eyebrow, title, sub, outcome, st, role, visuals, layout, extra=""):
    role_html = "".join(f"<li>{r}</li>" for r in role)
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
.next{{margin-top:10px;font-size:8.5pt;line-height:1.4;background:#fdf2f2;border-left:3px solid #cc0000;padding:7px 9px;border-radius:0 6px 6px 0}}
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
.cover{{display:grid;grid-template-columns:1fr 3.1in;grid-template-rows:auto 1fr;gap:.3in .45in}}
.cover h1{{font-size:46pt;margin-top:.25in}}
.cover .role{{font-size:15pt;font-weight:700;margin:10px 0 4px}}
.cover .school{{font-size:11pt;color:#52525b;font-weight:600}}
.cover .bio{{font-size:10.5pt;line-height:1.5;margin-top:16px;max-width:5.6in}}
.contact{{margin-top:16px;display:grid;grid-template-columns:auto 1fr;gap:4px 14px;font-size:9.5pt}}
.contact dt{{color:#71717a;font-weight:600}}
.contact dd a{{font-weight:600}}
.photo{{width:2.9in;height:2.9in;border-radius:50%;border:6px solid #cc0000;object-fit:cover;margin-top:.2in;justify-self:end}}
.index{{grid-column:1/3;display:grid;grid-template-columns:repeat(4,1fr);gap:.16in;align-self:end}}
.index a{{color:inherit;display:block}}
.index img{{width:100%;height:1.35in;object-fit:cover;border-radius:8px;border:1px solid #e4e4e7}}
.index b{{display:block;font-size:10pt;margin-top:5px;color:#cc0000}}
.index span{{font-size:8pt;color:#52525b;line-height:1.3;display:block}}
.index i{{font-style:normal;font-size:8pt;color:#71717a;font-weight:600}}
.more-note{{grid-column:1/3;font-size:8.5pt;color:#52525b;margin-top:-6px}}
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

cover = f"""
<section class="page cover">
  <div>
    <h1>Jaden Murchison</h1>
    <p class="role">Mechanical Engineering · Robotics</p>
    <p class="school">Boston University · B.S. Mechanical Engineering, Robotics concentration · Expected May 2028</p>
    <p class="bio">I build projects that cross disciplines: designing the part in CAD, fabricating it, wiring the circuit,
    and writing the code that makes it move. This portfolio covers four main projects, plus three more on the last page.
    Every project links to its full page with videos, documents and code.</p>
    <dl class="contact">
      <dt>Email</dt><dd><a href="mailto:jaden.murchison7@gmail.com">jaden.murchison7@gmail.com</a></dd>
      <dt>Website</dt><dd><a href="{SITE}/">jadenmurchison.github.io</a></dd>
      <dt>LinkedIn</dt><dd><a href="https://www.linkedin.com/in/jaden-murchison">linkedin.com/in/jaden-murchison</a></dd>
      <dt>GitHub</dt><dd><a href="https://github.com/jadenmurchison">github.com/jadenmurchison</a></dd>
    </dl>
  </div>
  <img class="photo" src="{IMG}profile.jpg" alt="">
  <div class="index">
    <a href="#p2"><img src="{IMG}zen-garden.jpg"><i>Page 2</i><b>Robotic Zen Garden</b><span>Magnet arm that draws in sand · ESP32-S3, steppers</span></a>
    <a href="#p3"><img src="{IMG}rasticrane-setup.jpg"><i>Page 3</i><b>RASTICrane</b><span>Vision-guided stamping arm · IK, AprilTags</span></a>
    <a href="#p4"><img src="{IMG}truss-physical.jpg"><i>Page 4</i><b>Truss Solver</b><span>MATLAB analysis checked by load test</span></a>
    <a href="#p5"><img src="{IMG}deskinator.png"><i>Page 5</i><b>The Deskinator</b><span>Autonomous desk-cleaning robot · Arduino</span></a>
  </div>
  <p class="more-note">Page 6: Rocket nozzle test (BU Rocket Propulsion Group), Room Temperature Monitor, Trammel of Archimedes (Swivel Arm Toy).</p>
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
     "<b>Drew the circuit diagram</b> and pin-level wiring sheet for the whole build (bottom left).",
     "<b>Laser cut</b> the clear acrylic plate the sand sits on."],
    fig(IMG + "zen-garden.jpg", "The finished garden, powered on, with the LED ring lit.")
    + fig(LOC + "wiring-zen-garden.jpg", "<b>My wiring sheet</b> for the ESP32-S3, drivers, LCD, LEDs and mic.", "fit")
    + fig(LOC + "zen-arm.jpg", "Testing with the housing off: the arm and <b>my circuit</b>.")
    + fig(LOC + "zen-sand.jpg", "A spiral pattern being drawn."),
    "L-zen",
    '<p class="next"><b>Iteration:</b> the electronics went through A4988 and L298N drivers and a DevKitC board before the final DRV8825 and SuperMini build ran motors, LEDs, LCD and mic together.</p>')

ras = project(3, "rasticrane", "ME416 Introduction to Robotics · Lab partner project · Fall 2026",
    "RASTICrane Stamp Machine", "A vision-guided arm that spells words with rubber stamps",
    "A 3-DOF arm built from 22 laser-cut wood parts and three servos. A single phone photo with AprilTags locates the arm, "
    "stamps, ink pad and paper; a homography converts pixels to millimetres, and inverse kinematics turns each target "
    "into joint angles. The arm picks each letter, inks it and stamps it within a few millimetres.",
    [("2.85 mm", "Miss distance, J/D letter pair"), ("4.48 mm", "Miss distance, R/C letter pair"),
     ("3.67 mm", "Average systematic offset"), ("22", "Laser-cut parts, 3 servos")],
    ["<b>Derived the inverse kinematics</b> by hand (table XY to base, shoulder and elbow angles) and implemented it in Python.",
     "<b>Built and hand-soldered the protoboard</b> (right) with removable ESP32-S3 headers and plug-in servo headers, and wrote the servo firmware using hardware PWM.",
     "<b>Measured every physical offset</b> and corrected the stored servo calibration in the control code.",
     "<b>Conducted and filmed</b> the final stamping tests."],
    fig(IMG + "rasticrane-arm.jpg", "The assembled arm, built from the RASTIC lab's kit (a modified MeArm v3.0).", "fit")
    + fig(IMG + "rasticrane-protoboard.jpg", "<b>My hand-soldered protoboard</b>: removable ESP32-S3 and plug-in servo headers.", "fit")
    + fig(IMG + "rasticrane-setup.jpg", "Test setup from above: origin, ink pad, paper and stamp targets.")
    + fig(IMG + "rasticrane-simulation.png", "3D simulator with my servo calibration; it also drives the real arm live over USB.", "fit"),
    "L-ras")

truss = project(4, "truss-solver", "EK301 Engineering Mechanics · Spring 2026 · Solver rebuilt and extended on my own",
    "Truss Design & MATLAB Solver", "Structural analysis, checked against a truss loaded to failure",
    "The solver predicted the truss would buckle at 80 oz (±25 oz) and flagged members 11 and 13 as critical. The acrylic "
    "truss failed at 70.5 oz, at member 13, inside the model's uncertainty range.",
    [("70.5 oz", "Measured failure load"), ("80 oz", "Predicted buckling load (±25 oz)"),
     ("13", "Predicted critical member, and where it failed"), ("0.34 oz/$", "Load-to-cost ratio (0.384 predicted)")],
    ["<b>Rewrote the MATLAB solver from scratch</b> on my own after the group lab.",
     "<b>Extended it</b> into a 2D truss and frame analyzer: direct stiffness method, combined axial and bending stress, Euler/Johnson buckling, and automatic shear, moment and deformed-shape plots.",
     "<b>Built and load-tested</b> the acrylic truss with my lab group to check the prediction."],
    fig(IMG + "truss-physical.jpg", "The acrylic truss that was loaded to failure.")
    + fig(IMG + "truss-diagram.png", "Solver output: reactions, load, tension and compression, critical members.", "fit")
    + fig(IMG + "truss-deformed-shape.png", "Deformed shape over the original, displacements magnified.", "fit")
    + fig(IMG + "truss-critical-shear-moment.png", "Shear and moment diagrams for the critical member.", "fit")
    + fig(IMG + "truss-critical-deflection-slope.png", "Deflection and slope of the critical member.", "fit"),
    "L-truss")

desk = project(5, "deskinator", "EK210 Engineering Design · Team of three · Spring 2026",
    "The Deskinator", "An autonomous robot that vacuums a desk in two minutes",
    "A hand wave over an IR sensor starts it. It drives a snake pattern across a 4 × 4 ft desk, two ultrasonic sensors keep "
    "it from the edges, and a MOSFET-switched 12 V blower pulls debris into a 3D-printed chamber.",
    [("2 min", "Full cleaning cycle"), ("~90%", "Hand-wave start reliability"),
     ("7 of 10", "Successful cleaning cycles"), ("$105.19", "Final cost, $200 budget")],
    ["<b>Designed and wired the full circuit</b>: Arduino Uno, L298N driver, IR and ultrasonic sensors, blower switch, LED and buzzer.",
     "<b>Wrote all the C++</b>: motor control, sensor logic, timing and the snake-pattern algorithm.",
     "<b>Designed and built the vacuum system</b>: printed funnel and tube, filter mesh, bolted to the blower.",
     "<b>Modeled and 3D printed</b> the battery holders."],
    fig(IMG + "deskinator.png", "The finished robot.", "fit")
    + fig(IMG + "deskinator-vacuum-system.jpg", "<b>My vacuum system</b>: 75 mm blower, printed funnel and pickup tube.")
    + fig(LOC + "wiring-deskinator.jpg", "<b>My wiring sheet</b> for the full circuit.", "fit"),
    "L-desk",
    '<p class="next"><b>Next time:</b> drive wheels at the back with a centre caster, better weight balance, downward-facing IR sensors for edge detection, and wheel encoders.</p>')

more = f"""
<section class="page more">
  <h1>More projects</h1>
  <p class="lead">Propulsion, embedded electronics and machine-shop fabrication. Each links to its full page.</p>
  <div class="cols">
    <div class="col">
      <div class="imgs stack"><img src="{LOC}nozzle-fire.jpg"><img class="fit" src="{LOC}nozzle-iso.jpg"></div>
      <h3>Rocket Nozzle Test</h3>
      <p class="ey">BU Rocket Propulsion Group · Hybrid Introductory Project · Spring 2026</p>
      <p>Bell nozzle for a hybrid rocket engine, designed from first principles for 45,000 ft. Top: the live test fire. Bottom: the team CAD. I derived every nozzle parameter by hand and wrote the Arduino test-stand firmware: load cell, SD logging, solenoid and e-match. Taken through CoDR, PDR and CDR to a live test fire.</p>
      <p class="k"><b>34.98 N</b> design thrust · <b>274.3 s</b> calculated specific impulse · <b>6.52</b> area ratio</p>
      <a class="go" href="{SITE}/projects/burpg-nozzle/">jadenmurchison.github.io/projects/burpg-nozzle</a>
    </div>
    <div class="col">
      <div class="imgs"><img src="{IMG}temp-monitor-outside.jpg"><img class="fit" src="{LOC}wiring-temp-monitor.jpg"></div>
      <h3>Room Temperature Monitor</h3>
      <p class="ey">EK131 Introduction to Engineering · Spring 2025</p>
      <p>Battery-powered handheld monitor: a TMP36 sensor read by an Arduino Uno, a 16×2 I2C LCD, and a buzzer and red LED alarm outside the set range. Soldered wiring with twist-nut caps, inside a provided ABS enclosure that I measured and recreated in Onshape, plus a 3D-printed battery holder I designed.</p>
      <p class="k"><b>80–90 °F</b> comfort range · <b>65 mA</b> total draw · <b>9 V</b> battery</p>
      <a class="go" href="{SITE}/projects/temp-monitor/">jadenmurchison.github.io/projects/temp-monitor</a>
    </div>
    <div class="col">
      <div class="imgs one"><img class="fit" src="{IMG}swivel-arm.png"></div>
      <h3>Trammel of Archimedes (Swivel Arm Toy)</h3>
      <p class="ey">ME358 Manufacturing Processes · Fall 2026</p>
      <p>A desktop mechanism with five parts I fabricated: the brass knob on CNC and manual lathes, the channel block on a manual mill, the acrylic base and arm on a laser cutter, and the feet on an injection molder. Turning the knob drives two ready-made aluminum T-nuts through a plus-shaped channel, tracing an ellipse.</p>
      <p class="k"><b>6</b> fabrication processes</p>
      <a class="go" href="{SITE}/projects/swivel-arm/">jadenmurchison.github.io/projects/swivel-arm</a>
    </div>
  </div>
  <footer><span>Jaden Murchison · Engineering Portfolio</span><a href="{SITE}/projects/">All projects: jadenmurchison.github.io/projects</a><span>6</span></footer>
</section>"""

pages = [cover, zen, ras, truss, desk, more]
for i in range(2, 6):
    pages[i - 1] = pages[i - 1].replace('<section class="page project">', f'<section class="page project" id="p{i}">', 1)
doc = f"<!DOCTYPE html><html><head><meta charset='utf-8'><title>Jaden Murchison · Engineering Portfolio</title><style>{CSS}</style></head><body>{''.join(pages)}</body></html>"
open("/home/claude/pdf/portfolio.html", "w").write(doc)

with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome")
    pg = b.new_page()
    pg.goto("file:///home/claude/pdf/portfolio.html", wait_until="networkidle")
    pg.wait_for_timeout(500)
    pg.pdf(path="/home/claude/pdf/Jaden_Murchison_Portfolio.pdf", width="11in", height="8.5in",
           print_background=True, prefer_css_page_size=True)
    b.close()
print("ok")
