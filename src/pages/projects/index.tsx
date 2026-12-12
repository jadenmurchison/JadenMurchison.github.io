import ProjectCard from "@/components/projects/project-card";
import Seo from "@/components/seo";
import { PROJECTS } from "@/data/projects";
import { siteMetadata } from "@/data/siteMetaData.mjs";
import { asset } from "@/utility/asset";

export default function Projects() {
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
          <div className="mt-8 grid grid-cols-1 gap-x-6 gap-y-10 lg:grid-cols-2">
            {PROJECTS.map((p) => (
              <ProjectCard key={p.slug} {...p} />
            ))}
          </div>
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
