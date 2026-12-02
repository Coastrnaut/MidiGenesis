# Implementation Plan: MG-554 Professional workflow

**Branch**: `worktree-agent-ad2e94b6b074f298b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Journey `professional` (`tests/tools/task_harness/journeys_professional.cpp`) on the MG-552 harness: untimed setup
loads the composer workbench fixture plan (three tracks, lock removed as in MG-552 compare) into a song workspace;
timed steps use the keyboard in the Edit workspace for two layered note edits on two tracks (Ctrl+2, X fit, click a
visible note, Up; Alt+Down, click, Up), each followed by an oracle on the shared revision chain and the tracks
changed; then the AI composer Regions tab (bars, request text, Show scope, Save), the composer workbench comparison
(Generate, select, Compare, Approve; plan-detached refusal handled per the clarification), and File > Export
production MIDI into a folder. Acceptance records: `shared_revision`, `no_inactive_track_change`.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), Python 3.10+
**Primary Dependencies**: MG-552/553 harness; mg_gui (StudioShell, LayeredRollWidget/Editor, RegionInstructionPanel via
WorkspacePanelHost, ComposerWorkbench, MainWindow export action)
**Storage**: temporary song workspace; export folder `out/` in the run folder
**Testing**: smoke (all journeys), `usability.professional_record`
**Target Platform**: Windows x64 Release, offscreen
**Constraints**: offline; no studio code change expected; builds and tests with -j 6 (lead, host memory)

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (test tool only) |
| V Test-first | Pass: the record test fails until the journey exists (red) |
| VI Honest | Pass: plan detachment or refusals reported as they happen; candidate panels gap (MG-511) |
| Studio 2.0 durability / locks | Pass: oracles check one chain on one branch and active-track-only changes |

## Design

- Helpers moved to a shared header `journey_helpers.h` (inline): `findPressableNote(view)`, `diffSongs(a, b)`,
  `storedSong(h)`; MG-552 journeys keep their own copies untouched (no behaviour change).
- Edit oracle per edit: `headBefore` = newest history revision before the edit; after `waitCommitted`: branch name
  unchanged, entries[0] new, entries[1] == headBefore, shown token == committed token; `diffSongs` touches only the
  active track recorded before the keystroke.
- Region request: open the AI composer via View > Composer workbench, click the "Regions" tab, set from/to bar spin
  boxes by typing (select-all then type), type the request, click Show scope, click Save; oracle: saved list grew by
  one, no version added, song unchanged.
- Compare: Workbench tab, Proposals tab, Generate; if refused with `workbench.plan_detached` (manual edits detached
  the plan): `refused_expected` with the studio's reason and no approve; otherwise select, Compare, Approve and check
  one new version on the same chain. Gap step for MG-511 in both cases.
- Export: File > Export production MIDI...; folder dialog pointed at `out/` (documented, not counted), accept button
  clicked; oracle: >= 1 `.mid` file, song and version count unchanged.

## Project Structure

```text
tests/tools/task_harness/journeys_professional.cpp, journey_helpers.h, harness.h (register), main.cpp
tests/usability.cmake (source, smoke list, record test)
docs/round3/evaluation/task-success.md (MG-554 section), docs/round3/research/professional-workflow.md
.autonomy/evidence/MG-554/
```

## Complexity Tracking

None.
