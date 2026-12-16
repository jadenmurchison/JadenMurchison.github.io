import { useState } from "react";

import { AnimatePresence, motion } from "framer-motion";

import ProjectCard from "@/components/projects/project-card";
import Seo from "@/components/seo";
import { PROJECTS, SKILL_FILTERS, type Skill } from "@/data/projects";
import { siteMetadata } from "@/data/siteMetaData.mjs";
import { asset } from "@/utility/asset";

export default function Projects() {
  const [filter, setFilter] = useState<Skill | null>(null);
  const shown = filter
    ? PROJECTS.filter((p) => p.skills.includes(filter))
    : PROJECTS;
  const chip = (active: boolean) =>
    `rounded-full border px-4 py-2 text-sm font-semibold transition-colors duration-150 ${
      active
        ? "border-accent bg-accent text-background"
        : "border-accent/30 bg-background text-accent hover:bg-accent/10 dark:bg-zinc-800"
    }`;
  return (
    <>
      <Seo
        title="Projects | Jaden Murchison"
        description="Engineering projects by Jaden Murchison: robotics, embedded systems, structural analysis, propulsion and fabrication."
        path="/projects/"
      />
      <section className="mx-auto mb-40 mt-6 w-full gap-20 px-6 sm:mt-12 sm:px-14 md:px-20">
        <div className="mx-auto max-w-7xl">
          <h1 className="text-2xl font-semibold text-foreground md:text-4xl">
            Projects
          </h1>
          <div className="my-2">
            <span className="text-sm text-muted-foreground">
              Robotics, embedded systems, structural analysis and fabrication.
              Open any project for videos, results, documents and code.
            </span>
          </div>
          <div
            className="mt-8 flex flex-wrap gap-3"
            role="group"
            aria-label="Filter projects by skill"
          >
            <button
              type="button"
              aria-pressed={filter === null}
              className={chip(filter === null)}
              onClick={() => setFilter(null)}
            >
              All ({PROJECTS.length})
            </button>
            {SKILL_FILTERS.map((s) => (
              <button
                key={s}
                type="button"
                aria-pressed={filter === s}
                className={chip(filter === s)}
                onClick={() => setFilter(filter === s ? null : s)}
              >
                {s} ({PROJECTS.filter((p) => p.skills.includes(s)).length})
              </button>
            ))}
          </div>
          <motion.div
            layout
            className="mt-8 grid grid-cols-1 gap-x-6 gap-y-10 lg:grid-cols-2"
          >
            <AnimatePresence mode="popLayout">
              {shown.map((p) => (
                <motion.div
                  key={p.slug}
                  layout
                  initial={{ opacity: 0, scale: 0.96 }}
                  animate={{ opacity: 1, scale: 1 }}
                  exit={{ opacity: 0, scale: 0.96 }}
                  transition={{ duration: 0.25 }}
                >
                  <ProjectCard {...p} />
                </motion.div>
              ))}
            </AnimatePresence>
          </motion.div>
          <div className="mx-auto mt-16 max-w-5xl text-center text-foreground md:mt-28">
            <span className="text-xl font-bold md:text-2xl">
              Want the full picture? My resume covers every project and
              organization in one page.
            </span>
            <p className="mt-10 text-base md:text-xl">
              <a
                href={asset(siteMetadata.resume)}
                target="_blank"
                rel="noreferrer"
                className="font-semibold text-accent underline underline-offset-2 hover:text-accent/70"
              >
                Open my resume (PDF)
              </a>
              ,{" "}
              <a
                href={asset(siteMetadata.portfolio)}
                target="_blank"
                rel="noreferrer"
                className="font-semibold text-accent underline underline-offset-2 hover:text-accent/70"
              >
                the PDF portfolio
              </a>{" "}
              or browse the{" "}
              <a
                href={siteMetadata.codeBase}
                target="_blank"
                rel="noreferrer"
                className="font-semibold text-accent underline underline-offset-2 hover:text-accent/70"
              >
                project code on GitHub
              </a>
            </p>
          </div>
        </div>
      </section>
    </>
  );
}
