# Implementation Plan: sep/1 voice separation in the realised-notes cadence checker (MG-890, seam deviation 3)

**Branch**: `spec/mg-890-sep1` (specify..analyze); implementation on a later build-slot branch | **Date**: 2026-12-06 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes/spec.md`

## Summary

The MG-753 cadence checker gains a voice-separation option (none by default, unchanged bytes). With `sep/1` every
overlapping voice track is split into monophonic lines by theory definitions version 2 V7 (a note's line = its pitch
rank among the track's notes sounding at its onset; within a line a note ends at the line's next onset, MG-875 reading
RD-V2-6); the lines take the track's place in the voice order and every reading of both modes (spans, bass, top,
section 11 table) runs on the separated voices under the version 1 definitions. Reports record `voice_separation`,
`separated_tracks` and per-finding `separation`. The seam metrics select `sep/1` and add `cadence_voice_separation`.
The freeze record gains seam deviation 3, recorded with the owner's approval and research's audit citation **before
any code change**, completed with its code map and fixture report hash at the end; the freeze check's deviation count
pin moves to 3 and gains one owner-approval negative case.

**Hard stop**: nothing in this plan's implementation phase may start before the owner approves seam deviation 3 (T001
in tasks.md). This run (specify..analyze) changes no product, test or contract file.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); CMake script mode for the governance check

**Primary Dependencies**: mg_core only (theory, analysis); no Qt, no network, no Python

**Storage**: N/A (reports are JSON in memory; the freeze record is a committed JSON file)

**Testing**: CTest `core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller`
(unchanged, must pass), new `core.r6_theory_cadence_sep1`, `core.r6_seam_metrics`, `governance.r6_seam_contract_frozen`,
then the full Release suite (agent preset, build token)

**Target Platform**: Windows x64, Release Ninja agent preset

**Project Type**: library (Qt-free core) plus governance script

**Performance Goals**: separation is O(n^2) in the worst case per track (rank among sounding notes at each onset);
R6-004 songs have at most a few thousand notes per track; no measurable change to the checker's run time in tests
(each test stays well inside its 300 s timeout)

**Constraints**: default-option reports byte-identical; MG-753 dev fixture results byte-identical; frozen code map
changes only through deviation 3; research conditions 1-5 (spec FR-014..FR-017); held-out guard unchanged (no engine
or compiler source calls the checker)

**Scale/Scope**: 3 source files (checkers_harmony.h/.cpp, metric_seam.cpp), 1 new test program, 1 changed test
program (seam_metrics_check.cpp), the freeze script and its pass expression, the seam contract and freeze record

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only. PASS.
- II Local-first, offline, deterministic core: a pure deterministic step in mg_core; no Qt, I/O or network. PASS.
- III Modular engines: the boundary-aware engines never call the checker; the held-out guard patterns are unchanged and
  no `_cli_allow` or `_engine_allow` line is added. PASS.
- IV Verified MIDI correctness: separation reads ticks and pitches only; micro-fixtures pin the line assignment;
  zero-duration notes ignored as before. PASS.
- V Test-first, evidence-backed: the freeze self-test (T005) and each story's test cases (T008-T009, T013-T014, T016,
  T018) are written before the code they cover (T010-T012, T015, T019). PASS.
- VI Honest, measurable quality, no unsupported claims: reports state which separation ran; nothing is presented as a
  musical judgement beyond the frozen section 11 table; the parameters come from text, not from results (research
  condition 1). PASS.
- VII Provenance, privacy, license: deviation 3 records reason, owner approval, research audit commit and cut-off, E17
  reference. PASS.
- Workflow: owner approval is a real blocker (seam deviation after an engine start, M8); the run parks implement only
  and keeps all other work moving. PASS.

Post-design re-check (after research.md, data-model.md, contracts/): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cadence-sep1.md        # option, line rule, report and finding fields
├── contracts/seam-deviation-3.md    # contract wording change and the deviation 3 entry template
├── checklists/requirements.md
├── checklists/<domain>.md           # /speckit-checklist
└── tasks.md
```

### Source Code (repository root; implementation phase only, after the owner's approval)

```text
include/midigenesis/theory/checkers_harmony.h       # VoiceSeparation option {None, Sep1}; report fields
src/theory/checkers_harmony.cpp                     # sep/1 line assignment, separated voice set, scope, evidence
src/analysis/metric_seam.cpp                        # selects Sep1 (beside the MG-885 V2 guard); cadence_voice_separation
tests/r6/theory/cadence/cadence_sep1_check.cpp      # NEW: core.r6_theory_cadence_sep1 (US1-US3)
tests/core/CMakeLists.txt                           # registers core.r6_theory_cadence_sep1 (same args as the MG-753 trio)
tests/r6/seams/seam_metrics_check.cpp               # seam report field; R6-004 scope census in default mode
tests/r6/seams/seam_contract_frozen.cmake           # count pin 2 -> 3; deviation 3 owner-approval negative case
tests/governance/CMakeLists.txt                     # pass expression self-test count (+1 case)
docs/lab/engineering/rounds/round6/contracts/seam-metrics.md          # wording per contracts/seam-deviation-3.md
docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json # deviation 3
docs/lab/engineering/rounds/round6/contracts/cadence-checker.md       # M10 note: sep/1 option (engineering-owned contract)
```

**Structure Decision**: existing files plus one new test program beside the MG-753 trio. The sep/1 helper lives with the
checker (public in checkers_harmony.h so MG-877 can reuse it; whichever of MG-877 and MG-890 lands second merges onto
one helper, as MG-885 and MG-877 did for `pre/1`).

## Implementation order (binding; see tasks.md)

1. **Gate**: the owner approves seam deviation 3 (unticked task until then). If the approval comes after
   2026-12-07T17:50Z, research first rescans the interval since the audit cut-off (condition 5).
2. Merge main (needs MG-885 recorded: deviation 2 is the chain predecessor; MG-877 if landed).
3. **Deviation 3 commit, before any code**: edit `seam-metrics.md` per contracts/seam-deviation-3.md, append deviation 3
   to the freeze record (old = deviation 2's `new`, new = edited contract sha256, approved_by with the owner's date and
   words, reason and approved_by citing research/paper f78d630db and the ~17:50Z cut-off, e17_reference the Paper v2
   deviation log), and update the freeze script's count pin and negative case in the same commit so
   `governance.r6_seam_contract_frozen` passes on that commit (code unchanged, so deviation 2's code map still applies).
4. Tests first: `cadence_sep1_check.cpp` (fails until the option exists), seam check additions.
5. Code: option, separation, report fields; seam selection.
6. Final commit: deviation 3 gains `code` (nine files) and `fixture_reports_sha256` (printed by `core.r6_seam_metrics`);
   no other field of the entry changes.
7. Full Release ctest after the final `git merge main`; report per test.

## Research conditions (binding, from research/paper f78d630db)

1. `sep/1` and its parameters come from the theory v2 V7 text and the R6-004 plans only (plus the version 1 sections 2
   and 11 and the MG-875 reading RD-V2-6 that apply that text); no parameter is tuned on observed results.
2. No seam, cadence or key-estimate measure and no analyze command runs on boundary-aware output (MG-760, MG-766) of the
   R6-004 songs or on any E17 variant before deviation 3 is recorded. Default-mode runs are allowed.
3. MG-891 condition 5 (no peek) still applies.
4. Deviation 3's `reason` and `approved_by` cite f78d630db and the cut-off.
5. Recording more than a day after the cut-off needs research's rescan first.

## Complexity Tracking

None. The two-step deviation record (approval first, code map last) is required by the M8 ordering and the ledger
acceptance ("recorded with the owner's approval before any implementation commit"); it adds no file.
