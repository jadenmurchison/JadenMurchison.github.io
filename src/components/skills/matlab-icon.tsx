import { asset } from "@/utility/asset";

/** MATLAB membrane logo, used as a skill icon (full colour). */
export default function MatlabIcon({ className }: { className?: string }) {
  return (
    // eslint-disable-next-line @next/next/no-img-element
    <img
      src={asset("/icons/matlab.png")}
      alt=""
      aria-hidden="true"
      className={`${className ?? ""} object-contain`}
    />
  );
}
