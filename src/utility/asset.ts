const BASE_PATH = process.env.NEXT_PUBLIC_BASE_PATH || "";

/** Prefix a root-relative path ("/images/x.jpg") with the site's base path. */
export function asset(path: string): string {
  if (!path.startsWith("/") || path.startsWith("//")) return path;
  return `${BASE_PATH}${path}`;
}

/** Prefix every root-relative src/href/poster attribute in an HTML string. */
export function prefixHtml(html: string): string {
  return html.replace(
    /\b(src|href|poster)="\/(?!\/)/g,
    (_m, attr) => `${attr}="${BASE_PATH}/`,
  );
}
