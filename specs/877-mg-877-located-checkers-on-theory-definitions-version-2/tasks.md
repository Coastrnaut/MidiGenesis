# Tasks: Located checkers on theory definitions version 2 (V5-V8, V11, V13)

**Input**: specs/877-mg-877-located-checkers-on-theory-definitions-version-2/ (spec.md, plan.md, research.md,
data-model.md, contracts/checker-v2-api.md, quickstart.md)

**Tests**: requested (test-first). Each story's test task comes before its implementation and must fail first.

**Hold**: this group runs specify..analyze only. Phases 2-4 and 6 (voice part, files outside the seam code map) may be
implemented in a later run; Phase 5 (cadence part, files in the frozen seam code map) waits for an owner-approved seam
deviation entry (FR-008) and T019 stays unticked until it exists.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Confirm definitions version 2 and fixtures-v2 are on main and frozen (docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md, tests/r6/theory/fixtures-v2/), and record the version 2 file sha256 used for `definitions_sha256` in specs/877-mg-877-located-checkers-on-theory-definitions-version-2/research.md
- [ ] T002 Register CTest `core.r6_theory_v2_checkers` (label core, Qt-free) for the new executable tests/r6/theory/v2/v2_checkers_check.cpp in tests/core/CMakeLists.txt, printing `r6_theory_v2_checkers_check: OK (12/12 labels, reference agrees N/N) reference=ran`; pass `--python`/`--reference` only when find_package(Python3) finds one and require `reference=ran` in PASS_REGULAR_EXPRESSION, so a run without Python fails (plan decision 4, MG-742 oracle precedent)

## Phase 2: Foundational (blocks all stories)

- [ ] T003 Add `definitionsVersion` (1|2, default 1), `inputKind` (score default | performed) and `preprocessing` (none | "pre/1") to VoiceCheckOptions in include/midigenesis/theory/checkers.h; rule from data-model.md: "performed and no preprocessing -> validation error naming `preprocessing`"
- [ ] T004 Make findings record the `definitions_sha256` of the selected version (version 1 value unchanged) in src/theory/checkers_voice.cpp
- [ ] T005 Run core.r6_theory_voice_checkers and core.r6_theory_cadence_checker unchanged and confirm byte-identical version 1 output (FR-003, SC-002) before any story work

## Phase 3: User Story 1 - Version 2 voice-leading verdicts (P1)

**Goal**: V5, V6, V7 (`sep/1`), V8 and V11 in the voice checkers behind version 2.
**Independent test**: core.r6_theory_v2_checkers on the 10 voice labels of fixtures-v2.

- [ ] T006 [US1] Write the failing cases in tests/r6/theory/v2/v2_checkers_check.cpp for `lt.tied_into_i`, `sv.prepared_unresolved`, `sv.prepared_resolved` (V5), `vc.crossed_whole`, `vc.crossed_restruck` (V6, `persistence_ticks`), `pf.crossed_pop` (V7, C1-C2, `separation: "sep/1"`, melody pair in its own `melody_pair` section), `hn.lt_retardation`, `hn.seventh_suspended`, `lt.passing_away` (V8), `dp.similar`, `hn.dp_contrary` (V11)
- [ ] T007 [US1] Implement V5 (held or prepared tendency tones, location at the held note's onset) in src/theory/checkers_voice.cpp
- [ ] T008 [US1] Implement V6 (time-based crossing persistence; ends when a voice stops sounding) in src/theory/checkers_voice.cpp
- [ ] T009 [US1] Implement V7 `sep/1` voice separation and pop scope (non-polyphonic track stays one line, no `separation`; melody-pair results severity info, never verdicts) in src/theory/checkers_voice.cpp
- [ ] T010 [US1] Implement V8 ornamented tendency tones (more than one note before the resolution is unresolved) in src/theory/checkers_voice.cpp
- [ ] T011 [US1] Implement V11 `vl.dim_to_perfect_fifth` (no transition across a rest between t1 and t2) in src/theory/checkers_voice.cpp
- [ ] T012 [US1] Run core.r6_theory_v2_checkers (voice labels) and core.r6_theory_voice_checkers through the build token; both pass

## Phase 4: User Story 3 - Performed MIDI preprocessing (P2)

**Goal**: V13 `pre/1` shared by the voice and cadence checkers.
**Independent test**: core.r6_theory_v2_checkers plants a performed input with and without `pre/1`.

- [ ] T013 [US3] Write the failing cases in tests/r6/theory/v2/v2_checkers_check.cpp: performed without preprocessing is refused naming `preprocessing` (SC-003); with `pre/1` onsets and ends within 30 ticks (PPQ 480) of a PPQ/4 or PPQ/6 grid point snap (PPQ/4 first on a tie), rests shorter than 120 ticks inside a line are bridged, residue is diagnostic only, report records `preprocessing: "pre/1"`
- [ ] T014 [US3] Implement `pre/1` in the new src/theory/checkers_preprocess.cpp (Qt-free, no I/O, deterministic) (mg_core collects src/ sources by glob, so re-run `cmake --preset windows-msvc-ninja` after adding the file)
- [ ] T015 [US3] Apply the performed-input rule and `pre/1` in the voice checker entry point in src/theory/checkers_voice.cpp; score input needs no preprocessing
- [ ] T016 [US3] Run core.r6_theory_v2_checkers through the build token; the V13 cases pass

## Phase 5: User Story 2 - Cadence checker with ornamented resolution (P1, HELD on the seam deviation)

**Goal**: V8 appoggiatura resolution in the cadence checker for version 2; version 1 byte-identical.
**Independent test**: core.r6_theory_cadence_checker (version 1 bytes) and core.r6_theory_v2_checkers (`cd.pac_appoggiatura_nct`).

- [ ] T017 [US2] Write the failing `cd.pac_appoggiatura_nct` case (version 2 gives the label's cadence class) in tests/r6/theory/v2/v2_checkers_check.cpp
- [ ] T018 [US2] Add `definitionsVersion` (default 1), `inputKind` and `preprocessing` to CadenceOptions in include/midigenesis/theory/checkers_harmony.h
- [ ] T019 [US2] Add the owner-approved seam deviation entry with the new code hashes (`approved_by "owner ..."`, new `code` map, fixture_reports_sha256) in docs/lab/engineering/rounds/round6/contracts/seam-metrics.md and tests/r6/seams/seam_contract_frozen.cmake before T020 merges (FR-008)
- [ ] T020 [US2] Implement V8 appoggiatura resolution and the `pre/1` call behind version 2 in src/theory/checkers_harmony.cpp
- [ ] T021 [US2] Run core.r6_theory_cadence_checker, core.r6_theory_v2_checkers, core.r6_seam_metrics and governance.r6_seam_contract_frozen through the build token; all pass

## Phase 6: User Story 4 - Reference checkers agree (P2)

**Goal**: product and reference agree on all 12 version 2 labels.
**Independent test**: governance.r6_theory_reference and governance.r6_theory_definitions_v2.

- [ ] T022 [US4] Add the reference comparison to tests/r6/theory/v2/v2_checkers_check.cpp: run `python -I scripts/experiments/theory_reference/theory_reference.py check --definitions 2` per fixture when Python is present, compare match keys, fail naming the fixture and both findings on disagreement (Clarifications Q4); without Python print `reference=skipped` and exit nonzero
- [ ] T023 [US4] For a disagreement traced to the reference, fix it only under a reference version bump with a change-log entry (MG-875 process) in scripts/experiments/theory_reference/; never edit product sources from the reference side (FR-005)
- [ ] T024 [US4] Run governance.r6_theory_reference and governance.r6_theory_definitions_v2; both pass

## Phase 7: Polish & Cross-Cutting

- [ ] T025 Set the 7 disposition rows (MG-725 #3, #4, #5, #10, #18, MG-742 M4, MG-742 P-RD1) to fixed naming MG-877 in docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md (FR-006, SC-004)
- [ ] T026 Run the SC-005 command (`ctest --preset windows-msvc-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_cadence_checker|core\.r6_theory_v2_checkers|governance\.r6_theory_reference|governance\.r6_theory_definitions_v2)$"`, agent preset agent-ninja-release through the build token) and the full Release ctest; record the log names in quickstart.md
- [ ] T027 Confirm the qt-free guard (governance.qt_free_core) and offline rule (no provider, 0 USD, FR-009) still hold

## Dependencies

- Phase 1 -> Phase 2 -> Phases 3, 4, 6 (voice part; 4 and 6 need the T006 test file) -> Phase 7.
- Phase 5 needs Phase 2, Phase 4 (shared `pre/1`) and the owner-approved deviation (T019); T025 rows for the cadence
  part (V8 in cadence) close only after Phase 5.
- Story order: US1 (P1) -> US3 (P2) -> US2 (P1, held) -> US4 (P2).

## Parallel opportunities

- T007..T011 edit one file and run in sequence; T014 (new file) can run beside T007..T011.
- T022 (test comparison) can be written beside T013.

## Implementation strategy

MVP: Phases 1-3 (version 2 voice verdicts, files outside the seam map). Then V13, the reference comparison, and the
cadence part last, once the owner approves the seam deviation.
