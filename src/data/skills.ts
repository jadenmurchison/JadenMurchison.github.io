import {
  SiArduino,
  SiCplusplus,
  SiDassaultsystemes,
  SiEspressif,
  SiGithub,
  SiPython,
} from "react-icons/si";
import {
  Box,
  Camera,
  CircuitBoard,
  Cog,
  Cpu,
  Droplets,
  Factory,
  Flame,
  Move3d,
  Printer,
  Triangle,
  Wrench,
  Zap,
} from "lucide-react";
import MatlabIcon from "@/components/skills/matlab-icon";
import { type SkillsShowcaseProps } from "@/components/skills/skills-showcase";

export const SKILLS_DATA: SkillsShowcaseProps["skills"] = [
  {
    sectionName: "Programming",
    skills: [
      { name: "Python", icon: SiPython },
      { name: "C++", icon: SiCplusplus },
      { name: "MATLAB", icon: MatlabIcon },
      { name: "Arduino IDE", icon: SiArduino },
      { name: "ESP32", icon: SiEspressif },
      { name: "Git / GitHub", icon: SiGithub },
    ],
  },
  {
    sectionName: "CAD and design",
    skills: [
      { name: "SolidWorks", icon: SiDassaultsystemes },
      { name: "Onshape", icon: Box },
      { name: "Circuit design", icon: CircuitBoard },
      { name: "EPANET", icon: Droplets },
    ],
  },
  {
    sectionName: "Fabrication",
    skills: [
      { name: "3D printing", icon: Printer },
      { name: "Laser cutting", icon: Zap },
      { name: "CNC and manual machining", icon: Cog },
      { name: "Injection molding", icon: Factory },
      { name: "Soldering", icon: Flame },
      { name: "Hands-on assembly", icon: Wrench },
    ],
  },
  {
    sectionName: "Robotics and analysis",
    skills: [
      { name: "Inverse kinematics", icon: Move3d },
      { name: "Computer vision", icon: Camera },
      { name: "Motor and servo control", icon: Cpu },
      { name: "Structural analysis", icon: Triangle },
    ],
  },
];
