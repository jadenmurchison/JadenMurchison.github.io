import Link from "next/link";

import { motion } from "framer-motion";
import { FiArrowRight, FiExternalLink } from "react-icons/fi";

import Corosel from "@/components/utility/corosel";
import { GithubIcon } from "@/components/icons";
import { type Project } from "@/data/projects";
import { asset } from "@/utility/asset";

export default function ProjectCard(props: Project) {
  return (
    <motion.div
      initial={{ y: 80 }}
      whileInView={{ y: 0 }}
      transition={{
        type: "spring",
        duration: 0.4,
      }}
      className="flex h-full w-full flex-col overflow-hidden rounded-lg border border-accent/20 bg-background shadow-md transition-shadow duration-150 hover:shadow-md hover:shadow-accent/20 dark:bg-zinc-800 dark:hover:shadow-lg"
    >
      <Corosel images={props.images} aspectRatio={1.8} />
      <div className="flex flex-1 flex-col p-3 text-foreground sm:p-4">
        <Link
          href={`/projects/${props.slug}/`}
          className="text-base font-semibold hover:text-accent md:text-lg"
        >
          {props.name}
        </Link>
        <div className="mt-2 flex flex-wrap gap-2">
          {props.tags.map((tag) => (
            <span
              key={tag}
              className="rounded-full bg-accent/10 px-2 py-0.5 text-xs font-medium text-accent"
            >
              {tag}
            </span>
          ))}
        </div>
        <p className="mt-3 flex-1 text-xs md:text-sm">{props.summary}</p>
        <div className="mt-6 flex flex-wrap items-center justify-end gap-x-6 gap-y-3">
          {props.links?.map((l) => {
            const external = l.href.startsWith("http");
            return (
              <a
                key={l.href}
                href={external ? l.href : asset(l.href)}
                target={external ? "_blank" : undefined}
                rel={external ? "noreferrer" : undefined}
                className="flex items-center gap-1 text-xs underline md:text-sm"
              >
                <FiExternalLink className="h-5 w-5" /> {l.label}
              </a>
            );
          })}
          {props.code && (
            <a
              href={props.code}
              target="_blank"
              rel="noreferrer"
              className="flex items-center gap-1 text-xs underline md:text-sm"
            >
              <GithubIcon className="h-5 w-5" /> Code
            </a>
          )}
          <Link
            href={`/projects/${props.slug}/`}
            className="flex items-center gap-1 rounded-full bg-accent px-3 py-1.5 text-xs font-semibold text-background transition-colors hover:bg-accent/80 md:text-sm"
          >
            Read more <FiArrowRight className="h-4 w-4" />
          </Link>
        </div>
      </div>
    </motion.div>
  );
}
