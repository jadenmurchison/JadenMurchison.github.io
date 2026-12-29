import Link from "next/link";

import { useRef } from "react";

import { motion } from "framer-motion";

import { classNames } from "@/utility/classNames";

export type ProjectShowcaseListItem = {
  index: number;
  title: string;
  href: string;
  tags: string[];
  highlight?: { outcome: string; stat: string; role: string };
  image: {
    LIGHT: string;
    DARK?: string;
  };
};

export interface ProjectShowcaseListProps {
  data: ProjectShowcaseListItem;
  activeProject: number;
  toggleList: (index: number, center?: number) => void; //eslint-disable-line no-unused-vars
}

export default function ProjectShowcaseList(props: ProjectShowcaseListProps) {
  const ref = useRef<HTMLDivElement>(null);
  // Report the top of this row so the preview image can line up with its title.
  const activate = () => {
    const el = ref.current;
    props.toggleList(props.data.index, el ? el.offsetTop : undefined);
  };
  return (
    <motion.div
      ref={ref}
      className={classNames("group flex gap-4 ")}
      onHoverStart={activate}
      onFocus={activate}
    >
      <span
        className={classNames(
          "hidden text-6xl font-semibold transition-colors duration-300 lg:block",
          props.activeProject === props.data.index
            ? "text-accent"
            : "text-accent/70",
        )}
      >
        {props.data.index + 1}.
      </span>
      <span className="text-3xl font-semibold text-accent transition-colors duration-300 sm:text-4xl md:text-5xl lg:hidden">
        {props.data.index + 1}.
      </span>
      <div className="flex flex-col gap-2">
        <Link href={props.data.href} className="relative max-w-max">
          <span
            className={classNames(
              "hidden text-6xl font-semibold transition-colors duration-300 lg:block",
              props.activeProject === props.data.index
                ? "text-accent"
                : "text-accent/70",
            )}
          >
            {props.data.title}
          </span>
          <span className="hover:-underline-offset-1 text-3xl font-semibold text-accent transition-colors duration-300 hover:underline sm:text-4xl md:text-5xl lg:hidden">
            {props.data.title}
          </span>
          <span
            className={classNames(
              "absolute -bottom-1 left-0 hidden h-1 origin-left rounded-lg bg-accent transition-[width] duration-300 group-hover:w-full lg:block",
              props.activeProject === props.data.index ? "w-full" : "w-0",
            )}
          ></span>
        </Link>
        {props.data.highlight && <ShowcaseHighlight h={props.data.highlight} />}
        <p className="max-w-xl text-sm font-semibold text-muted-foreground sm:text-base">
          {props.data.tags.map((tag) => `#${tag} `)}
        </p>
      </div>
    </motion.div>
  );
}

export function ShowcaseHighlight({
  h,
}: {
  h: { outcome: string; stat: string; role: string };
}) {
  return (
    <div className="max-w-xl space-y-1 text-base sm:text-lg">
      <p className="font-medium text-zinc-900 dark:text-zinc-200">
        {h.outcome}
      </p>
      <p className="font-bold text-accent">{h.stat}</p>
      <p className="text-sm font-medium text-zinc-700 dark:text-zinc-400 sm:text-base">
        <span className="font-semibold">My role:</span> {h.role}
      </p>
    </div>
  );
}
