import type { CreateMode } from "@/lib/types";

export function LogoMark({ small = false }: { small?: boolean }) {
  return (
    <span className={`logo-mark ${small ? "logo-mark-small" : ""}`} aria-hidden="true">
      <svg viewBox="0 0 40 40" fill="none">
        <path d="M10 11.5 20 29l10-17.5" stroke="currentColor" strokeWidth="4.5" strokeLinecap="round" strokeLinejoin="round" />
        <path d="m27.5 8 1.2 3.3L32 12.5l-3.3 1.2L27.5 17l-1.2-3.3L23 12.5l3.3-1.2L27.5 8Z" fill="currentColor" />
      </svg>
    </span>
  );
}

export function ModeArtwork({ mode }: { mode: CreateMode }) {
  if (mode === "series") {
    return (
      <svg className="mode-art" viewBox="0 0 220 112" fill="none" aria-hidden="true">
        <rect x="27" y="16" width="42" height="65" rx="8" fill="white" stroke="currentColor" strokeWidth="2" />
        <rect x="89" y="16" width="42" height="65" rx="8" fill="white" stroke="currentColor" strokeWidth="2" />
        <rect x="151" y="16" width="42" height="65" rx="8" fill="white" stroke="currentColor" strokeWidth="2" />
        <path d="M73 48h12m22 0h12" stroke="currentColor" strokeWidth="2" strokeLinecap="round" />
        <path d="m80 44 5 4-5 4m62-8 5 4-5 4" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
        <path d="M48 91h124" stroke="currentColor" strokeWidth="5" strokeLinecap="round" opacity=".25" />
        <circle cx="48" cy="91" r="5" fill="currentColor" /><circle cx="110" cy="91" r="5" fill="currentColor" /><circle cx="172" cy="91" r="5" fill="currentColor" />
      </svg>
    );
  }
  if (mode === "full") {
    return (
      <svg className="mode-art" viewBox="0 0 220 112" fill="none" aria-hidden="true">
        <rect x="57" y="10" width="106" height="76" rx="9" fill="white" stroke="currentColor" strokeWidth="2" />
        <path d="M57 34h106M57 59h106M85 10v76M135 10v76" stroke="currentColor" strokeWidth="1.5" opacity=".35" />
        <path d="m98 42 25 14-25 14V42Z" fill="currentColor" />
        <path d="M42 96h136" stroke="currentColor" strokeWidth="5" strokeLinecap="round" opacity=".25" />
        <circle cx="42" cy="96" r="5" fill="currentColor" /><circle cx="110" cy="96" r="5" fill="currentColor" /><circle cx="178" cy="96" r="5" fill="currentColor" />
      </svg>
    );
  }
  return (
    <svg className="mode-art" viewBox="0 0 220 112" fill="none" aria-hidden="true">
      <rect x="31" y="13" width="38" height="67" rx="7" fill="white" stroke="currentColor" strokeWidth="2" />
      <rect x="91" y="13" width="38" height="67" rx="7" fill="white" stroke="currentColor" strokeWidth="2" />
      <rect x="151" y="13" width="38" height="67" rx="7" fill="white" stroke="currentColor" strokeWidth="2" />
      <path d="M40 52h20M100 52h20M160 52h20" stroke="currentColor" strokeWidth="3" strokeLinecap="round" opacity=".45" />
      <path d="M50 80c-8 8-8 12 0 12s8-4 0-12ZM110 80c-8 8-8 12 0 12s8-4 0-12ZM170 80c-8 8-8 12 0 12s8-4 0-12Z" fill="currentColor" opacity=".65" />
      <circle cx="110" cy="13" r="5" fill="#ff6b4a" />
    </svg>
  );
}

export function VideoArtwork({ thumbnail, title, className = "" }: { thumbnail?: string; title: string; className?: string }) {
  return (
    <div className={`video-artwork ${className}`}>
      <svg viewBox="0 0 400 500" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
        <defs>
          <linearGradient id={`bg-${title.length}`} x1="0" y1="0" x2="1" y2="1">
            <stop offset="0" stopColor="#282b4b" />
            <stop offset=".52" stopColor="#76517c" />
            <stop offset="1" stopColor="#ef9a78" />
          </linearGradient>
          <radialGradient id={`glow-${title.length}`} cx="50%" cy="35%" r="65%">
            <stop offset="0" stopColor="#ffd5a5" stopOpacity=".65" />
            <stop offset="1" stopColor="#ffd5a5" stopOpacity="0" />
          </radialGradient>
        </defs>
        <rect width="400" height="500" fill={`url(#bg-${title.length})`} />
        <rect width="400" height="500" fill={`url(#glow-${title.length})`} />
        <circle cx="200" cy="155" r="60" fill="#252438" opacity=".85" />
        <path d="M105 500c5-135 42-205 95-205s90 70 95 205" fill="#202033" opacity=".9" />
        <path d="M160 265c10 28 70 28 80 0" stroke="#f5b18e" strokeWidth="4" strokeLinecap="round" opacity=".65" />
        <g fill="white" opacity=".35">
          <circle cx="52" cy="90" r="3" /><circle cx="340" cy="115" r="4" /><circle cx="315" cy="55" r="2" /><circle cx="80" cy="230" r="2" />
        </g>
      </svg>
      {thumbnail ? <img src={thumbnail} alt="" onError={(event) => { event.currentTarget.style.display = "none"; }} /> : null}
      <span className="artwork-shade" />
      <span className="artwork-play" aria-hidden="true"><svg viewBox="0 0 24 24" fill="none"><path d="m9 6 9 6-9 6V6Z" fill="currentColor" /></svg></span>
      <span className="artwork-title">{title}</span>
    </div>
  );
}

export function CaptionPreview({ style }: { style: string }) {
  return (
    <div className={`caption-preview caption-${style}`}>
      <span className="caption-person" />
      <span className="caption-sample">NOSSA <b>RECEITA</b><br />CRESCEU</span>
    </div>
  );
}

export function FramingArtwork({ type }: { type: string }) {
  return (
    <span className={`framing-art framing-${type}`} aria-hidden="true">
      <span className="framing-phone"><i /><b /></span>
      {type === "split" ? <span className="framing-phone second"><i /><b /></span> : null}
      {type === "landscape" ? <span className="framing-wide" /> : null}
    </span>
  );
}
