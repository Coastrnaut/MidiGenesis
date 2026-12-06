# Implementation Plan: Single key-estimate module with shipped and notes-only modes

**Branch**: `feat/mg-736-key-estimate` | **Date**: 2026-12-05 (red-team fold-in same day) | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/spec.md`

## Summary

Extend the product's one key estimator, which already has two evidence variants on main
(`estimateKey(composition, KeyEvidence)` with `NotesAndFinalChord` and `NotesOnly`, include/midigenesis/analysis/analysis.h,
introduced at b95cdac8), into a module: `mg::analysis::estimateKeyWith(const Composition&, const KeyOptions&)` in
src/analysis/key_estimate.cpp behind include/midigenesis/analysis/key_estimate.h. `KeyOptions::mode` = `shipped` |
`notes_only` maps onto the two `KeyEvidence` values; `profile` = `kk` | `temperley` (Krumhansl-Kessler 1982,
Temperley 1999; section 12.1 values with source and status); matching is Pearson; `input` = `duration` | `count`. The
two deviations from pure pitch-class counting are documented parameters: `bass_weight` (2.0 in both modes by default,
as shipped; Bass role only; 1.0 selectable) and `final_root_boost` (x1.25 on the pitch class of the root of the last
stored chord; `shipped` only).

Each result carries two answers. `key` follows the frozen definitions: D7 tie rule (first of the tied list, lowest tonic,
major first) and null for empty or flat input. `legacy_key`/`legacy_score` keep today's rule bit-for-bit (first strictly
greater score from -2.0; C major, 0 for undefined input). `estimateKey` becomes a wrapper returning the legacy fields,
so existing callers and goldens do not move; the profile tables and the 24-key loop leave analysis.cpp. Structure
adherence gains one guard (FR-019): its section key item fails, instead of passing, when the notes-only estimate is
undefined. The `as` profile is dropped to MG-876 (lead decision B1).

**Divergence note**: spec phase based on in-progress MG-728, merged for reading at b94d0e26 and again at 695fa545 (only
its spec.md and contracts/reference-cli.md were read; FR-018). Implement waits for MG-728 to be reported done and merges
main first. No file is shared with MG-728.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), mg_core.

**Primary Dependencies**: mg_core only (`midigenesis/core/score.h`, `midigenesis/core/json.h` for the canonical JSON,
`midigenesis/core/result.h`). Tests also use the MGL parser/compiler and the SMF reader already in mg_core.

**Storage**: none at run time (pure functions, no I/O). Test data: tests/fixtures/r6/main/songs/*.mgl (24 R6-004
songs), tests/r6/theory/fixtures/dev/ (415 MG-725 development passages: .mid for all, .mgl for 360),
tests/support/metric_reference_fixtures.h (7 frozen metric-baseline compositions); new golden record
tests/r6/theory/key/shipped_golden.txt.

**Testing**: CTest, Qt-free core test programs in the `mg_core_tests` runner (`mg_test_program`), registered in
tests/core/CMakeLists.txt: `core.r6_key_modes`, `core.r6_key_shipped_equivalence`,
`core.r6_key_notes_only_ignores_chords`. Existing suites stay green unchanged (`core.metric_baseline`,
`core.regression_library`, tests/unit/test_analysis.cpp, the structure-adherence tests).

**Target Platform**: Windows x64, presets windows-msvc-release and windows-msvc-core-release (both /fp:precise, no
contraction; src/CMakeLists.txt).

**Project Type**: library module in the Qt-free core.

**Performance Goals**: one estimate is O(notes + 24 x 12); the three tests finish under 60 s each on the Release build.

**Constraints**: Qt-free core (no Qt include; configure-time link check and `governance.qt_free_core`); no I/O, no
network, 0 USD, no provider; legacy fields computed with the exact operation order of today's `estimateKey`; no
existing pin, golden or metric value changes.

**Scale/Scope**: 2 profile sets x 2 modes x 12 values; equivalence set 24 + 415 + 360 + 7 = 806 compositions, each in
both modes.

**Evidence**: `.autonomy/evidence/MG-736/` holds, per named test, `<test name>.log` and a record of the command, exit
code, log sha256 and the revision; plus the slot's full Release ctest log (`.autonomy/evidence/MG-736/release-full.log`).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| principle | status |
|---|---|
| I. Native Windows toolchain | Pass: MSVC/CMake presets; only new sources picked up by the existing glob plus three test registrations. |
| II. Local-first, offline, deterministic core | Pass: pure deterministic functions in mg_core; no network, no provider, no I/O; bit-exactness conditions stated (FR-020). |
| III. Modular engines, safe optional integrations | Pass: one module behind a public header; no optional integration. |
| IV. Verified MIDI correctness | Pass: reads compositions only; equivalence over SMF-read and MGL-compiled inputs; Bass-role file-format rule stated. |
| V. Test-first, evidence-backed | Pass: golden record captured and the three tests written (failing) before the module; evidence logs named. |
| VI. Honest, measurable quality | Pass: unverified `as` values dropped (B1); key estimates are diagnostics; reference agreement is never accuracy. |
| VII. Provenance, privacy, licence | Pass: profile values cited by work and year with provenance; no code copied; MIT preserved; no personal data. |

Post-design re-check (after Phase 1 and after the red-team fold-in): unchanged, all Pass.

## Project Structure

### Documentation (this feature)

```text
specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── redteam-dispositions.md
├── contracts/key-estimate-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/key_estimate.h   # new: KeyOptions, KeyEstimateResult, estimateKeyWith, profile access, toJson
include/midigenesis/analysis/analysis.h       # comment only: estimateKey documented as the legacy wrapper (signature unchanged)
src/analysis/key_estimate.cpp                 # new: profiles, histogram, Pearson, D7 ties, legacy argmax, metadata, validation
src/analysis/analysis.cpp                     # estimateKey -> wrapper on legacy fields; profile tables and 24-key loop removed
src/analysis/structure_adherence.cpp          # FR-019: section.key_estimate fails on an undefined notes-only estimate
tests/r6/theory/key/key_modes_check.cpp                   # core.r6_key_modes
tests/r6/theory/key/key_shipped_equivalence_check.cpp     # core.r6_key_shipped_equivalence (+ `capture` mode)
tests/r6/theory/key/key_notes_only_ignores_chords_check.cpp  # core.r6_key_notes_only_ignores_chords
tests/r6/theory/key/key_test_inputs.h                     # shared loader of the equivalence set (test side)
tests/r6/theory/key/shipped_golden.txt                    # golden record captured from the unchanged estimateKey
tests/core/CMakeLists.txt                                 # three registrations
docs/lab/engineering/rounds/round6/contracts/key-estimate.md  # deliverable contract
.autonomy/evidence/MG-736/                                # evidence logs
```

**Structure Decision**: module next to `estimateKey` in src/analysis (clarification Q3); tests under the directory the
plan entry names (tests/r6/theory/key/), registered like the other R6 core checks (MG-725's
`core.r6_theory_fixtures_load`).

## Design

- **Options** (`KeyOptions`): `mode` (`Shipped` default, `NotesOnly`), `profile` (`Kk` default, `Temperley`), `input`
  (`Duration` default, `Count`), `bassWeight` 2.0, `finalRootBoost` 1.25. `match` is not an option; results record
  `pearson`.
- **Histogram** (unchanged order): for each pitched track in track order, w = bassWeight if role Bass else 1.0; for each
  note in order, h[pc] += w * double(duration) (or w * 1.0 for `count`). In `shipped`, if the chord map is non-empty,
  h[pc(chords.back().root)] *= finalRootBoost (stored order; applied flag true even if that bin is 0).
- **Scores**: for k = 0..11, major then minor, r(k, mode) = pearson(h, rotated profile) with the same function body as
  analysis.cpp's file-local `pearson` (copied verbatim; analysis.cpp keeps its copy for other metrics). All 24 scores
  are kept.
- **Legacy fields**: today's loop: best starts at {C major, -2.0}; replace when r > best strictly. `legacy_key`,
  `legacy_score`. This is the only path `estimateKey` reads, so its results are bit-identical.
- **Undefined input** (checked on the final h, after bass weight and boost): `empty` iff sum(h) == 0; `flat_distribution`
  iff sum(h) > 0 and all 12 entries are equal. Then `key`, `score`, `runner_up`, `margin` are null, `tied_keys` empty,
  `tied` false, `defined` false. Legacy fields are computed as above (C major, 0.0 because pearson returns 0).
- **D7 key**: best = max over the 24 scores; `tied_keys` = keys with |r - best| <= 1e-9 sorted by (tonic, major before
  minor); `key` = tied_keys[0]; `score` = r(key); `tied` = size > 1.
- **Runner-up** (red-team #6, consistent with MG-728 spec RD8): among keys other than `key`, s2 = their best score;
  runner-up = first in (tonic, major-first) order among those within 1e-9 of s2; `margin` = score - s2 (0 for a
  first-place tie).
- **Validation**: `bassWeight` / `finalRootBoost` not finite or <= 0 -> `Result` error `key.invalid_option` naming the
  field. `keyOptionsFromJson` (option-text form for tests and future CLI/MCP callers) refuses unknown names or values
  (including `"as"` and `"match"` other than `"pearson"`) with `key.unknown_option`.
- **JSON** (`toJson`): canonical object (sorted keys via `Json::dump`) with the fields of FR-009; keys as
  `{"tonic": n, "mode": "major"|"minor"}` or null.
- **Profiles**: `keyProfileValues(KeyProfile, minor)` gives the 12 values; `keyProfileInfo` gives the citation, doi,
  provenance and status `agreed_implementations`.
- **Structure adherence** (FR-019): in the `section.key_estimate` branch, call `estimateKeyWith(part, {NotesOnly})`;
  if `key` is null, add the item as failed with "flat pitch-class distribution"; else compare `legacy_key` as today and
  print `legacy_score` as `r`, so defined-input results are unchanged.
- **Single-estimator scan** (red-team #10): tokens of each profile's first five values, compared after removing
  whitespace and trailing `.0`/`0` decimals, plus the rotation pattern `(i - k + 12) % 12` and `% 12]` with a 24-key
  double loop, may occur only in src/analysis/key_estimate.cpp; a planted copy in a temporary directory is detected.

## Test approach

- Test-first: capture the golden record from the unchanged `estimateKey` (equivalence program `capture` mode) and write
  the three checks so they fail (module absent) before key_estimate.cpp exists.
- Oracles: the pre-change golden record (US1), self-comparison across chord-map variants (US2), section 12.1 profile
  values, worked examples 12a-12d and the augmented-triad case derived by hand from section 12 (US3), the
  `.mid`/`.mgl` bass-role pair at 1.0, and a source scan with a planted-copy negative self-test.
- Independence rule B5 (spec FR-018, binding): no file under scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) and none of MG-728's
  reading-decision or adjudication notes is opened, read or copied by anyone working on MG-736 (the merge of MG-728
  brings those files into the branch; they stay unopened). The MG-728 reference may be used only through its `check`
  CLI (MG-728 contracts/reference-cli.md) as an external subprocess oracle in tests, at `bass_weight` 1.0 with the
  input format stated; the three named tests do not use it, and any optional comparison is reported as
  inter-implementation agreement, not accuracy. Product code never depends on it.

## Assumptions

- A1 (lead decision B1, 2026-12-05): only `kk` and `temperley` ship, with the values of section 12.1 of
  docs/lab/engineering/rounds/round6/contracts/theory-definitions.md; `as` and Euclidean matching are deferred to MG-876.
- A2 (lead decision M2): `key` follows D7; legacy fields keep today's argmax; `estimateKey` and the adherence items read
  the legacy fields (FR-016, FR-019).
- A3: `bass_weight` default 2.0 in `notes_only` differs from the frozen plain procedure (1.0); theory checkers and
  reference comparisons pass 1.0 (FR-007).
- A4: "every existing golden" = tests/fixtures/regression pins, tests/fixtures/metrics/baseline_v1.txt, the unit-test
  expectations of `estimateKey` and the structure-adherence tests; they stay green unchanged. FR-019 changes only
  flat-distribution sections, which no existing golden contains (verified by those suites staying green).
- A5: the golden stores the score as the 16-hex-digit IEEE-754 bit pattern so equality is exact.
- A6: the R6-004 songs are compiled with the MGL compiler as the metamorphic tests do; the 415 development passages
  are read from .mid (no chord map, no Bass role) and, for the 360 with .mgl, also compiled (with their chord maps and
  declared roles) so `shipped` exercises the boost and `bass_weight` the Bass role.
- A7: no CLI or MCP command is added; `keyOptionsFromJson`/`toJson` keep the door open for later features.
- A8: prompt adherence (analysis.cpp promptAdherence) keeps calling `estimateKey(c, KeyEvidence::NotesOnly)`; it only
  prints the estimate (its pass/fail reads the declared key), so no null-key guard is needed there.

## Known issues

- Analyze round 1 (2026-12-05): 0 CRITICAL, 0 HIGH. MEDIUM M1 (FR-016 call sites not named in a task) fixed in T009.
  MEDIUM M2: the R6-177 implement prompt asks the agent to build windows-msvc-core-release, but CLAUDE.md rule B6
  (owner 2026-12-03) forbids agent core builds; B6 wins, the lead's gate builds and tests core-release. LOW L1: the
  equivalence loader reads MG-725 fixtures under tests/r6/theory/fixtures/, which are not MG-728 reference files
  (FR-018 not affected). LOW L2: FR-001 names cadence and theory checks that do not exist yet in the product; the
  source scan guards them.
- Analyze round 2 (after the red-team fold-in, 2026-12-05): 0 CRITICAL, 0 HIGH; coverage FR-001..FR-020 and
  SC-001..SC-005 all mapped to tasks. MEDIUM M3: FR-019 changes structure adherence for flat sections while FR-013
  forbids golden changes; accepted because no existing golden holds a flat section (plan A4), proven by the existing
  structure-adherence suites staying green in T020/T023; a failure there stops implement for a lead decision. LOW L3:
  SC-003 counts the augmented triad as a "worked example" run although it checks key, ties and legacy key, not a stated
  score.
- Research red team (2026-12-05, 1 blocker, 4 majors, 7 minors, 1 research-owned): folded in or deferred to MG-876 per
  [redteam-dispositions.md](redteam-dispositions.md).

## Complexity Tracking

No constitution violations.
