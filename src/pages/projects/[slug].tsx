import Link from "next/link";
import type { GetStaticPaths, GetStaticProps } from "next";

import { AnimatePresence, motion } from "framer-motion";
import { FiArrowLeft, FiArrowRight } from "react-icons/fi";

import FadeUp from "@/animation/fade-up";
import Seo from "@/components/seo";
import { PROJECTS } from "@/data/projects";
import pages from "@/data/project-pages.json";
import { prefixHtml } from "@/utility/asset";

type Section = { title: string; html: string };
type ProjectPage = {
  slug: string;
  title: string;
  eyebrow: string;
  intro: string;
  tags: string[];
  description: string;
  hero: string;
  sections: Section[];
};

// Every project page follows the same order: results, my role and the goal
// first; the project-specific sections next; reflection, documents, code and
// links last.
const SECTION_HEAD = ["Key results", "My contribution", "Goal"];
const SECTION_TAIL = [
  "What I'd do differently",
  "Documents",
  "Simulator and documents",
  "Code",
  "Links",
];

interface Props {
  page: ProjectPage;
  prev: { slug: string; name: string } | null;
  next: { slug: string; name: string } | null;
}

export default function ProjectDetail({ page, prev, next }: Props) {
  const image = PROJECTS.find((p) => p.slug === page.slug)?.images[0];
  return (
    <>
      <Seo
        title={`${page.title} | Jaden Murchison`}
        description={page.description || page.intro}
        path={`/projects/${page.slug}/`}
        image={image}
      />
      <article className="mx-auto mb-32 mt-6 w-full px-6 sm:mt-12 sm:px-14 md:px-20">
        <div className="mx-auto max-w-4xl">
          <Link
            href="/projects/"
            className="group inline-flex items-center gap-2 text-sm font-semibold text-accent"
          >
            <FiArrowLeft className="transition-transform group-hover:-translate-x-1" />
            All projects
          </Link>
          <AnimatePresence>
            <FadeUp key={`${page.slug}-head`} duration={0.6}>
              <p className="mt-8 text-xs font-semibold uppercase tracking-wider text-muted-foreground sm:text-sm">
                {page.eyebrow}
              </p>
              <h1 className="mt-3 bg-accent bg-clip-text py-1 text-4xl font-bold text-transparent sm:text-5xl md:text-6xl">
                {page.title}
              </h1>
            </FadeUp>
            <FadeUp key={`${page.slug}-intro`} duration={0.6} delay={0.15}>
              <p className="mt-6 max-w-3xl text-base font-medium text-zinc-900 dark:text-zinc-300 md:text-lg">
                {page.intro}
              </p>
              <div className="mt-6 flex flex-wrap gap-2">
                {page.tags.map((t) => (
                  <span
                    key={t}
                    className="rounded-lg border border-accent/20 bg-white px-3 py-1.5 text-sm font-medium text-accent-foreground shadow-sm dark:bg-zinc-800"
                  >
                    {t}
                  </span>
                ))}
              </div>
            </FadeUp>
          </AnimatePresence>
          {page.hero && (
            <motion.div
              initial={{ opacity: 0, y: 40 }}
              animate={{ opacity: 1, y: 0 }}
              transition={{ duration: 0.6, delay: 0.3 }}
              className="project-body mt-10"
              dangerouslySetInnerHTML={{ __html: prefixHtml(page.hero) }}
            />
          )}
          {page.sections.map((s) => (
            <motion.section
              key={s.title}
              initial={{ opacity: 0, y: 60 }}
              whileInView={{ opacity: 1, y: 0 }}
              viewport={{ once: true, margin: "-80px" }}
              transition={{ type: "spring", duration: 0.6 }}
              className="mt-16"
            >
              <h2 className="text-2xl font-semibold text-accent sm:text-3xl">
                {s.title}
              </h2>
              <div
                className="project-body"
                dangerouslySetInnerHTML={{ __html: prefixHtml(s.html) }}
              />
            </motion.section>
          ))}
          <nav className="mt-24 flex flex-col justify-between gap-6 border-t border-accent/20 pt-8 sm:flex-row">
            {prev ? (
              <Link
                href={`/projects/${prev.slug}/`}
                className="group flex flex-col gap-1"
              >
                <span className="text-xs text-muted-foreground">Previous</span>
                <span className="flex items-center gap-2 text-lg font-semibold text-accent">
                  <FiArrowLeft className="transition-transform group-hover:-translate-x-1" />
                  {prev.name}
                </span>
              </Link>
            ) : (
              <span />
            )}
            {next && (
              <Link
                href={`/projects/${next.slug}/`}
                className="group flex flex-col gap-1 sm:items-end"
              >
                <span className="text-xs text-muted-foreground">Next</span>
                <span className="flex items-center gap-2 text-lg font-semibold text-accent">
                  {next.name}
                  <FiArrowRight className="transition-transform group-hover:translate-x-1" />
                </span>
              </Link>
            )}
          </nav>
        </div>
      </article>
    </>
  );
}

export const getStaticPaths: GetStaticPaths = async () => ({
  paths: PROJECTS.map((p) => ({ params: { slug: p.slug } })),
  fallback: false,
});

export const getStaticProps: GetStaticProps<Props> = async ({ params }) => {
  const slug = params?.slug as string;
  const raw = (pages as ProjectPage[]).find((p) => p.slug === slug)!;
  const rank = (title: string) => {
    const h = SECTION_HEAD.indexOf(title);
    if (h !== -1) return h;
    const tl = SECTION_TAIL.indexOf(title);
    return tl === -1 ? 50 : 100 + tl;
  };
  const page = {
    ...raw,
    sections: raw.sections
      .map((s, i) => ({ s, i }))
      .sort((a, b) => rank(a.s.title) - rank(b.s.title) || a.i - b.i)
      .map(({ s }) => s),
  };
  const i = PROJECTS.findIndex((p) => p.slug === slug);
  const pick = (j: number) =>
    j >= 0 && j < PROJECTS.length
      ? { slug: PROJECTS[j].slug, name: PROJECTS[j].name }
      : null;
  return { props: { page, prev: pick(i - 1), next: pick(i + 1) } };
};
