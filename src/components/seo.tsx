import { NextSeo } from "next-seo";

import { siteMetadata } from "@/data/siteMetaData.mjs";

export interface SeoProps {
  title: string;
  description: string;
  path: string;
  image?: string;
}

export default function Seo({ title, description, path, image }: SeoProps) {
  const url = `${siteMetadata.siteUrl}${path}`;
  const img = `${siteMetadata.siteUrl}${image ?? siteMetadata.image}`;
  return (
    <NextSeo
      title={title}
      description={description}
      canonical={url}
      openGraph={{
        url,
        title,
        description,
        images: [{ url: img, alt: title }],
        siteName: siteMetadata.siteName,
        type: "website",
      }}
      twitter={{ cardType: "summary_large_image" }}
    />
  );
}
