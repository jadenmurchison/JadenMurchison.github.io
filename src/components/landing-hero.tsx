import { useEffect, useRef, useState } from "react";

import { AnimatePresence, motion } from "framer-motion";

import FadeUp from "@/animation/fade-up";
import { asset } from "@/utility/asset";
import { siteMetadata } from "@/data/siteMetaData.mjs";

export default function LandingHero() {
  const [scrollY, setScrollY] = useState(0);
  const ref = useRef<HTMLDivElement>(null);

  let progress = 0;
  const { current: elContainer } = ref;

  if (elContainer) {
    progress = Math.min(1, scrollY / elContainer.clientHeight);
  }

  const handleScroll = () => {
    setScrollY(window.scrollY);
  };

  useEffect(() => {
    document.addEventListener("scroll", handleScroll);

    return () => document.removeEventListener("scroll", handleScroll);
  }, []);

  return (
    <motion.section
      animate={{
        transform: `translateY(${progress * 20}vh)`,
      }}
      transition={{ type: "spring", stiffness: 100 }}
      ref={ref}
      className="flex max-h-[1000px] min-h-[calc(100vh-200px)] items-center px-6 sm:px-14 md:h-[calc(100vh-200px)] md:min-h-max md:px-20"
    >
      <div className="w-full">
        <div className="mx-auto max-w-7xl">
          <AnimatePresence>
            <FadeUp key="title-main" duration={0.6}>
              <h1 className="bg-accent bg-clip-text py-2 text-5xl font-bold text-transparent sm:text-6xl md:text-7xl xl:text-8xl">
                Jaden Murchison
              </h1>
              <span className="text-xl font-semibold text-zinc-900 dark:text-zinc-100 md:text-3xl">
                Mechanical Engineering Student · Robotics
              </span>
            </FadeUp>
            <FadeUp key="description" duration={0.6} delay={0.2}>
              <div className="mt-8 max-w-3xl text-base font-semibold text-zinc-900 dark:text-zinc-200 sm:text-base md:text-xl">
                I study mechanical engineering at{" "}
                <span className="font-semibold text-accent">
                  Boston University
                </span>{" "}
                with a concentration in robotics, and I build projects across{" "}
                <span className="font-semibold text-accent">
                  mechanical design
                </span>
                ,{" "}
                <span className="font-semibold text-accent">
                  embedded systems
                </span>{" "}
                and{" "}
                <span className="font-semibold text-accent">
                  structural analysis
                </span>
                , from CAD and fabrication to the circuits and code that make
                them move.
              </div>
            </FadeUp>
            <FadeUp key="buttons" duration={0.6} delay={0.4}>
              <div className="mt-10 flex flex-wrap gap-4">
                <a
                  href={asset(siteMetadata.resume)}
                  target="_blank"
                  rel="noreferrer"
                  className="rounded-full bg-accent px-6 py-3 text-sm font-semibold text-background transition-transform duration-150 hover:scale-[1.05] md:text-base"
                >
                  Resume (PDF)
                </a>
                <a
                  href={asset(siteMetadata.portfolio)}
                  target="_blank"
                  rel="noreferrer"
                  className="rounded-full bg-accent px-6 py-3 text-sm font-semibold text-background transition-transform duration-150 hover:scale-[1.05] md:text-base"
                >
                  Portfolio (PDF)
                </a>
                <a
                  href={siteMetadata.linkedin}
                  target="_blank"
                  rel="noreferrer"
                  className="rounded-full px-6 py-3 text-sm font-semibold text-foreground ring-1 ring-accent/50 backdrop-blur-sm transition-transform duration-150 hover:scale-[1.05] md:text-base"
                >
                  LinkedIn
                </a>
                <a
                  href={`mailto:${siteMetadata.email}`}
                  className="rounded-full px-6 py-3 text-sm font-semibold text-foreground ring-1 ring-accent/50 backdrop-blur-sm transition-transform duration-150 hover:scale-[1.05] md:text-base"
                >
                  Email
                </a>
              </div>
            </FadeUp>
            <FadeUp key="looking-for" duration={0.6} delay={0.5}>
              <p className="mt-8 max-w-3xl text-sm font-medium text-zinc-700 dark:text-zinc-300 sm:text-base">
                <span className="font-semibold text-accent">Looking for:</span>{" "}
                summer 2027 internships in mechanical and product design,
                manufacturing, building systems (HVAC/MEP), aerospace and
                robotics.
              </p>
            </FadeUp>
          </AnimatePresence>
        </div>
      </div>
    </motion.section>
  );
}
