export function classNames(
  ...classes: Array<string | boolean | false | undefined | null>
): string {
  return classes.filter(Boolean).join(" ");
}

/** Active-route check that ignores trailing slashes and matches sub-pages. */
export function isActiveRoute(pathName: string | null, href: string) {
  const strip = (s: string) => s.replace(/\/+$/, "") || "/";
  const p = strip(pathName ?? "/");
  const h = strip(href);
  return h === "/" ? p === "/" : p === h || p.startsWith(`${h}/`);
}
