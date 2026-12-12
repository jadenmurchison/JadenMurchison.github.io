import { type ExperienceShowcaseListItemProps } from "@/components/experience/experience-showcase-list-item";

export const EDUCATION: ExperienceShowcaseListItemProps[] = [
  {
    title: "B.S. in Mechanical Engineering, Concentration in Robotics",
    organisation: {
      name: "Boston University",
      href: "https://www.bu.edu/eng/",
    },
    date: "Expected May 2028",
    location: "Boston, MA",
    description:
      "QuestBridge Finalist Scholar and HSF Scholar. Relevant coursework: Robotics, Fluid Mechanics, Thermodynamics, Mechanics of Materials, CAD, Materials Science, Manufacturing Processes, Electrical Circuits, and Probability & Statistics.",
  },
];

export const EXPERIENCE: ExperienceShowcaseListItemProps[] = [
  {
    title: "Social Service Worker",
    organisation: { name: "Forest View Center" },
    date: "Summers 2025 and 2026",
    location: "Queens, NY",
    description:
      "Scheduled 140+ family update meetings and supported care planning for residents. Developed 400+ individualized care plans and conducted BIMS cognitive assessments to monitor resident well-being.",
  },
];

export const ORGANIZATIONS: ExperienceShowcaseListItemProps[] = [
  {
    title: "Hybrid Introductory Project",
    organisation: { name: "BU Rocket Propulsion Group" },
    date: "Jan 2026 - May 2026",
    location: "Boston, MA",
    description:
      "Designed and test-fired a hybrid rocket nozzle through CoDR, PDR, and CDR reviews, and wrote the test stand's load-cell data acquisition code.",
  },
  {
    title: "Member",
    organisation: { name: "BU Engineering Brigades" },
    date: "Sep 2026 - Present",
    location: "Boston, MA",
  },
  {
    title: "Member",
    organisation: { name: "BU National Society of Black Engineers" },
    date: "Sep 2024 - Present",
    location: "Boston, MA",
  },
  {
    title: "Member",
    organisation: { name: "BU Society of Hispanic Professional Engineers" },
    date: "Sep 2024 - Present",
    location: "Boston, MA",
  },
];
