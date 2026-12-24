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
      "QuestBridge Finalist and HSF Scholar. Relevant coursework: Robotics, Fluid Mechanics, Thermodynamics, Mechanics of Materials, CAD, Materials Science, Manufacturing Processes, Electrical Circuits, and Probability & Statistics.",
  },
];

export const EXPERIENCE: ExperienceShowcaseListItemProps[] = [
  {
    title: "Social Service Worker",
    organisation: { name: "Forest View Center" },
    date: "Summers 2025 and 2026",
    location: "Queens, NY",
    description:
      "Kept care documentation accurate and on time at a long-term care center: created care plans for new admissions, updated and wrote 400+ individualized care plans, organized resident files, and routed documents between the social services department, other departments and floor nurses. Scheduled 140+ family care-plan meetings by contacting residents' emergency contacts, answered and redirected social services calls, and conducted BIMS cognitive assessments. Worked directly with residents, helping them with their concerns and connecting them to the right department, served as a staff witness for conversations between staff and residents, and on weekends supported the recreation department by transporting residents and assisting during activities.",
  },
];

export const ORGANIZATIONS: ExperienceShowcaseListItemProps[] = [
  {
    title: "Hybrid Introductory Project",
    organisation: { name: "BU Rocket Propulsion Group" },
    date: "Spring 2026",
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
