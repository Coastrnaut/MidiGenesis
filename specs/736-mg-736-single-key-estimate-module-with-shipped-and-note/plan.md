# Implementation Plan: Single key-estimate module with shipped and notes-only modes

**Branch**: `feat/mg-736-key-estimate` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/spec.md`

## Summary

Extend the product's one key estimator, which already has two evidence variants on main
(`estimateKey(composition, KeyEvidence)` with `NotesAndFinalChord` and `NotesOnly`, include/midigenesis/analysis/analysis.h,
introduced at b95cdac8), into a module: `mg::analysis::estimateKeyWith(const Composition&, const KeyOptions&)` in
src/analysis/key_estimate.cpp behind include/midigenesis/analysis/key_estimate.h. `KeyOptions::mode` = `shipped` |
`notes_only` maps bit-for-bit onto the two `KeyEvidence` values; `profile` = `kk` | `temperley` | `as` (Krumhansl-Kessler
1982, Temperley 1999, Albrecht-Shanahan 2013, values entered with their source and status); `match` = `pearson` |
`euclidean`; `input` = `duration` | `count`. The two deviations from pure pitch-class counting are documented parameters:
`bass_weight` (2.0 in both modes by default, as shipped; reads the track role, never the chord map; 1.0 selectable) and
`final_root_boost` (x1.25 on the pitch class of the last chord-map root; `shipped` only, never applied in `notes_only`).
`estimateKey` in src/analysis/analysis.cpp becomes a one-line wrapper over the module with bit-for-bit identical
results; the profile tables and the 24-key loop leave analysis.cpp, so no second key estimator exists. Existing callers
keep their mode (metrics: default `shipped`; adherence instrument: `KeyEvidence::NotesOnly` directly, lead decision D4,
off this feature's critical path). Cadence and theory checks call the same module.

Core tests prove bit-for-bit shipped/notes_only results against a golden record captured from the unchanged code, the
chord-map invariance of `notes_only`, and the profile values, worked examples and metadata.

**Divergence note**: spec phase based on in-progress MG-728 at b94d0e26 (merged into this branch for reading only);
implement waits for MG-728 to be reported done and merges main first. No file is shared with MG-728.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), mg_core.

**Primary Dependencies**: mg_core only (`midigenesis/core/score.h`, `midigenesis/core/json.h` for the result's canonical
JSON). Tests also use the MGL parser/compiler and the SMF reader already in mg_core.

**Storage**: none at run time (pure functions, no I/O). Test data: tests/fixtures/r6/main/songs/*.mgl (24 R6-004
songs), tests/r6/theory/fixtures/dev/ (415 MG-725 development passages: .mid for all, .mgl for 360),
tests/support/metric_reference_fixtures.h (7 frozen metric-baseline compositions); new golden record
tests/r6/theory/key/shipped_golden.txt.

**Testing**: CTest, Qt-free core test programs in the `mg_core_tests` runner (`mg_test_program`), registered in
tests/core/CMakeLists.txt: `core.r6_key_modes`, `core.r6_key_shipped_equivalence`,
`core.r6_key_notes_only_ignores_chords`. Existing suites stay green unchanged (`core.metric_baseline`,
`core.metric_freeze_refuses`, regression pins, tests/unit/test_analysis.cpp).

**Target Platform**: Windows x64, presets windows-msvc-release and windows-msvc-core-release.

**Project Type**: library module in the Qt-free core.

**Performance Goals**: one estimate is O(notes + 24 x 12); the three tests finish under 60 s each on the Release build.

**Constraints**: Qt-free core (no Qt include; configure-time link check and `governance.qt_free_core`); no I/O, no
network, 0 USD, no provider; bit-for-bit identical arithmetic order to the current `estimateKey`; no existing pin,
golden or metric value changes.

**Scale/Scope**: 3 profile sets x 2 modes x 12 values; equivalence set 24 + 415 (+360 MGL compilations) + 7
compositions, each in both modes.

**Evidence**: `.autonomy/evidence/MG-736/` holds, per named test, `<test name>.log` and a record of the command, exit
code, log sha256 and the revision; plus the slot's full Release ctest log (`.autonomy/evidence/MG-736/release-full.log`) and the core-release
log.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| principle | status |
|---|---|
| I. Native Windows toolchain | Pass: MSVC/CMake presets; only new sources picked up by the existing glob plus three test registrations. |
| II. Local-first, offline, deterministic core | Pass: pure deterministic functions in mg_core; no network, no provider, no I/O. |
| III. Modular engines, safe optional integrations | Pass: one module behind a public header; no optional integration. |
| IV. Verified MIDI correctness | Pass: reads compositions only; equivalence over SMF-read and MGL-compiled inputs. |
| V. Test-first, evidence-backed | Pass: golden record captured and the three tests written (failing) before the module; evidence logs named. |
| VI. Honest, measurable quality | Pass: `as` values carry `unverified` until checked; key estimates are diagnostics, no accuracy claim. |
| VII. Provenance, privacy, licence | Pass: profile values cited by work and year with provenance; no code copied; MIT preserved; no personal data. |

Post-design re-check (after Phase 1): unchanged, all Pass.

## Project Structure

### Documentation (this feature)

```text
specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/key-estimate-api.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/key_estimate.h   # new: KeyOptions, KeyEstimateResult, estimateKeyWith, profile access, toJson
include/midigenesis/analysis/analysis.h       # comment only: estimateKey documented as the wrapper (signature unchanged)
src/analysis/key_estimate.cpp                 # new: profiles, histogram, matching, ties, metadata, validation
src/analysis/analysis.cpp                     # estimateKey -> wrapper; profile tables and 24-key loop removed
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

- **Options** (`KeyOptions`): `mode` (`Shipped` default, `NotesOnly`), `profile` (`Kk` default, `Temperley`, `As`),
  `match` (`Default` = Pearson for kk/temperley, Euclidean for as; or explicit `Pearson`/`Euclidean`), `input`
  (`Duration` default, `Count`), `bassWeight` 2.0, `finalRootBoost` 1.25.
- **Mapping**: `estimateKey(c, KeyEvidence::NotesAndFinalChord)` == `estimateKeyWith(c, {mode=Shipped})` and
  `estimateKey(c, KeyEvidence::NotesOnly)` == `estimateKeyWith(c, {mode=NotesOnly})`, returning `{key, score}` as
  `KeyEstimate{key, correlation}`.
- **Histogram** (unchanged order): for each pitched track in track order, w = bassWeight if role Bass else 1.0; for each
  note in order, h[pc] += w * double(duration) (or w * 1.0 for `count`). In `shipped`, if the chord map is non-empty,
  h[pc(lastChord.root)] *= finalRootBoost.
- **Pearson**: the same function body as analysis.cpp's file-local `pearson` (copied verbatim into key_estimate.cpp's
  anonymous namespace; analysis.cpp keeps its copy for other metrics). Loop k = 0..11, mode major then minor; the
  reported key is the first strictly greater score starting from -2.0 (today's behaviour).
- **Euclidean** (`as` default): h and the rotated profile each normalised to sum 1; distance over 12 pitch classes;
  reported key = first strictly smaller distance. Undefined input never reaches it (see below).
- **Ties** (frozen definitions D7): tied keys = every key whose score is within 1e-9 (absolute) of the reported score,
  listed by tonic then major before minor; `tied` = more than one. Runner-up = best key other than the reported one;
  margin = |score(reported) - score(runner-up)|.
- **Undefined**: no contributing note -> `defined=false`, reason `empty`; zero variance of the final vector -> reason
  `flat_distribution`. The reported key and score stay as today's code yields them (C major, 0.0 for Pearson); for
  Euclidean the module returns C major, 0.0 without computing. Callers that follow the frozen definitions read key null
  from `defined`.
- **Validation**: `bassWeight` / `finalRootBoost` not finite or <= 0 -> `Result` error `key.invalid_option` naming the
  field; unknown enumerators cannot be expressed in C++ (enum class), and the string parser used by tests and future
  CLI/MCP callers (`keyOptionsFromJson`) refuses unknown names with `key.unknown_option`.
- **Metadata / JSON**: `toJson(result)` gives a canonical object (sorted keys via `Json::dump`) with key, score, runner
  up, margin, tied, tied_keys, defined, reason, mode, profile, profile_status, match, input, bass_weight,
  final_root_boost (null in notes_only), final_root_boost_applied. Field names follow section 12 of the frozen theory
  definitions.
- **Profiles**: `keyProfile(Profile, mode)` exposes the 12 values; a `ProfileInfo` gives the citation and status
  (`agreed_implementations` for kk and temperley, `unverified` for as).

## Test approach

- Test-first: capture the golden record from the unchanged `estimateKey` (equivalence program `capture` mode) and write
  the three checks so they fail (module absent) before key_estimate.cpp exists.
- Oracles: the pre-change golden record (US1), self-comparison across chord-map variants (US2), the contract profile
  table and the worked examples 12a-12d of the frozen theory definitions (US3), and a source scan with a planted-copy
  negative self-test (single estimator).
- Independence rule B5 (spec FR-018, binding): no file under tests/r6/theory/reference/** and none of MG-728's
  reading-decision notes is opened, read or copied by anyone working on MG-736. The MG-728 reference may be used only
  through its `check` CLI (MG-728 contracts/reference-cli.md) as an external subprocess oracle in tests; the three named
  tests do not use it, and any optional comparison is reported as inter-implementation agreement, not accuracy.
  Product code never depends on it.

## Assumptions

- A1 (reversible lead decision): `kk` and `temperley` values are section 12.1 of
  docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (agreed open implementations); `as` is that
  section's variant 1 with status `unverified`. Implement attempts verification only from material already in the repo;
  if not verifiable, the GAP stays in the contract and in every `as` result's `profile_status`. "Reproduces the
  published values" is therefore tested as "equals the contract table, whose status column says how each set is
  sourced".
- A2: the reported key keeps today's argmax rule (first strictly better) for bit-for-bit equivalence; D7's
  lowest-tonic rule is applied to the tied list. They differ only when a later key beats an earlier one by less than
  1e-9; the contract records that difference.
- A3: `bass_weight` default 2.0 in `notes_only` differs from the frozen plain procedure (1.0); the contract records it,
  and theory checkers that want the plain procedure pass 1.0 (worked examples are tested that way).
- A4: "every existing golden" = tests/fixtures/regression pins, tests/fixtures/metrics/baseline_v1.txt and the unit-test
  expectations of `estimateKey`; they stay green unchanged. The new golden record is captured with `capture` mode of
  the equivalence check from the unchanged code before analysis.cpp is edited.
- A5: the golden stores the score as the 16-hex-digit IEEE-754 bit pattern so equality is exact.
- A6: the R6-004 songs are compiled with the MGL compiler as the metamorphic tests do; the 415 development passages
  are read from .mid (no chord map) and, for the 360 with .mgl, also compiled (with their chord maps) so `shipped`
  exercises the boost.
- A7: no CLI or MCP command is added; `keyOptionsFromJson`/`toJson` keep the door open for later features.
- A8: the adherence instrument is not changed (D4); structure_adherence.cpp and analysis.cpp's notes-only call site stay
  as they are.

## Known issues

- `as` profile values unverified against Albrecht & Shanahan 2013 (frozen definitions GAP); flagged in every result.
- Analyze round 1 (2026-12-05): 0 CRITICAL, 0 HIGH. MEDIUM M1 (FR-016 call sites not named in a task) fixed in T009.
  MEDIUM M2: the R6-177 implement prompt asks the agent to build windows-msvc-core-release, but CLAUDE.md rule B6
  (owner 2026-12-03) forbids agent core builds; B6 wins, the lead's gate builds and tests core-release (T023). LOW L1:
  the equivalence loader reads MG-725 fixtures under tests/r6/theory/fixtures/, which are not MG-728 reference files
  (FR-018 not affected). LOW L2: FR-001 names cadence and theory checks that do not exist yet in the product; the
  source scan (T016g) is what guards them.
- Research construct-validity red-team of this spec is pending (lead, 2026-12-05); findings that arrive before
  implement are folded in as spec edits before the gate.

## Complexity Tracking

No constitution violations.
