import { FileText } from "lucide-react";

import ContactButton from "@/components/contact-form/contact-button";
import { GithubIcon, LinkedinIcon } from "@/components/icons";
import { siteMetadata } from "@/data/siteMetaData.mjs";
import { asset } from "@/utility/asset";

export default function Footer() {
  const [user, domain] = siteMetadata.email.split("@");
  return (
    <footer className="flex w-full flex-col items-center gap-20 bg-transparent px-6 py-8 sm:px-14 md:px-20">
      <div className="mx-auto flex w-full max-w-7xl flex-col gap-8 rounded-2xl bg-accent p-8 text-background sm:p-12 md:gap-12 lg:p-20">
        <div className="text-center">
          <span className="inline-block rounded-full bg-background px-3 py-1 text-xs font-semibold uppercase text-accent md:text-sm lg:text-base">
            Get in touch
          </span>
        </div>
        <a
          href={`mailto:${siteMetadata.email}`}
          className="mb-6 cursor-pointer break-words text-center text-2xl font-bold underline sm:text-4xl lg:text-6xl"
        >
          <span>{user}@</span>
          <br />
          <span>{domain}</span>
        </a>
        <div className="flex justify-center">
          <ContactButton />
        </div>
      </div>
      <div className="flex w-full flex-col items-center justify-between gap-8 text-center md:flex-row md:justify-between lg:mx-auto lg:max-w-7xl">
        <span className="text-foreground">
          ©{new Date().getFullYear()} Jaden Murchison · Boston University
        </span>
        <div className="flex gap-8">
          <a
            href={siteMetadata.github}
            target="_blank"
            rel="noreferrer"
            className="h-6 w-6"
            aria-label="GitHub"
          >
            <GithubIcon className="text-accent transition-colors duration-150 hover:text-accent-foreground" />
          </a>
          <a
            href={siteMetadata.linkedin}
            target="_blank"
            rel="noreferrer"
            className="h-6 w-6"
            aria-label="LinkedIn"
          >
            <LinkedinIcon className="text-accent transition-colors duration-150 hover:text-accent-foreground" />
          </a>
          <a
            href={asset(siteMetadata.resume)}
            target="_blank"
            rel="noreferrer"
            className="h-6 w-6"
            aria-label="Resume"
          >
            <FileText className="h-6 w-6 text-accent transition-colors duration-150 hover:text-accent-foreground" />
          </a>
        </div>
      </div>
    </footer>
  );
}
