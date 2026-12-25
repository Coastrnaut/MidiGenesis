# Tasks: MG-3482 one part as a named clip with an audition file (part 1 of 2)

**Input**: plan.md, spec.md, data-model.md, contracts/part-clip.md
**Tests**: requested (test-first); driver `tests/core_standalone/mg3482_part_clip_check.cpp`

## Phase 1: Setup

- [X] T001 Register `backlog.mg3482.ac01..ac02` (driver mg3482_part_clip_check) in tests/core/CMakeLists.txt and add sorted CRLF rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T002 Declare PartClipRequest ("leadInSeconds >= 0 (default 1.0), tailSeconds >= 0 (default 1.0)"), PartClip, makePartClip and writePartClip in include/midigenesis/export/part_clip.h

## Phase 2: User Story 1 - named MIDI clip (P1)

**Independent test**: `ctest -R "^backlog\.mg3482\.ac01$"`

- [X] T003 [US1] Write ac01 in tests/core_standalone/mg3482_part_clip_check.cpp: name "Night Drive - bass - chorus", clip notes equal the bass notes starting in bars 3-4 shifted by the chorus start, no keys or verse notes, written .mid reads back with the same notes; unknown part, ambiguous part and unknown section refused with nothing written
- [X] T004 [US1] Implement part and section lookup, the clip composition and the MIDI file in src/export/part_clip.cpp (errors export.part_clip.part, export.part_clip.section)

## Phase 3: User Story 2 - audition file (P1)

**Independent test**: `ctest -R "^backlog\.mg3482\.ac02$"`

- [X] T005 [US2] Write ac02 in tests/core_standalone/mg3482_part_clip_check.cpp: chorus of 4 s at 120 bpm with lead-in 0.5 / tail 1.5 gives exactly 6 s; lead-in 0 / tail 0 gives 4 s; lead-in samples zero; part sound not silent; empty part silent; negative times refused (export.part_clip.bad_time); the written .wav parses with the same frame count
- [X] T006 [US2] Implement the solo render, slice, padding, lead-in and the WAV in src/export/part_clip.cpp

## Phase 4: Polish

- [X] T007 Build mg_core_tests through the token; run `^backlog\.mg3482\.`, the export area and `^governance\.(interface_index|r6_test_honesty)$`; run planted mutants (no shift; lead-in not added); write the split proposal (AC-3, AC-4) in spec.md notes; remove RESUME.md

## Dependencies

T001-T002 first; US1 before US2 (same source file); T007 last. MVP: US1.

## Phase 5: Convergence

- [X] T008 Give the part clip export a product entry point (a `studio`/`midigenesis` CLI command or MCP tool and, with the split, a studio action) that calls `exporter::makePartClip` and `writePartClip` (src/export/part_clip.cpp:27, :108), which nothing in src/ calls today, and a gate test that drives that entry point (clip name and notes, audition length, refusals with nothing written), per FR-001, FR-002, FR-003, FR-004, SC-001, SC-002 (missing). Done: `midigenesis part-clip` (src/cli/main.cpp cmdPartClip), gate test cli.part_clip Passed at c93af93fd8 (C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log); the studio action stays with the split
- [X] T009 Check in the ac01 refusal cases that no file is written (the test checks only the error codes, tests/core_standalone/mg3482_part_clip_check.cpp:112-122), per FR-004 (partial)
- [X] T010 `writePartClip` removes the written .mid when the .wav cannot be written (converge gap 4), so a failed export leaves no file, per FR-004 (2026-12-24, slot-6 at 20c9f38bc0: backlog.mg3482.ac01 puts a folder where the .wav goes and expects export.part_clip.write with no .mid left, passed, group-logs/g5/t5.log; planted-MG-3482-mid-left-behind.patch turned it red, spec-handover/MG-3482-plants-run-2026-12-24/)
