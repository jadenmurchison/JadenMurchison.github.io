import type { AppProps } from "next/app";
import Head from "next/head";
import { useRouter } from "next/router";

import { ThemeProvider } from "next-themes";
import { AnimatePresence } from "framer-motion";

import MainLayout from "@/layout/main-layout";
// Mouse-follower trail, turned off. Uncomment this import and the
// <CursorTrailCanvas /> line below to bring it back.
// import CursorTrailCanvas from "@/components/cursor-trail-canvas";
import { asset } from "@/utility/asset";
import "@fontsource-variable/montserrat";
import "@/styles/globals.css";

export default function App({ Component, pageProps }: AppProps) {
  const router = useRouter();
  return (
    <>
      <Head>
        <meta name="viewport" content="width=device-width, initial-scale=1" />
        <link rel="icon" href={asset("/favicon.svg")} type="image/svg+xml" />
      </Head>
      <ThemeProvider attribute="class" defaultTheme="light">
        <MainLayout>
          <AnimatePresence mode="wait" initial={false}>
            {/* <CursorTrailCanvas className="pointer-events-none fixed inset-0 -z-10 h-full w-full" /> */}
            <Component key={router.asPath} {...pageProps} />
          </AnimatePresence>
        </MainLayout>
      </ThemeProvider>
    </>
  );
}
