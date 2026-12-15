import { asset } from "@/utility/asset";

/**
 * MATLAB membrane logo as a single-colour silhouette, so it matches the other
 * skill icons. The PNG's shape is used as a mask and filled with the text colour.
 */
export default function MatlabIcon({ className }: { className?: string }) {
  const url = `url(${asset("/icons/matlab.png")})`;
  return (
    <span
      aria-hidden="true"
      className={`${className ?? ""} inline-block shrink-0 bg-current`}
      style={{
        WebkitMaskImage: url,
        maskImage: url,
        WebkitMaskRepeat: "no-repeat",
        maskRepeat: "no-repeat",
        WebkitMaskPosition: "center",
        maskPosition: "center",
        WebkitMaskSize: "contain",
        maskSize: "contain",
      }}
    />
  );
}
