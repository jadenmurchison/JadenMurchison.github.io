# Jaden Murchison · Engineering Portfolio

Personal portfolio of Jaden Murchison, mechanical engineering student at Boston University (robotics concentration).

Live site: https://jadenmurchison7-gif.github.io/JadenMurchison.github.io/

## Where things live

| What | Where |
| --- | --- |
| Name, email, links, resume path | `src/data/siteMetaData.mjs` |
| Project cards and home-page showcase | `src/data/projects.ts` |
| Project detail pages (text, videos, figures) | `src/data/project-pages.json` |
| Skills | `src/data/skills.ts` |
| Education, experience, organizations | `src/data/about.ts` |
| Home and About intro text | `src/components/landing-hero.tsx`, `src/components/about-hero.tsx` |
| Profile photo | `public/images/profile.jpg` |
| Images, videos, PDFs, resume, wiring pages | `public/` |
| Project source code (Arduino, MATLAB) | `code/` |
| Colours (light and dark) | `src/styles/globals.css` |

## Run it locally

```bash
pnpm install
pnpm dev        # http://localhost:3000
```

## Deploying

Every push to `main` builds the site with GitHub Actions (`.github/workflows/deploy.yml`) and publishes it to GitHub Pages. In the repo's **Settings → Pages**, the source must be **GitHub Actions**.

## Credits

Design based on [portfolio-v2](https://github.com/BUMBAIYA/portfolio-v2) by Amit Chauhan, shared as open source for anyone to use as a template. Built with Next.js, Tailwind CSS and Framer Motion.
