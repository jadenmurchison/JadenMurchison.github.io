import { type ProjectShowcaseListItem } from "@/components/projects/project-showcase-list";
import { siteMetadata } from "@/data/siteMetaData.mjs";

export const SKILL_FILTERS = [
  "Robotics",
  "Embedded systems",
  "Structural analysis",
  "Thermal-fluids",
  "CAD and fabrication",
] as const;
export type Skill = (typeof SKILL_FILTERS)[number];

export type ProjectLink = { label: string; href: string };

export type Project = {
  slug: string;
  name: string;
  short?: string;
  summary: string;
  tags: string[];
  images: string[];
  code?: string;
  links?: ProjectLink[];
  featured?: boolean;
  // One-line highlight shown on the home page for featured projects.
  highlight?: { outcome: string; stat: string; role: string };
  skills: Skill[];
};

const code = (folder: string) => `${siteMetadata.codeBase}/${folder}`;

export const PROJECTS: Project[] = [
  {
    slug: "zen-garden",
    highlight: {
      outcome:
        "A hidden magnet arm under the sand draws patterns sent from a browser app.",
      stat: "8 preset patterns · 3,200 microsteps per motor revolution",
      role: "Built the full circuit and drew the wiring diagram",
    },
    skills: ["Robotics", "Embedded systems", "CAD and fabrication"],
    short: "Zen Garden",
    name: "Robotic Zen Garden",
    summary:
      "Kinetic sculpture where a steel ball draws itself through sand, pulled by a hidden two-link magnet arm. Patterns come from a Wi-Fi browser app, and an auto mode reacts to the sound in the room.",
    tags: ["ESP32-S3", "Steppers", "Wi-Fi GUI"],
    images: [
      "/images/zen-garden.jpg",
      "/images/zen-garden-render-card.jpg",
      "/images/zen-garden-exploded-card.jpg",
      "/images/zen-garden-app.jpg",
    ],
    code: code("zen-garden"),
    links: [
      { label: "Wiring", href: "/projects/zen-garden-wiring.html" },
      {
        label: "Control app",
        href: "https://saps4808.github.io/still-zen-garden-control",
      },
    ],
    featured: true,
  },
  {
    slug: "rasticrane",
    highlight: {
      outcome:
        "A vision-guided arm that picks, inks and stamps letters to spell a word.",
      stat: "Letter miss distances of 2.85–4.48 mm",
      role: "Inverse kinematics, the 3D simulator and the hand-soldered protoboard",
    },
    skills: ["Robotics", "Embedded systems", "CAD and fabrication"],
    short: "RASTICrane",
    name: "RASTICrane + Stamp Machine",
    summary:
      "3-DOF arm built from 22 laser-cut parts that finds its targets with AprilTags and stamps rubber letters using inverse kinematics, landing within about 3 to 6 mm.",
    tags: ["Python", "Computer Vision", "IK"],
    images: [
      "/images/rasticrane-arm.jpg",
      "/images/rasticrane-setup.jpg",
      "/images/rasticrane-protoboard.jpg",
      "/images/rasticrane-simulation.png",
    ],
    code: code("rasticrane"),
    links: [
      { label: "Simulator + live control", href: "/rasticrane-sim.html" },
    ],
    featured: true,
  },
  {
    slug: "truss-solver",
    highlight: {
      outcome:
        "The solver predicted failure at the member that actually broke.",
      stat: "70.5 oz measured vs. 80 oz predicted (±25 oz)",
      role: "Rewrote and extended the MATLAB solver; built and tested the truss",
    },
    skills: ["Structural analysis", "CAD and fabrication"],
    short: "Truss Solver",
    name: "Truss Design & MATLAB Solver",
    summary:
      "Structural analysis tool for trusses and frames, validated by load-testing an acrylic truss: 70.5 oz actual failure load against an 80 oz prediction.",
    tags: ["MATLAB", "Buckling", "Stiffness Method"],
    images: [
      "/images/truss-physical.jpg",
      "/images/truss-diagram.png",
      "/images/truss-deformed-shape.png",
    ],
    code: code("truss-solver"),
    featured: true,
  },
  {
    slug: "burpg-nozzle",
    skills: ["Thermal-fluids", "Embedded systems"],
    short: "Rocket Nozzle",
    name: "BURPG Nozzle Test",
    summary:
      "Hybrid rocket nozzle designed from first principles, with a load-cell test stand, taken through design reviews and test-fired in live propulsion testing.",
    tags: ["Thermodynamics", "Arduino", "SolidWorks"],
    images: [
      "/images/burpg-test-fire.jpg",
      "/images/burpg-nozzle-cad.jpg",
      "/images/burpg-nozzle-fea.jpg",
    ],
    code: code("burpg-nozzle"),
    featured: false,
  },
  {
    slug: "deskinator",
    highlight: {
      outcome: "An autonomous robot that vacuums a desk in two minutes.",
      stat: "7 of 10 full cleaning cycles · $105 of a $200 budget",
      role: "The circuit, all the C++ code, the vacuum system and the drawings",
    },
    skills: ["Robotics", "Embedded systems", "CAD and fabrication"],
    short: "Deskinator",
    name: "The Deskinator",
    summary:
      "Autonomous desk-cleaning robot with ultrasonic edge detection, a touchless IR start, and a MOSFET-switched vacuum blower, built for $105 of a $200 budget.",
    tags: ["Arduino", "3D Printing", "Sensors"],
    images: [
      "/images/deskinator.png",
      "/images/deskinator-vacuum-system.jpg",
      "/images/deskinator-cad-top-card.jpg",
    ],
    code: code("deskinator"),
    links: [
      { label: "Wiring", href: "/projects/deskinator-wiring.html" },
      { label: "v2 wiring", href: "/projects/deskinator-v2-wiring.html" },
    ],
    featured: true,
  },
  {
    slug: "swivel-arm",
    skills: ["CAD and fabrication"],
    name: "Trammel of Archimedes (Swivel Arm Toy)",
    summary:
      "Mechanism with parts I made on CNC and manual lathes, a manual mill, a laser cutter, and an injection molder.",
    tags: ["Machining", "Fabrication", "SolidWorks"],
    images: [
      "/images/swivel-arm.png",
      "/images/swivel-arm-parts-card.jpg",
      "/images/swivel-arm-trace-cad-card.jpg",
      "/images/swivel-arm-sheet2-card.jpg",
    ],
  },
  {
    slug: "temp-monitor",
    skills: ["Embedded systems", "CAD and fabrication"],
    name: "Room Temperature Monitor",
    summary:
      "Battery-powered Arduino monitor that shows the temperature on an LCD and sounds an alarm outside a set range, in an enclosure I measured and recreated in Onshape.",
    tags: ["Arduino", "Onshape"],
    images: [
      "/images/temp-monitor-outside.jpg",
      "/images/temp-monitor-inside.jpg",
      "/images/temp-monitor-cad.jpg",
    ],
    code: code("temp-monitor"),
    links: [{ label: "Wiring", href: "/projects/temp-monitor-wiring.html" }],
  },
];

export const PROJECT_SHOWCASE: ProjectShowcaseListItem[] = PROJECTS.filter(
  (p) => p.featured,
).map((p, index) => ({
  index,
  title: p.short ?? p.name,
  href: `/projects/${p.slug}/`,
  tags: p.tags,
  highlight: p.highlight,
  image: { LIGHT: p.images[0] },
}));
