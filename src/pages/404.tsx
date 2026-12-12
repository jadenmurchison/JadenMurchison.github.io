import { useEffect } from "react";

import { PROJECTS } from "@/data/projects";
import { asset } from "@/utility/asset";

// Old portfolio links looked like /projects/zen-garden.html and /index.html.
// Send those to their new addresses instead of showing a 404.
function oldLinkTarget(path: string): string | null {
  const project = path.match(/\/projects\/([a-z0-9-]+)\.html$/);
  if (project && PROJECTS.some((p) => p.slug === project[1])) {
    return asset(`/projects/${project[1]}/`);
  }
  if (/\/index\.html$/.test(path)) return asset("/");
  return null;
}

export default function PageNotFound() {
  useEffect(() => {
    const target = oldLinkTarget(window.location.pathname);
    if (target) window.location.replace(target);
  }, []);

  return (
    <div className="flex min-h-[700px] items-center justify-center md:max-h-[600px]">
      <div className="-mt-40 flex items-center gap-4 py-8 text-2xl font-bold text-accent md:text-5xl">
        <h1>404</h1>
        <span>:</span>
        <span>Page not found</span>
      </div>
    </div>
  );
}
