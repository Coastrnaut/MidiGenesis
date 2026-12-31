# Tasks: MG-3378 Separate note, pedal-sustained and arrangement durations

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/durations.md

**Feature test regex**: `^(backlog\.mg_3378\.ac01_(playing|hanging|planted)|analysis\.playing_(report|articulation)|core\.inspector_findings|backlog\.cap_0541\.ac01_import_map_names_source_track)$`

**Planted faults** (research.md R5), case `planted` in tests/analysis/playing_report_check.cpp:
- D1 pedal time counted inside note time -> note_beats 6 instead of 4 fails.
- D2 arrangement taken from the last note end -> arrangement_beats 16 instead of 32 fails.
- D3 a summed field (`duration_beats` or any per-track field equal to note+pedal) present -> fails.
- D4 hanging note imported_beats reported as arrangement_beats -> the inspector `durations` case fails.

Offline, read-only, 0 USD; no metric registry rows.

## Phase 1: Foundational

- [x] T001 Add `double noteBeats = 0, noteSeconds = 0, pedalSustainedBeats = 0, pedalSustainedSeconds = 0;` to `PlayingTrack` and `double arrangementBeats = 0, arrangementSeconds = 0;` to `PlayingReport` in include/midigenesis/analysis/playing_report.h (all ">= 0")

## Phase 2: User Story 1 - Playing report (P1)

- [x] T002 [US1] In `measure` (src/analysis/playing_report.cpp:99) collect the pedal-held spans (from `addRest` and the shortened branch) and the sounding spans; sum `beatsAt` and `timeMap.tickToSeconds(to) - tickToSeconds(from)` per span into the new fields; keep every existing share unchanged
- [x] T003 [US1] In `playingReport` (playing_report.cpp:158) set the arrangement values from `range` (end = `song.endTick()` or the scope end)
- [x] T004 [US1] In `playingReportToJson` (playing_report.cpp:172) add `note_beats`, `note_seconds`, `pedal_sustained_beats`, `pedal_sustained_seconds` per track and `arrangement_beats`, `arrangement_seconds` at the top; extend `about` to say they are reported apart
- [x] T005 [US1] In `playingReportText` (playing_report.cpp:220) append per track "notes sound N beats, the pedal holds M more; the arrangement is K beats." after the existing sentence, keeping its prefix (tests/analysis/playing_report_check.cpp:102 and 156 must still pass)
- [x] T006 [P] [US1] Add case `durations` to tests/analysis/playing_report_check.cpp: 8 bars 4/4, piano note 4 beats, pedal 2 more beats, last section ending at beat 32 after the last note; expect note 4, pedal 2, arrangement 32 beats, seconds at 120 bpm, plus a tempo-change fixture for seconds; and case `planted` (D1-D3)

## Phase 3: User Story 2 - Hanging note (P1)

- [x] T007 [US2] In src/shell/inspector.cpp:421 (located case) add `f.extra["durations"]` with `imported_beats`, `repaired_beats`, `pedal_sustained_beats` (from the proposed end until the pedal lifts, at most the song end; 0 when up) and `arrangement_beats`; in the not-located cases (358, 401) add only `arrangement_beats`
- [x] T008 [US2] Add case `durations` to tests/core_standalone/inspector_findings_check.cpp (D4 and the not-located case: note values absent, not zero); regenerate tests/fixtures/inspector_findings/hanging_note.findings.json once with only the added fields and name the change in the commit message

## Phase 4: Registration

- [x] T009 Register `backlog.mg_3378.ac01_playing` (`playing_report_check durations`) and `backlog.mg_3378.ac01_planted` (`playing_report_check planted`) in tests/analysis/CMakeLists.txt after line 10, with `PASS_REGULAR_EXPRESSION "playing_report_check <case>: OK"` TIMEOUT 300; register `backlog.mg_3378.ac01_hanging` (`inspector_findings_check durations`) in tests/inspector_findings.cmake with `PASS_REGULAR_EXPRESSION "inspector_findings_check: OK"`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T001 -> T007 -> T008; T006, T008 -> T009. US1 and US2 can proceed in parallel after T001.

## Implementation Strategy

One slot, about 2-3 hours; no split.

## Phase 5: research's sentences of 2026-12-25 (built 2026-12-31 on feat/night-group-4)

- [ ] T010 [US1] D5 to D8 of FR-008 in case `planted` of tests/analysis/playing_report_check.cpp, each with the value that the
  `pedal_held` rule or a rule inside the scope would give; the pedal before the first note counts 0 in case `durations`.
  Wrong programs they catch: `pedal_held` taken over (D5, D6, D8; D7 gives 2 with it too); only the scope looked at (D7 and a scope that starts in the held
  part); a pedal pressed on the end tick left out; the lift between two notes ignored.
- [ ] T011 [US1] The pedal rule of FR-001 in `measure` (src/analysis/playing_report.cpp).
- [ ] T012 [US1] [US2] The texts: `about` (FR-003), the sentence of the located finding and its golden line, D4 (taken over from
  18c493d78f). They wait for the owner.
- [ ] T013 Golden changes of this phase, named before the gate (old and new values in spec FR-005 and closeout/ledger-group-4.tsv):
  - tests/cli/studio/album_export/r6_studio_analyze_composite.cmake:117 `_pin_legacy` and :118 `_pin_legacy_jazz`, song fixture a
    (`generate --preset techno --seed 7`), test cli.r6_studio_analyze_composite: a version 7 beside the kept version 6. Reason: the
    `about` text of the playing report changes (T012), and `pedal_sustained_beats`/`pedal_sustained_seconds` change where a pedal holds
    nothing (T011). Check from a build: the version 6 `about` text and the version 6 pedal values put back give version 6 exactly,
    with and without `--weights jazz`.
  - tests/fixtures/inspector_findings/hanging_note.findings.json:19-20, song fixture hanging_note, test core.inspector_findings: one
    added line `text` in `durations` (T012). Reason: User Story 2 asks for the sentence.
  Generated lists to renew: none (no command, option or schema name changes). List rows of part 1 as a whole: closeout/group-4-part-1.md.

T010, T011 and T013 are in the code; no gate has run them yet, and they stay open until an outside reader has read them. The texts of T012
are in the code too and wait for the owner.

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log and test-2.log green. T013: the version 7 values are aebcf255c07e... and b788e1ece82a... (--weights jazz). Differing
fields against version 6: only `about` of the playing report. Fixture a has no pedal, so its pedal values are 0 before and after; with the
version 6 text put back both reports give the version 6 pins (v6-from-v7.py in the log folder).
