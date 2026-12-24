import Link from "next/link";

import { AnimatePresence } from "framer-motion";
import { MapPin } from "lucide-react";

import FadeUp from "@/animation/fade-up";
import FadeRight from "@/animation/fade-right";
import heroProfileImg from "@/public/images/profile.jpg";
import Image from "next/image";

export default function AboutHero() {
  return (
    <div className="mx-auto mt-0 flex max-w-7xl flex-col items-center gap-6 px-6 pt-20 text-center sm:px-14 md:mt-20 md:px-20 lg:mt-0 lg:flex-row lg:text-left">
      <div className="w-full sm:w-1/2 md:w-2/3 lg:inline-block lg:h-full lg:w-1/2">
        <AnimatePresence>
          <FadeUp key="hero-image" duration={0.6}>
            <div className="mx-auto aspect-square w-full max-w-[22rem] overflow-hidden rounded-full border-[6px] border-accent shadow-xl shadow-accent/20 xl:max-w-[26rem]">
              <Image
                src={heroProfileImg}
                alt="Jaden Murchison"
                className="h-full w-full object-cover"
                priority
              />
            </div>
          </FadeUp>
        </AnimatePresence>
      </div>
      <div className="sm:1/2 mt-10 w-full lg:w-1/2">
        <AnimatePresence>
          <FadeUp key="title-greeting" duration={0.6}>
            <h1 className="text-6xl font-bold text-accent sm:text-7xl md:text-6xl lg:text-5xl xl:text-7xl">
              Hi, I&apos;m Jaden Murchison
            </h1>
          </FadeUp>
          <FadeUp key="description-1" duration={0.6} delay={0.2}>
            <p className="mt-8 text-base font-medium text-zinc-900 dark:text-zinc-300 sm:text-lg md:text-lg">
              I&apos;m a mechanical engineering student at Boston University
              with a concentration in robotics, a QuestBridge Finalist and an
              HSF Scholar. I like projects that cross disciplines: designing the
              part in CAD, fabricating it, wiring the circuit, and writing the
              code that makes it move.
            </p>
          </FadeUp>
          <FadeUp key="looking-for" duration={0.6} delay={0.3}>
            <div className="mt-8 rounded-lg border border-accent/30 bg-accent/5 p-5">
              <p className="text-sm font-semibold uppercase tracking-wider text-accent">
                What I&apos;m looking for
              </p>
              <p className="mt-2 text-base font-medium text-zinc-900 dark:text-zinc-300 sm:text-lg">
                A summer 2027 mechanical engineering internship in mechanical
                and product design, manufacturing and process engineering,
                building systems (HVAC and MEP), aerospace and defense, or
                robotics and automation: a role where I can design, build and
                test real hardware. Open to relocating anywhere in the U.S.
              </p>
            </div>
          </FadeUp>
          <FadeUp key="description-2" duration={0.6} delay={0.4}>
            <p className="mt-8 text-base font-medium text-zinc-900 dark:text-zinc-300 sm:text-lg md:text-lg">
              Explore my{" "}
              <Link href="/projects/" className="underline underline-offset-4">
                <span className="text-accent">projects</span>
              </Link>
              , from a sand-drawing robotic zen garden and a vision-guided
              stamping arm to a MATLAB truss solver and a test-fired rocket
              nozzle.
            </p>
          </FadeUp>
          <FadeRight
            key="hero-location"
            duration={0.6}
            delay={0.8}
            className="mr-0 mt-8 flex items-center justify-center gap-4 lg:mr-8 lg:justify-end"
          >
            <MapPin className="h-6 w-6 text-accent" />
            <span className="text-lg font-medium text-foreground">
              Boston, MA
            </span>
          </FadeRight>
        </AnimatePresence>
      </div>
    </div>
  );
}
