# MG-532 Noncolor cues - evidence

Worktree agent run, 2026-12-01, on branch commit 34fe5d0a plus the MG-526..534 working tree. Release build and the
Qt-free core preset; no Debug build. The piano-roll module (concurrent MG-530 work) was read, not edited.

Files:
- `red-phase.log`: `core.noncolor_cues` before the fix. The run reported one defect, `timeline.clip: unlocked vs locked (same outline, pattern and text)`: a locked track's clips on the arrangement timeline looked exactly like unlocked ones.
- `test_noncolor_cues.txt`: 5/5. The cue board (one tile per state, every tile of a surface in the same track colour) was painted with the studio's raster painter in the light, dark and high-contrast themes. In each theme, 66 state pairs of the same surface and category still differ in all 5 views: normal, protan, deutan and tritan (Machado 2009, severity 1.0), and greyscale (L*).
  - The smallest differing share was 0.99% of tile pixels in every view. That pair is the lane header's single `L` badge.
  - The threshold is 0.5% (about 10 pixels) at ΔE (or ΔL*) of 10. The first run used 1%; see the spec clarification.
  - A planted identical pair differs in 0% of pixels and fails.
  - The arrangement timeline draws the locked track's clips dashed.
- `ctest-release-targeted.log`: 59/59. Includes `core.noncolor_cues`, `test_noncolor_cues`, `test_timeline_view` and the `core.timeline*` checks.
- `ctest-core-debug.log`: 303/303.
- `ctest-governance-docs-ux.log`: 74/74.
- `build-release.log`, `core-build-debug.log`: 0 warnings.

Fix: `src/timeline/render.cpp` takes the clip and marker outlines from `tl::clipOutline` / `tl::markerOutline` (the catalogue's single source). A clip on a locked lane, or with locked notes, is dashed.

Docs: `docs/round3/ux/noncolor-cues.md` (cue table per surface). Sources S391 (Machado et al. 2009) and S427 (WCAG 1.4.1 Understanding); no new source.

Limitations:
- Simulation, not observation of people with colour-vision deficiencies; a review by such a person is owner-pending.
- The rendered check uses the Windows font folder for glyphs, because the offscreen platform ships no fonts. Without glyphs, text badges would draw nothing.
- "Icons" are text badges and fill patterns; there is no bitmap icon set.
