import AboutHero from "@/components/about-hero";
import ExperienceShowcaseList from "@/components/experience/experience-showcase-list";
import Seo from "@/components/seo";
import { EDUCATION, EXPERIENCE, ORGANIZATIONS } from "@/data/about";

export default function About() {
  return (
    <>
      <Seo
        title="About | Jaden Murchison"
        description="About Jaden Murchison, a mechanical engineering student at Boston University concentrating in robotics: education, experience and organizations."
        path="/about/"
      />
      <AboutHero />
      <ExperienceShowcaseList title="Education" details={EDUCATION} />
      <ExperienceShowcaseList title="Experience" details={EXPERIENCE} />
      <ExperienceShowcaseList title="Organizations" details={ORGANIZATIONS} />
    </>
  );
}
