# Research: MG-1422 part 2

- Decision: transition measures = the six frozen MG-756 seam measures read at each declared boundary bar.
  Rationale: AC names "its transition measures"; the seam report already measures them on realised notes. Alternative
  (new measures) rejected: adds definitions to a frozen family.
- Decision: novelty = the existing `formNoveltyCurve` (Foote 2000 checkerboard kernel, 2 bars per side, register
  S028). Curve index i is the 0-based bar where the new material starts, so 1-based bar b reads i = b - 1.
- Decision: proposal rule = local peak (greater than each neighbouring curve value; the first and last curve points have one neighbour and are compared with it only; a run of equal values within 1e-9 is one peak at its first bar, review fix 2026-12-22), novelty >= 0.25, and
  |b - d| >= 2 for every declared boundary bar d. Rationale: a plain, stated rule; 0.25 is a quarter of the curve's
  range above 0 and is not tuned on any corpus. Alternative (adaptive threshold) rejected: harder to explain and test.
- Decision: play range via `transport::planLoopRegion(song, b, b, around, around - 1)` (MG-501), so bars b - around to
  b + around - 1, clamped; the window's transport can loop it as-is. The excerpt is `analysis::cutBars` of that range
  (tempo, meter and key at the start moved to time 0).
- Decision: the CLI writes the excerpt into an existing folder outside the project, named `boundary-<k>-bar-<b>.mid`,
  refusing an existing file without --overwrite (as `album transition`).
