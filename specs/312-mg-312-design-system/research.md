# Research: MG-312 Design system

## R1 Contrast (S388, S389, S395)
- Decision: compute WCAG 2.2 contrast; text 4.5, large 3, UI components and focus 3 (S388, S389); high contrast text 7 and UI 4.5 (contrast themes typically at or above 7:1, S395). Disabled text listed as exempt.
- Alternatives: APCA (not a W3C Recommendation; not used).

## R2 Track palette (S390, S391)
- Decision: original 12-colour palettes per light/dark canvas, found by a greedy max-min search over an sRGB grid maximising the minimum CIELAB distance under normal and Machado-simulated protan/deutan/tritan vision, with ≥3.2:1 contrast to all canvases and minimum chroma; index = stable track ID mod 12. Patterns (solid, diagonal, dots, cross-hatch) and the track number label are mandatory redundancy (S388 1.4.1).
- Result (computed 2026-11-30 by the agent's search, reproduced by the checker): light min ΔE 16.2, dark min ΔE 17.9 across all four views.
- Alternatives: Okabe-Ito 8 colours (only 8; values on the source page are an image); hue wheel (fails dichromat separation).

## R3 Typography and sizes (S394, S388)
- Decision: system UI font family (Segoe UI Variable on Windows 11, no bundled font); ramp caption 12/16, body 14/20, body-strong 14/20 semibold, subtitle 20/28, title 28/36; minimum 12 px; controls 32 px default, 24 px minimum target; 4 px spacing grid.

## R4 Qt integration (S392, S393)
- Decision: map tokens to QPalette roles (Window, WindowText, Base, AlternateBase, Text, Button, ButtonText, Highlight, HighlightedText, PlaceholderText, ToolTipBase, ToolTipText, Link, LinkVisited, BrightText; Accent optional for Qt ≥ 6.6); explicit theme choice with "follow system" where supported.

## R5 Icons
- Decision: original 16 px stroke icons (play, stop, loop, record-free set: save, saving, not-saved, save-failed, offline, draft, accepted, proposal, uncertain, lock, task, alternative) using currentColor so they inherit theme text colours.
