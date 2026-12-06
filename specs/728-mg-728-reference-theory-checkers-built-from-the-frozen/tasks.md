# Tasks: Reference theory checkers built from the frozen definitions spec (MG-728)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reference-cli.md, quickstart.md
**Tests**: requested (test-first): governance.r6_theory_reference_selftest, governance.r6_theory_reference,
governance.r6_theory_reference_frozen.

## Phase 1: Setup

- [X] T001 Add `scripts/experiments/theory_reference/** text eol=lf` to .gitattributes so the frozen hashes hold on every checkout
- [X] T002 (superseded by T025) Add a permanent allowlist entry for the reference folder (reason: MG-728 clean-room reference theory checkers of E51, Python by design) in tools/repo_check/checks/no_python_tooling.cpp
- [X] T003 Register the three CTests (label governance, PASS_REGULAR_EXPRESSION on the OK line, TIMEOUT 300) in tests/governance/CMakeLists.txt

## Phase 2: Foundational

- [X] T004 Write the note-list reader and validation (schema `mg.theory.notes/1`; missing field -> exit 5 naming it), shared helpers (pair onsets E(i, j), transitions with D5 rests, motion classes, chord-span merging, unknown romans, finding builder with bar = tick // 1920 + 1 and beat = (tick % 1920) / 480 + 1) and the `check` command in scripts/experiments/theory_reference/theory_reference.py
- [X] T005 Write the test driver skeleton with modes selftest | dev | frozen, `sys.dont_write_bytecode = True` before import, FAIL lines and exit 1 in scripts/experiments/theory_reference/test_theory_reference.py

## Phase 3: User Story 1 - hand-worked examples (P1)

**Independent test**: `python -I scripts/experiments/theory_reference/test_theory_reference.py selftest` prints `theory reference selftest: OK`.

- [X] T006 [US1] Encode every rule worked example (3a-3d, 3b alternative, 4a-4b, 5a-5b, 6a-6b, 7a-7c, 8a, 9a-9f, 10a-10c, 11a-11g) from the definitions text, the key examples 12a-12d with their stated scores, and planted schema defects (missing field, wrong schema) as selftest cases in scripts/experiments/theory_reference/test_theory_reference.py (test first: they fail before T007-T010)
- [X] T007 [US1] Implement vl.parallel_fifths, vl.parallel_octaves_unisons (octave-shift exception) and vl.hidden_outer (D2) in scripts/experiments/theory_reference/theory_reference.py
- [X] T008 [US1] Implement vl.voice_crossing (D1 runs over E(i, j)), vl.spacing_upper (no bass pair, > 12) and vl.range (inclusive bounds) in scripts/experiments/theory_reference/theory_reference.py
- [X] T009 [US1] Implement vl.unresolved_leading_tone, vl.unresolved_seventh (one-beat window, line ends, inner-voice and V4/3 -> I6 exceptions) and cad.type (classification table, top reading, iac_reason, none_reason) with not-applicable reasons in scripts/experiments/theory_reference/theory_reference.py
- [X] T010 [US1] Implement key.estimate (duration vector, kk/temperley Pearson, as Euclidean marked unverified, margin, ties within 1e-9, null for empty and flat) in scripts/experiments/theory_reference/theory_reference.py
- [X] T011 [US1] Validate every written finding against the section 15 field table inside the selftest in scripts/experiments/theory_reference/test_theory_reference.py

## Phase 4: User Story 2 - development split (P1)

**Independent test**: `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` prints per-rule counts, 0 mismatches and `theory reference: OK`.

- [X] T012 [US2] Implement dev scoring per label kind (rule: expected multiset, expected_absent, rules_not_applicable; worked example: all non-key findings equal expected; key and contradiction: section 12 correctness with kk, temperley reported) in scripts/experiments/theory_reference/test_theory_reference.py
- [X] T013 [US2] Run dev mode, resolve every mismatch by re-reading the definitions (the definitions decide; a real label defect is reported, not patched) and record each reading choice for the protocol

## Phase 5: User Story 3 - frozen and clean-room (P1)

**Independent test**: `python -I scripts/experiments/theory_reference/test_theory_reference.py frozen` prints `theory reference frozen: OK`.

- [X] T014 [US3] Implement the frozen check (hash list from the protocol fenced block, set hash, unlisted and missing files, `__pycache__` skipped), the clean-room scan of forbidden path fragments, and negative self-tests on a temporary copy (changed byte, added file, removed file, planted forbidden path) in scripts/experiments/theory_reference/test_theory_reference.py
- [X] T015 [US3] Write the protocol (author, date 2026-12-05, sources read, files not read, reading decisions, frozen hash list) in docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md
- [X] T016 [US3] (rule dropped by T025: the pins scan covers tests/ only) Add a pins-manifest rule (class input) for scripts/experiments/theory_reference/*.py and regenerate with `cmake -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree (tests/fixtures/pins-manifest.json)

## Phase 5b: Red-team fold-in (research blind red team, 2026-12-05)

- [X] T019 [US3] Archive the blind v1 rules file (first dev run) under specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/blind-v1/ and record its sha256 and the blind per-rule counts in the protocol (B2)
- [X] T020 [US1] Integer-tick pitch-class vector, D7 `rank` function, input validation list with exit 5, exit 1 for an internal error in scripts/experiments/theory_reference/theory_reference.py (M4, M6, M9)
- [X] T021 [US1] Selftest: cross-check with the we-* note lists, unknown-chord/gap/minor-v/no-key cases, synthetic cases (a)-(h), 17 input defects, 5e-5 tolerance, tracks check in scripts/experiments/theory_reference/test_theory_reference.py (M5, M8, M9, m1, m3)
- [X] T022 [US2] Dev: known-label-defects list (excluded by id) and known fixture notes, key counts per class and profile, B4 scoring comment in scripts/experiments/theory_reference/test_theory_reference.py (B1, B3, B4)
- [X] T023 [US3] Wider clean-room scan list (M7) in scripts/experiments/theory_reference/test_theory_reference.py; protocol sections: opened-file list, blind v1, adjudication rows, post-freeze rule (M7, M10)
- [X] T024 Spec, plan and contract: reading decisions RD1-RD15, FR-005 both directions, FR-008/008a, SC-002, SC-006, Red-team fold-in section (B1-B5, M1-M10, m1-m8)

## Phase 6: Polish

- [X] T017 Build Release (Ninja) for the allowlist change, run the three feature tests and governance.r6_no_python_tooling, governance.r6_pin_manifest
- [X] T018 Merge main, rebuild, run the feature tests and the full Release ctest; record counts in the report

## Dependencies

T001-T003 -> T004-T005 -> T006 -> T007-T010 -> T011 -> T012-T013 -> T014-T016 (T015 after the reference is final) -> T019-T024 (re-freeze) -> T017 -> T018.
US1 and US2 share theory_reference.py; US3 freezes the final files, so it runs last.

## Parallel opportunities

T001, T002, T003 touch different files ([P] in spirit); T007-T010 are separate functions in one file and are done in
sequence by one agent.

## Implementation strategy

MVP is US1 (worked examples pass). US2 hardens it on 415 passages; US3 freezes it. No reopen after freeze (FR-011).
- [X] T025 Move the reference to scripts/experiments/theory_reference/ (lead decision 2026-12-05), remove the allowlist entry, repoint .gitattributes, the pins rule, the CTest registrations and the frozen prefix; regenerate the frozen hashes; note the move in protocol section 11 and the dispositions
