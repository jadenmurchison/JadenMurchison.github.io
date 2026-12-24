import Link from "next/link";

import { motion } from "framer-motion";
import { FiArrowLeft } from "react-icons/fi";

import Seo from "@/components/seo";
import { REPORTS, type Report } from "@/data/reports";
import { asset } from "@/utility/asset";

function ReportSection({ r }: { r: Report }) {
  const links = [...(r.links ?? [])];
  if (r.pdf)
    links.unshift({ label: "Read the full report (PDF)", href: r.pdf });
  return (
    <motion.section
      id={r.id}
      initial={{ opacity: 0, y: 60 }}
      whileInView={{ opacity: 1, y: 0 }}
      viewport={{ once: true, margin: "-80px" }}
      transition={{ type: "spring", duration: 0.6 }}
      className="mt-20 scroll-mt-28"
    >
      <p className="text-xs font-semibold uppercase tracking-wider text-muted-foreground sm:text-sm">
        {r.course} · {r.team}
      </p>
      <h2 className="mt-2 text-2xl font-semibold text-accent sm:text-3xl">
        {r.title}
      </h2>
      <div className="mt-4 flex flex-wrap gap-2">
        {r.skills.map((s) => (
          <span
            key={s}
            className="rounded-lg border border-accent/20 bg-white px-3 py-1 text-xs font-medium text-accent-foreground shadow-sm dark:bg-zinc-800 sm:text-sm"
          >
            {s}
          </span>
        ))}
      </div>
      <div className="project-body">
        <div className="stats">
          {r.stats.map((s) => (
            <div className="stat" key={s.label}>
              <b>{s.value}</b>
              <span>{s.label}</span>
            </div>
          ))}
        </div>
        <p>
          <b>Question.</b> {r.question}
        </p>
        <p>
          <b>What we did.</b> {r.method}
        </p>
        <p>
          <b>What we found.</b> {r.result}
        </p>
        {r.figures.length > 0 && (
          <div
            className={r.figures.length > 1 ? "two" : undefined}
            style={{ alignItems: "start" }}
          >
            {r.figures.map((f) => (
              <figure
                className="fig"
                key={f.src}
                style={
                  r.figures.length === 1
                    ? { maxWidth: 360, marginLeft: "auto", marginRight: "auto" }
                    : undefined
                }
              >
                {/* eslint-disable-next-line @next/next/no-img-element */}
                <img
                  src={asset(f.src)}
                  alt={f.alt}
                  width={f.width}
                  height={f.height}
                  loading="lazy"
                />
                <figcaption>{f.caption}</figcaption>
              </figure>
            ))}
          </div>
        )}
        {links.length > 0 && (
          <p className="flex flex-wrap gap-3">
            {links.map((l) => (
              <a
                key={l.href}
                className="btn"
                href={asset(l.href)}
                target="_blank"
                rel="noreferrer"
              >
                {l.label}
              </a>
            ))}
          </p>
        )}
      </div>
    </motion.section>
  );
}

export default function Reports() {
  const labs = REPORTS.filter((r) => r.kind === "lab");
  const writing = REPORTS.filter((r) => r.kind === "writing");
  return (
    <>
      <Seo
        title="Reports and writing | Jaden Murchison"
        description="Lab reports in fluid mechanics, thermodynamics and materials science, and research writing, by Jaden Murchison."
        path="/reports/"
        image={REPORTS[0].thumb}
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
          <h1 className="mt-8 bg-accent bg-clip-text py-1 text-4xl font-bold text-transparent sm:text-5xl md:text-6xl">
            Reports and writing
          </h1>
          <p className="mt-6 max-w-3xl text-base font-medium text-zinc-900 dark:text-zinc-300 md:text-lg">
            Lab work where the goal was analysis rather than a build: setting up
            a model, comparing it with theory or measurement, and explaining the
            gap. Most were group reports, written with my lab partners.
          </p>
          <nav
            className="mt-8 flex flex-wrap gap-2"
            aria-label="Jump to a report"
          >
            {REPORTS.map((r) => (
              <a
                key={r.id}
                href={`#${r.id}`}
                className="rounded-full border border-accent/30 px-3 py-1.5 text-sm font-semibold text-accent hover:bg-accent/10"
              >
                {r.title}
              </a>
            ))}
          </nav>
          <h2 className="mt-20 border-b border-accent/20 pb-3 text-xl font-bold text-foreground sm:text-2xl">
            Lab reports
          </h2>
          {labs.map((r) => (
            <ReportSection key={r.id} r={r} />
          ))}
          <h2 className="mt-28 border-b border-accent/20 pb-3 text-xl font-bold text-foreground sm:text-2xl">
            Writing
          </h2>
          {writing.map((r) => (
            <ReportSection key={r.id} r={r} />
          ))}
        </div>
      </article>
    </>
  );
}
