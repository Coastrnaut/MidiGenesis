# Implementation Plan: MG-532 Noncolor cues

**Branch**: worktree branch (spec dir `532-mg-532-noncolor-cues`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Divergence**: the piano-roll module (`src/pianoroll`, `include/midigenesis/pianoroll`, `src/gui/pianoroll*`) is
being edited by the concurrent MG-530 agent; this feature calls its public functions (`roll::cuesFor`,
`roll::trackStyle`, `roll::labView`, `paintDrawList`) read-only and edits only the timeline module, the arrange
module and GUI files it owns.

## Summary

1. **Qt-free cue catalogue and audit** (mg_core, module `timeline`): new `include/midigenesis/timeline/cues.h`,
   `src/timeline/cues.cpp`:
   - `enum class CueCategory { Lock, Proposal, Layer }`; `struct CueState { CueCategory category; std::string surface, state; roll::Outline outline; roll::FillPattern pattern; std::string text; }`.
   - `roll::Outline clipOutline(bool locked)` and `roll::Outline markerOutline(bool locked)`: the single source of the
     clip and marker outlines used by `buildTimelineDrawList` (render.cpp calls them).
   - `std::vector<CueState> cueCatalog(const roll::TrackPalette&, roll::Theme)`: roll notes (plain, locked, proposed
     add, proposed remove, locked+selected; active, context, selected) from `roll::cuesFor` and the track pattern;
     lane header (plain, locked, muted, solo) from `tl::laneCues` badges; clip (unlocked, locked); marker (unlocked,
     locked); lane selection (none, selected, active); overlay statuses (stored words).
   - `std::vector<CueDefect> cueDefects(const std::vector<CueState>&)`: same category and surface, equal outline,
     pattern and text.
   - `struct CueBoard { roll::DrawList list; std::vector<CueTile> tiles; }` and `CueBoard cueBoard(states, palette, theme)`:
     one 72x28 tile per state; every tile of a surface uses the same track colour and is drawn with the state's
     outline, pattern and text.
2. **Fix**: `render.cpp` draws clips whose lane is locked or that contain locked notes with `clipOutline(true)` (Dashed,
   stroke = label ink); markers use `markerOutline`.
3. **Tests**:
   - `tests/core_standalone/noncolor_cues_check.cpp` (every preset): catalogue covers 3 categories and all surfaces,
     0 defects; a planted duplicate is detected; render.cpp's locked clip is Dashed and unlocked is None; the board
     has one tile per state.
   - `tests/gui/test_noncolor_cues.cpp`: paint the board offscreen in light, dark and high-contrast themes; for each
     surface, each pair of tiles, each of 5 views (normal, protan, deutan, tritan via `roll::labView`, greyscale = L*),
     at least 0.5% of pixels differ by ΔE (or |ΔL*|) ≥ 10; print the minimum per view; a planted identical pair fails.
     Also: the timeline view of a song with a locked track draws its clips Dashed.
4. **Docs**: `docs/round3/ux/noncolor-cues.md` (cue table per surface, method, minimum measured differences, limits);
   research note; S391/S427 informs MG-532 (no new source needed beyond those registered).

## Technical Context

C++20 /W4 /WX; Qt 6 for the rendered check; no song or workspace writes; no network.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: catalogue, audit and board are mg_core. |
| V Test-first | Planned: the core audit fails on the current clip (no lock cue) before the fix. |
| VI Honest claims | Pass: simulation, not observation; thresholds are design choices. |
| VII Provenance | Pass: S391 (Machado 2009), S427 (WCAG 1.4.1 Understanding). |

Post-design re-check: pass.
