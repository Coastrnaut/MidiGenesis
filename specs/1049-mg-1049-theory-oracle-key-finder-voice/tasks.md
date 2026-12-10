---
description: "Task list for MG-1049 independent theory oracle, part a"
---

# Tasks: Independent theory oracle, part a (MG-1049, F34-a)

**Input**: `specs/1049-mg-1049-theory-oracle-key-finder-voice/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: required (constitution V; spec FR-007..FR-010). Notes files, expected files, planted rows and the mutation
expectations come BEFORE oracle code (T002-T010 before T011).

**Implement gate**: starts only after MG-1047 is done in this branch (its tasks ticked and its tests green).
The guard edits (T020-T022) wait until MG-1047's and MG-1048's guard commits are in this branch (S18 order).

**Author rule (FR-004)**: never open `src/theory/**`, `src/analysis/key_estimate.cpp`, `include/midigenesis/theory/**`,
`include/midigenesis/analysis/key_estimate.h` or `src/cli/studio_theory.cpp`.

## Phase 1: Setup

- [X] T001 Create `tests/oracles/theory/` with `contract/{notes,expected,planted}/`; write `tests/oracles/theory/PROTOCOL.md` (Author, Date, Sources read: theory_reference.py v3, theory-definitions.md, -v2.md, amendments 1 and 2, theory-fixtures.md, theory-reference-protocol.md; Not read: the FR-004 list; R2 table per rule "port of an independent reference" plus the explicit R2 exception for `key.estimate` (same Krumhansl-Schmuckler Pearson procedure; mitigations: worked examples 12a-12d, `rotation` plant); shared derivations (research protocol review 2026-12-09 via PM, option c): one definitions text, the profile table shared with the product (key_estimate.cpp:17-21 per research) and the Python reference, the oracle checking rotation, correlation, ties and argmax but not the values, primary tables not read, development passages from the product fixture generator, CPython emulation written from the CPython docs; retired profile `as` with research's reason; a "Not in the oracle" table (`bass_weight`, `final_root_boost`, chord labeller, `as`, each with a reason); the Divergence section (MG-1047 FR-019 text); the note that the 8-digit shared-constant guard cannot see the profile tables; build and data paths (no product compile definitions, forced includes or include directories; command-line files only)) and an empty-with-header `tests/oracles/theory/constants.txt`

## Phase 2: Foundational (test material before code)

- [X] T002 [P] [US1] Write key notes and expected files in `tests/oracles/theory/contract/{notes,expected}/`: `key_12a`, `key_12c` (temperley), `key_12d`, `key_empty`, `key_flat`, `key_metadata_trap` (E major scale notes, declared key D minor, a chord map; expected key E major and tonal evidence key D minor), `key_dorian` (hand Pearson working to 4 decimals, tol abs:0.00005)
- [X] T003 [P] [US2] Write voice notes and expected files: `vl_parallel_fifths` (C4/F3 -> D4/G3), `vl_parallel_octaves`, `vl_oblique` (absent parallel rules), `vl_contrary` (absent), `vl_hidden_outer`, `vl_crossing`; each with interval working
- [X] T004 [P] [US3] Write spacing notes and expected files: `sp_7a`, `sp_7b` (absent), `sp_7c` (absent), `sp_two_voice` (not_applicable no_upper_pair), `sp_pop_v2` (definitions 2, severity info) and its chorale twin `sp_chorale_v2` (warning)
- [X] T005 [P] [US4] Write cadence notes and expected files under definitions 1 and 2: `cad_pac`, `cad_iac_soprano` (iac_reason soprano_not_tonic), `cad_dc`, `cad_pc`, `cad_hc`, `cad_unknown_chord` (not_applicable unknown_chord, absent cad.type finding), `cad_missing_inputs` (no_chord_map / no_key / no_phrase_end variants)
- [X] T006 [P] Write `contract/planted/*.json`: one wrong expectation per acceptance area (key tonic, parallel tick, spacing severity, cadence subtype), each with `planted_field`
- [X] T007 Write `contract/cases.txt` (case | notes | definitions | profile | expected | plant) including the four mutation rows (`interval` -> vl_parallel_fifths must fail, `rotation` -> key_12d, `voice-order` -> vl_crossing, `cadence-order` -> cad_pac) and the usage/io/validation rows (`--profile as` exit 2, `--performed` with definitions 1 exit 2, missing file exit 3, not-JSON exit 5, overlapping notes in v1 exit 5)
- [X] T008 Write `tests/oracles/theory/contract/README.md` and `contract/manifest.sha256` (cmake -E sha256sum over notes/, expected/, planted/, cases.txt; sorted)
- [X] T009 Write the driver `tests/oracles/theory/TheoryContract.cmake` (manifest check; per case run `check` then `compare` expecting exit 0; planted expecting exit 1 naming the field; mutation rows expecting at least one compare failure; exit-code rows; FATAL_ERROR on any failure; last line `oracle theory contract: <g> goldens, <p>/<p> planted rejected, 4/4 mutations caught, <e>/<e> exit-code cases`) and `tests/oracles/theory/Register.cmake` (target `mg_oracle_theory` via mg_add_oracle_target with `metric_family/json.cpp`; test `oracle.theory_contract`, TIMEOUT 300, judged by exit code)
- [X] T010 [P] Write the planted guard folder `tests/oracles/planted/strict_theory_header/` (`planted_theory_header.cpp` including `key_estimate.h`, a local comment-only stub `key_estimate.h`, a `PROTOCOL.md`)

## Phase 3: User Story 1 - key finder (P1)

- [X] T011 [US1] Write `tests/oracles/theory/pyout.h/.cpp`: sorted compact JSON, Python float repr (shortest digits, `.0`, exponent below 1e-4 or from 1e16), ensure_ascii escapes, `round(x, 12)` by exact decimal expansion, CPython 3.12 compensated `sum()`
- [X] T012 [US1] Write `tests/oracles/theory/passage.h/.cpp`: mg.theory.notes/1 validation with the reference's field messages, voices, chord spans, `pre/1` and `sep/1` (definitions 2 V7, V13)
- [X] T013 [US1] Write `tests/oracles/theory/key.h/.cpp`: duration pitch-class vector, profiles typed by hand from `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` heading "12.1 Profiles" (`kk`, `temperley`) with research's comment block from r8-key-profile-sources.md §4 beside them (file and heading, 10.1 in the eng-support copy, music21/Essentia/partitura 48/48, primary locators not read), Pearson, ranking with ties at 1e-9 (12.3), empty and flat reasons, evidence fields; `as` refused with exit 2 and "profile as is retired from the oracle scope; no primary claim uses it; port with the G21d values if one ever does"
- [X] T014 [US1] Write `tests/oracles/theory/main.cpp`: `check`, `compare`, `--profile`, `--definitions`, `--performed`, test-only `--plant`, exit codes and messages per contracts/oracle-theory-cli.md; build through the build token and run the key cases by hand

## Phase 4: User Story 2 - voice leading (P1)

- [X] T015 [US2] Write `tests/oracles/theory/voice_rules.h/.cpp`: pair onsets and transitions (definitions 2), parallel fifths, parallel octaves/unisons, hidden outer, voice crossing (v1 and v2), dim-to-perfect-fifth (v2), range; interval and voice-order plants; build and run the voice cases

## Phase 5: User Story 3 - spacing (P2)

- [X] T016 [US3] Add spacing (definitions 7) and the version 2 bookkeeping (definitions hash, `sep/1` marks, pop severities, diagnostics) to `voice_rules.cpp` and `main.cpp`; run the spacing cases

## Phase 6: User Story 4 - cadence and tonal rules (P2)

- [X] T017 [US4] Write `tests/oracles/theory/tonal_rules.h/.cpp`: chord spans and merging, unresolved leading tone and seventh (v1, v2 with A1 and A2), cadence table in row order (definitions 11), not-applicable reasons; cadence-order plant; run the cadence cases
- [X] T018 [US4] Run the full contract driver by hand; fix code (never goldens unless the working is shown wrong, recorded in the commit)

## Phase 7: Independence guard (S18, after MG-1047 and MG-1048)

- [X] T019 Confirm MG-1047's and MG-1048's guard commits are in the branch (git log on `cmake/OracleIndependence.cmake`); if MG-1048 is still waiting on MG-1042 when T018 is done, park T020-T022, report it to the lead and ask whether to reorder S18 (default: wait; everything else proceeds)
- [ ] T020 Extend `cmake/OracleIndependence.cmake`: theory header names in rule (a); `tests/oracles/theory` comparison set `src/theory/*.cpp`, `src/analysis/key_estimate.cpp` for rule (b)
- [ ] T021 Register the planted target `mg_oracle_planted_theory_header` (LIST planted, EXCLUDE_FROM_ALL) and `include(.../oracles/theory/Register.cmake)` in `tests/oracles/CMakeLists.txt`; update the pass regex count
- [ ] T022 Extend `tests/oracles/OracleIndependenceTest.cmake`: require `target=mg_oracle_theory`; count the theory header-name planted case

Implementation notes (2026-12-09): T013, T015 and T017 landed in one file, `tests/oracles/theory/rules.h/.cpp` (key
estimate, voice rules and tonal rules, each function naming the reference function it ports) instead of key/voice_rules/
tonal_rules files; same content, one translation unit. T007's exit rows are `exit | name | args | code`. T009's driver
also accepts a planted mismatch reported under the planted field (`key.key.tonic_pc` for `key.key`). T018: the driver
passed on first full run except that path match and integer printing in compare (code fixes, no golden edits); a
development port-fidelity run against the reference matched 3438/3438 runs (`evidence/dev-checks.txt`).
T019 (2026-12-09): MG-1047's guard commit 611dbf4c1 is in the branch (theory strict kind and PROTOCOL rule already apply
to `tests/oracles/theory`); MG-1048 is still waiting on MG-1042, so T020-T022 are parked (default: wait) and reported to
the lead. The oracle's Register.cmake include (part of T021) landed now so `oracle.theory_contract` runs; the planted
theory-header target, the header names and the theory comparison set wait with T020-T022.

## Phase 8: Polish

- [X] T023 Reconfigure; run `oracle.theory_contract`, `governance.oracle_independence`, `^(governance|docs)\.`, `^oracle\.` and `core.r6_theory_voice_checkers` through the test token (-j 4 --timeout 900); save logs to `specs/1049-mg-1049-theory-oracle-key-finder-voice/evidence/`
- [X] T024 Scope check (FR-012/SC-004): no diff under `src/`, `include/`, `scripts/experiments/`, `tests/r6/theory/`; record `evidence/scope.txt`
- [X] T024a (FR-014) Record in `evidence/scope.txt` that the oracle target sets no compile definitions, forced includes or product include directories and opens only command-line files
- [X] T025 Mark PROTOCOL.md ready for research's second review (protocol review 2026-12-09); list the remaining opens (primary-table read, second review) in the commit and report the PROTOCOL.md path to the lead; any oracle-versus-reference or oracle-versus-golden difference found in T018 is classified per the Divergence section and reported, never fixed silently

## Dependencies

MG-1047 done -> T011+. T001-T010 before T011. US1 (T011-T014: writer, passage, main) before US2-US4. T019 gates
T020-T022. T023 needs all.

## Parallel examples

T002-T006 and T010 are disjoint files. T015 and T017 can be written in parallel after T014.

## Implementation strategy

MVP = US1 (key finder + writer + CLI); then US2, US3, US4; guard last (S18); one targeted test run.

Implementation notes (2026-12-10): T023 ran through the test token. See `evidence/tests-feature.log`, `evidence/tests-gov.log` and `evidence/targeted-tests.txt`. `oracle.theory_contract`, `governance.oracle_independence` and `core.r6_theory_voice_checkers` (now through the native oracle) passed. The governance/docs failures are all "blocked: integ link fix MG-1006/MG-1026". T025: research's second review is PASS; the key.estimate R2 exception was accepted on three conditions, which are recorded in Divergence. Open: the primary profile-table read. T020-T022 stay parked behind MG-1048, as the lead decided.
