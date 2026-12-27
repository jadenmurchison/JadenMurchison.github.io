// Lab reports and writing shown on /reports/ and summarized on the Projects page.
//
// PDF links: each lab report has its `pdf` line commented out until Jaden
// confirms the course allows posting the full report. To publish one, copy the
// PDF into public/docs/ under that name and uncomment its `pdf` line.

export type ReportFigure = {
  src: string;
  alt: string;
  caption: string;
  width: number;
  height: number;
};

export type ReportLink = { label: string; href: string };

export type Report = {
  id: string;
  kind: "lab" | "writing";
  title: string;
  course: string;
  team: string;
  question: string;
  method: string;
  result: string;
  takeaway?: string;
  stats: { value: string; label: string }[];
  figures: ReportFigure[];
  thumb: string;
  summary: string;
  skills: string[];
  pdf?: string;
  links?: ReportLink[];
};

export const REPORTS: Report[] = [
  {
    id: "comsol-sphere",
    kind: "lab",
    title: "CFD of Flow Past a Sphere (COMSOL)",
    course: "ME303 Fluid Mechanics · Fall 2026",
    team: "Two-person lab report",
    question:
      "How well do the classic analytical models for flow past a sphere (Stokes creeping flow and inviscid potential flow) hold up against a full Navier–Stokes solution, from Re = 0.001 to Re = 1000?",
    method:
      "Built a 2D-axisymmetric, steady, laminar COMSOL model of a 2 cm steel sphere in a cylindrical domain, with a uniform inlet, a zero-pressure outlet and a sliding outer wall. Ran four cases: 10,000 cSt silicone oil at Re = 0.001 and 0.01, and water at Re = 100 and 1000. Drag came from integrating the z-stress over the sphere; surface pressure and vorticity were exported and compared with theory.",
    result:
      "In the oil runs the scaled surface pressure from both speeds collapsed onto one cosine-shaped curve, and the drag coefficient ran parallel to Stokes’ law at a constant 1.22× above it. We traced the offset to the outer wall sitting only 12.5 radii away. In water the drag coefficients (1.11 at Re = 100, 0.447 at Re = 1000) were 4.6× and 18.6× the Stokes value and agree with the experimental sphere drag curve: the boundary layer separates and the low-pressure wake adds pressure drag that neither model captures.",
    stats: [
      { value: "4", label: "Simulations from Re = 0.001 to 1000" },
      {
        value: "1.22×",
        label: "Creeping-flow drag over Stokes’ law (wall confinement)",
      },
      {
        value: "0.447",
        label: "Drag coefficient at Re = 1000, matching the experimental curve",
      },
    ],
    figures: [
      {
        src: "/images/reports/comsol-drag.jpg",
        alt: "Log-log plot of drag coefficient against Reynolds number: four COMSOL points against the Stokes law line",
        caption:
          "Drag coefficient vs. Reynolds number: COMSOL runs against Stokes’ law.",
        width: 790,
        height: 448,
      },
      {
        src: "/images/reports/comsol-pressure-water.jpg",
        alt: "Plot of scaled surface pressure around the sphere for the two water runs against potential-flow theory",
        caption:
          "Surface pressure in water against potential-flow theory. The curves part where the boundary layer separates.",
        width: 781,
        height: 448,
      },
    ],
    thumb: "/images/reports/comsol-drag.jpg",
    summary:
      "COMSOL Navier–Stokes model compared with Stokes and potential-flow theory over six decades of Reynolds number.",
    skills: ["COMSOL", "CFD", "Fluid mechanics"],
    // pdf: "/docs/ME303_COMSOL_Flow_Past_a_Sphere.pdf",
  },
  {
    id: "chiller",
    kind: "lab",
    title: "Commercial Chiller (HVAC) System Analysis",
    course: "ME304 Energy and Thermodynamics · Fall 2026",
    team: "Three-person lab report",
    question:
      "How does the Trane CGAM air-cooled chiller that serves BU’s College of Communication work, which sensors would you need to measure its performance, and how does the heat-exchanger temperature difference change its efficiency?",
    method:
      "Inspected the unit on Cummington Mall and matched each component we could see (two parallel scroll compressors, a finned condenser coil with two fans, an electronic expansion valve and an insulated evaporator) to a vapor-compression schematic and T-s diagram for R-410A. Worked out the minimum sensor set to fix every state, then modeled the cycle chilling water from 50 °F to 44 °F against 85 °F outdoor air, with a 10.75 kW compressor, using R-410A property tables.",
    result:
      "With a 10 °F heat-exchanger temperature difference the cycle reached a COP of 4.37 (Carnot limit 8.09) and could chill 7.42 lb/s of water. Cutting it to 5 °F lowered the compressor pressure ratio from 2.58 to 2.21, cut compressor work by 17%, and raised the COP to 5.46 and the water flow to 9.27 lb/s, at the cost of roughly twice the heat-exchanger area. In both cases the real COP stayed at about 55% of the Carnot limit.",
    stats: [
      {
        value: "4.37 → 5.46",
        label:
          "COP when ΔT across the heat exchangers drops from 10 °F to 5 °F",
      },
      {
        value: "3",
        label:
          "Sensors needed: pressure at the compressor inlet, P and T at its outlet, T at the condenser outlet",
      },
      { value: "~55%", label: "Real COP as a share of the Carnot limit" },
    ],
    figures: [
      {
        src: "/images/reports/chiller-schematic.jpg",
        alt: "Hand-drawn schematic of the vapor-compression cycle with compressor, condenser, expansion valve and evaporator",
        caption: "Cycle schematic with the four states.",
        width: 855,
        height: 520,
      },
      {
        src: "/images/reports/chiller-ts.jpg",
        alt: "Hand-drawn T-s diagram of the refrigeration cycle under the vapor dome",
        caption: "T-s diagram of the cycle.",
        width: 895,
        height: 650,
      },
    ],
    thumb: "/images/reports/chiller-ts.jpg",
    summary:
      "Mapped a campus HVAC chiller to its refrigeration cycle, chose the sensor set, and modeled how heat-exchanger sizing changes the COP.",
    skills: ["Thermodynamics", "Refrigeration cycles", "HVAC"],
    // pdf: "/docs/ME304_Commercial_Chiller_Analysis.pdf",
  },
  {
    id: "boiling",
    kind: "lab",
    title: "Properties of Water and the First Law",
    course: "ME304 Energy and Thermodynamics · Fall 2026",
    team: "Four-person lab report",
    question:
      "Can an open pot on a hot plate give a usable estimate of water’s latent heat of vaporization, and where does the energy actually go?",
    method:
      "Boiled two masses of water (557 g and 876 g) at atmospheric pressure, logging temperature twice a second with a type-K thermocouple and a LabQuest 2, and weighing the pot before and after to find the mass evaporated. From the heating curve we found ΔH, the effective hot-plate power, the final quality and the latent heat.",
    result:
      "The measured latent heat came out at 1,367 and 1,807 kJ/kg, 20–40% below the textbook 2,257 kJ/kg, because the method assumes every joule goes into the water while the glass pot and the surrounding air take a large share. The larger trial also reached boiling faster than the smaller one (time ratio 0.85 instead of the expected 1.57), which we traced to the hot plate still being warm from the first trial. Counting the pot’s heat and using only the steady part of each curve brought the two power estimates much closer, at about 405 W and 475 W.",
    stats: [
      {
        value: "1,367–1,807",
        label: "Measured latent heat, kJ/kg (textbook: 2,257)",
      },
      {
        value: "0.85 vs 1.57",
        label: "Measured vs. expected ratio of time to boil",
      },
      { value: "2 Hz", label: "Thermocouple logging rate" },
    ],
    figures: [
      {
        src: "/images/reports/boiling-run1.jpg",
        alt: "Plot of water temperature against time for run 1, rising to a plateau near 100 °C",
        caption: "Run 1: temperature vs. time.",
        width: 1200,
        height: 742,
      },
      {
        src: "/images/reports/boiling-run2.jpg",
        alt: "Plot of water temperature against time for run 2, starting warmer and rising to a plateau near 100 °C",
        caption: "Run 2 started warmer because the hot plate had not cooled.",
        width: 1200,
        height: 742,
      },
    ],
    thumb: "/images/reports/boiling-run1.jpg",
    summary:
      "Energy balance on a boiling pot: latent heat, hot-plate power, and why the simple model underestimates both.",
    skills: ["Thermodynamics", "Data acquisition", "Error analysis"],
    // pdf: "/docs/ME304_Properties_of_Water_First_Law.pdf",
  },
  {
    id: "water-jet",
    kind: "lab",
    title: "Force of a Falling Water Jet",
    course: "ME303 Fluid Mechanics · Fall 2026",
    team: "Four-person lab report",
    question:
      "Does a control-volume momentum balance combined with Bernoulli’s equation predict the force a falling stream of water exerts on a plate?",
    method:
      "Measured the faucet’s inner diameter with calipers, the 0.4275 m drop to a plate resting on a scale, and the mass flow rate by timing water into a bucket. Bernoulli gave the speed at the plate, and the momentum balance gave the predicted force, F = ṁV.",
    result:
      "The model predicted 0.0521 N, but the scale read 0.0966 N, about 85% higher than predicted (put the other way, the prediction fell 46% short of the measurement). Because the reading was consistently high, we treated it as systematic error: water pooling on the plate adds its weight, splashing breaks the assumption that water leaves horizontally, and a short 10 s bucket collection underestimates the flow rate. We proposed a plate with drainage, longer collection times and repeated trials.",
    stats: [
      { value: "0.0521 N", label: "Predicted force" },
      { value: "0.0966 N", label: "Measured force" },
      {
        value: "85%",
        label:
          "Measured force above the prediction, traced to systematic error",
      },
    ],
    figures: [],
    thumb: "",
    summary:
      "Control-volume momentum plus Bernoulli against a scale reading, and what a consistent 85% gap says about the setup.",
    skills: ["Fluid mechanics", "Control volumes", "Error analysis"],
    // pdf: "/docs/ME303_Force_of_a_Water_Jet.pdf",
  },
  {
    id: "diffusion",
    kind: "lab",
    title: "Diffusion in Agar Gels",
    course: "ME306 Materials Science · Spring 2026",
    team: "Three-person lab report",
    question:
      "How do temperature and gel concentration change how fast dye diffuses through agar, and what activation energy does that imply?",
    method:
      "Prepared 0.25% and 0.50% agar gels, held them at 0 °C, 20 °C and 45 °C, placed dye-soaked paper disks on top, and photographed the cuvettes every 5 minutes for 30 minutes from a fixed camera position. MATLAB image processing fit each concentration profile to the error-function solution of Fick’s second law to get the diffusion coefficient D, and Arrhenius plots of ln D against 1/T gave the activation energy.",
    result:
      "D rose with temperature in both gels, and the softer 0.25% gel diffused faster overall, as we predicted. The 0.50% gel gave a clean Arrhenius fit (Eₐ = 9.08 kJ/mol, R² = 0.996), but the 0.25% gel’s fit was poor (R² = 0.78), and its activation energy came out higher than the denser gel’s, the opposite of what we expected. We traced this to the cuvettes being in a different order at each temperature and to inconsistent imaging, and worked through how dye wicking and sinking would bias D.",
    stats: [
      { value: "6", label: "Conditions: 2 gels × 3 temperatures" },
      {
        value: "9.08 kJ/mol",
        label: "Activation energy, 0.50% gel (R² = 0.996)",
      },
      {
        value: "Fick’s 2nd law",
        label: "Fit to each concentration profile in MATLAB",
      },
    ],
    figures: [
      {
        src: "/images/reports/diffusion-cuvettes.jpg",
        alt: "Photo of agar cuvettes with red and blue dye diffusing down from the top",
        caption: "Dye diffusing into the agar cuvettes.",
        width: 472,
        height: 354,
      },
      {
        src: "/images/reports/diffusion-arrhenius-b.jpg",
        alt: "Arrhenius plot of ln D against 1/T for the 0.50% agar gel with a linear fit",
        caption: "Arrhenius plot for the 0.50% gel.",
        width: 697,
        height: 568,
      },
    ],
    thumb: "/images/reports/diffusion-cuvettes.jpg",
    summary:
      "Image-based measurement of diffusion coefficients and activation energy in agar, with an honest look at what went wrong.",
    skills: ["Materials science", "MATLAB", "Curve fitting"],
    // pdf: "/docs/ME306_Diffusion_Lab.pdf",
  },
  {
    id: "diffraction",
    kind: "lab",
    title: "Laser Diffraction from a 2D Grating",
    course: "ME306 Materials Science · Spring 2026",
    team: "Two-person lab report",
    question:
      "Can visible-light diffraction from a grating stand in for X-ray diffraction to identify a lattice’s symmetry and spacing?",
    method:
      "Shone red, green and blue lasers through a 2D diffraction grating onto a screen 27 cm away, at normal incidence and with the grating tilted 30°, and photographed each pattern with a ruler for scale. Measured each spot’s distance from the central beam, converted it to a scattering angle, and plotted sin θ against √(h² + k²) for the low-order peaks.",
    result:
      "The points fell on a straight line through the origin for each laser, and the peaks depended only on √(h² + k²), which identifies a square lattice. The slope of each line equals λ/a, so it gives the lattice constant directly. Tilting the grating split the data into two lines with different slopes, because the tilt shortens the spacing the beam sees along one direction but not the other.",
    stats: [
      { value: "3", label: "Laser colors, each at normal and 30° incidence" },
      {
        value: "Square",
        label: "Lattice symmetry identified from the pattern",
      },
      {
        value: "0.131",
        label: "Fitted slope λ/a, red laser at normal incidence",
      },
    ],
    figures: [
      {
        src: "/images/reports/diffraction-pattern.jpg",
        alt: "Photo of a blue laser diffraction pattern on a screen with each spot labeled by its h,k indices",
        caption: "Blue-laser pattern with each spot indexed.",
        width: 511,
        height: 359,
      },
      {
        src: "/images/reports/diffraction-fit.jpg",
        alt: "Plot of sin theta against the square root of h squared plus k squared for the red laser, with a linear fit",
        caption: "Linear fit for the red laser at normal incidence.",
        width: 1200,
        height: 742,
      },
    ],
    thumb: "/images/reports/diffraction-pattern.jpg",
    summary:
      "Used laser diffraction as a stand-in for X-ray diffraction to identify a grating’s lattice symmetry and spacing.",
    skills: ["Materials science", "Optics", "Data analysis"],
    // pdf: "/docs/Diffraction_Measurement_Lab.pdf",
  },
  {
    id: "ecg-analysis",
    kind: "lab",
    title: "ECG Heart Rate Analysis in MATLAB",
    course: "EK122 Programming for Engineers · Fall 2024",
    team: "Course project",
    question:
      "How do rest, exercise and box breathing change a person’s heart rate and its beat-to-beat variability, measured from a real three-lead ECG recording?",
    method:
      "Wrote a MATLAB pipeline for three roughly five-minute ECG recordings sampled at 200 Hz. We plotted the raw signals and tuned findpeaks with a 0.4 mV threshold so it picked out only the R peaks (the default settings also caught the P and T waves). We then overlaid every heartbeat, aligned on its R peak, to show how regular each condition was, converted the R–R intervals into heart rate, and compared conditions with histograms, box charts and two-sample t-tests.",
    result:
      "Over the same two-minute window, heart rate averaged 75.3 ± 1.6 BPM at rest and 97.6 ± 2.4 BPM after exercise, with no overlap between the two distributions, and the t-test rejected the null hypothesis by a huge margin. Box breathing had a similar average to rest (72.8 BPM) but the widest spread, from 65 to 82 BPM: the beat-to-beat variability the experiment was designed to show. The beat overlays line up almost perfectly at the R wave in every condition, while the T wave and baseline blur more after exercise.",
    stats: [
      { value: "75.3 → 97.6", label: "Mean heart rate, rest → exercise (BPM)" },
      { value: "65–82", label: "Heart rate range during box breathing (BPM)" },
      { value: "200 Hz", label: "ECG sampling rate, three recordings" },
    ],
    figures: [
      {
        src: "/images/reports/ecg-overlay-rest.jpg",
        alt: "Every resting heartbeat overlaid and aligned on its R peak, nearly identical traces",
        caption: "Every resting heartbeat, aligned on the R peak.",
        width: 924,
        height: 730,
      },
      {
        src: "/images/reports/ecg-overlay-exercise.jpg",
        alt: "Every heartbeat after exercise overlaid and aligned on its R peak, with more spread at the T wave",
        caption: "After exercise: the T wave and baseline spread out more.",
        width: 924,
        height: 730,
      },
      {
        src: "/images/reports/ecg-overlay-box.jpg",
        alt: "Every heartbeat during box breathing overlaid and aligned on its R peak",
        caption: "During box breathing.",
        width: 924,
        height: 730,
      },
      {
        src: "/images/reports/ecg-hr-histogram.jpg",
        alt: "Histogram of heart rate at rest, centered near 75 BPM, and after exercise, centered near 97 BPM",
        caption: "Heart rate distributions at rest and after exercise.",
        width: 889,
        height: 737,
      },
    ],
    thumb: "/images/reports/ecg-overlay-rest.jpg",
    summary:
      "MATLAB signal-processing pipeline that finds every heartbeat in real ECG data and compares rest, exercise and box breathing.",
    skills: ["MATLAB", "Signal processing", "Statistics"],
    // pdf: "/docs/EK122_ECG_Analysis.pdf",
  },
  {
    id: "green-spaces",
    kind: "writing",
    title: "Green Spaces in Urban Sustainability at BU",
    course: "WR152 Writing, Research and Inquiry · Spring 2025",
    team: "Individual research paper, annotated bibliography and StoryMap",
    question:
      "What role do green spaces play in sustainability and student well-being on a dense urban campus like Boston University, and what holds them back?",
    method:
      "Reviewed research on urban green space and public health, and BU sources on its own projects. Then examined five campus cases: the Center for Computing & Data Sciences’ eight green roofs, the student-led Warren Towers rooftop garden, BU Beach, BU’s first green roof (2012) at the Center for Student Services, and the acre of green space planned with the new Pardee building. Alongside the paper I made an interactive StoryMap of green spaces on and around campus.",
    result:
      "The paper argues that BU’s green spaces deliver real environmental, social and economic returns, from cooling and stormwater capture to stress relief. It also argues that cost, limited land and competing institutional priorities slow their growth, and that the most visible projects are not always the most accessible to students. It closes with policy and student-driven options for expanding and opening up these spaces.",
    stats: [
      { value: "5", label: "Campus green spaces analyzed in depth" },
      { value: "14", label: "Locations mapped in the StoryMap" },
    ],
    figures: [
      {
        src: "/images/reports/greenspaces-paper-p1.jpg",
        alt: "First page of the research paper on green spaces at Boston University",
        caption: "First page of the research paper.",
        width: 595,
        height: 770,
      },
    ],
    thumb: "/images/reports/greenspaces-thumb.jpg",
    summary:
      "Research paper, annotated bibliography and interactive StoryMap on how BU uses green space, and what limits it.",
    skills: ["Research", "Technical writing", "Sustainability"],
    links: [
      {
        label: "Read the paper (PDF)",
        href: "/docs/WR152_Green_Spaces_Research_Paper.pdf",
      },
      {
        label: "Annotated bibliography (PDF)",
        href: "/docs/WR152_Green_Spaces_Annotated_Bibliography.pdf",
      },
      {
        label: "Explore the StoryMap",
        href: "/writing/greenspaces/index.html",
      },
    ],
  },
];
