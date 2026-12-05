# Implementation Plan: Test hardening for Round 5 requirements without a direct test (MG-658)

**Branch**: `feat/mg-658-test-hardening` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/658-mg-658-test-hardening-round-5-requirements-without-a-di/spec.md`
**R6 id**: R6-251 (theme T32, claims-code alignment; informs C20-R1, C03-R2; moves no claim reason)

## Summary

Add seven direct tests for Round 5 requirements that RP-173 (`docs/lab/eng-support/r5-traceability.md`, audited at
`44c59d65`) classified as indirect or untested, excluding T1 and T6 of its proposal table (a Round 5 chore). Tests,
fixtures and test registration only; no file under `src/` or `include/` changes. Each test is shown to be direct by a
planted defect: a temporary, uncommitted edit of the guarded product code (or committed fixture), a build, the failing
test output, a revert and the passing output, all recorded in `.autonomy/evidence/MG-658/planted-defects.md`.

## Technical Context

**Language/Version**: C++20 (MSVC, Qt-free test programs in the `mg_core_tests` runner); Python 3 (`python -I`).
**Primary Dependencies**: `mg_core` (all new C++ tests), `mg_mcp` (the MCP bounds test; Qt-free target).
**Storage**: in-memory workspace store for the judge test; temporary directories for oracle regeneration.
**Testing**: CTest, Release preset; the lead's gate runs the core-release preset (B6: agents do not build it).
**Target Platform**: Windows x64 (native MSVC).
**Project Type**: desktop application with a Qt-free core library; this feature adds tests only.
**Performance Goals**: each new test finishes well under its CTest timeout (C++ tests 120 s, hygiene test 600 s).
**Constraints**: offline, zero outbound connections, 0 USD, no provider; no product source change; Qt-free C++ tests.
**Scale/Scope**: 7 tests, 6 C++ programs, 1 Python checker, 3 JSON fixture files and 1 MGL fixture.

## Constitution Check

| Gate | Status |
|---|---|
| Qt-free core (`mg_core` never links Qt) | PASS: tests only, the six C++ programs link `mg_core`/`mg_mcp` in the Qt-free runner |
| Offline default, no provider, no spend | PASS: mock judges, recorded synthetic verdicts, scripted journeys; no network |
| Test-first | PASS: each test is shown to fail on its planted defect before it is accepted |
| No attribution, MIT, no copied music | PASS: hand-made fixtures, no corpora |
| `python -I` for every Python call | PASS: CTest registration and evidence commands use `-I` |
| Preserve historical fixture hashes | PASS: no committed fixture or oracle changes; planted fixture edits are reverted |

Post-design re-check: unchanged, PASS.

## Design

Contract for names, arguments and pass lines: [contracts/named-tests.md](contracts/named-tests.md). Fixture format:
[contracts/known-answer-fixtures.md](contracts/known-answer-fixtures.md). Entities: [data-model.md](data-model.md).

### (a) `core.lead_rule_idempotent` (MG-621 FR-020)

Program `r6_lead_rule_idempotent_check`, fixture `tests/fixtures/r6/hardening/lead_rule.mgl` (lead tracks on
chord-aware engines without chord_snap, a non-lead track, a lead on an engine without the parameter). Steps: load and
check the plan; apply the shared lead rule once (expect >= 1 addition) and again on the result (expect 0 additions);
canonical text after the second application equals the text after the first; repeat the whole run on a fresh parse
(same additions, same text); compile both rewritten documents with seed 1 and compare SHA-256 of the written MIDI
(SMF via the production export path). Planted defect: the lead rule stops skipping tracks that already carry
chord_snap, so the second application reports additions again.

### (b) `governance.round5_journey_record_hygiene` (MG-641 FR-006, SC-005)

Script `tests/r6/hardening/check_journey_record_hygiene.py`, arguments `--core-tests <mg_core_tests>` and optionally
`--ws <midigenesis_ws>` (when the Qt workspace executable is built). Steps: (1) negative self-test on synthetic records
(each of the three patterns and a byte mismatch are detected); (2) scan every committed oracle under
`tests/fixtures/round5_journeys/oracles` for an ISO-8601 date-time (`\d{4}-\d{2}-\d{2}[T ]\d{2}:\d{2}`), an absolute
path (drive letter followed by a slash or backslash, `Users\`/`Users/`, `/home/`) and a UUID-shaped identifier
(8-4-4-4-12 hex); (3) regenerate the five in-process oracles twice (`mg_core_tests round5_journeys_check <fixtures>
--write-oracles <tmp>`), and the process oracle twice when `--ws` is given (`round5_cli_journey.py ... --write-oracles`
with the Qt bin folder on PATH), into empty temporary directories; (4) every regenerated file of run 1 equals the same
file of run 2 and the committed oracle byte for byte; (5) apply the scan of step 2 to the regenerated files too. Pass
line `round5 journey record hygiene: OK oracles=<n> regenerated=<m> selftest=4`. Planted defects: (1) FR-006, a
committed oracle holding a wall-clock time stamp (`"recorded_at": "2026-12-04T14:00:00Z"`); (2) SC-005, the journey
record generator (test program `round5_journeys_check`) writing a per-run clock value into each record, so two
regenerations differ. Not RUN_SERIAL: the checker writes only to its own temporary directories.

### (c) `core.judge_mock_label_everywhere` (MG-631 FR-012)

Program `r6_judge_mock_label_check <tests/fixtures/judge>`. For each mock judge kind, the fixed set is judged through
the durable judge on an in-memory workspace with a fixed clock. Checked forms: each returned decision (`who.mock`) and
its JSON (`who.mock`); every stored judge request and result event payload (`who.mock == true`); every history entry;
every flip-statistics row and its JSON (`mock true`, `nondeterministic false`); every provider row and decision of the
flip report; recorded synthetic verdicts (same forms). Aggregates: rows counted as real (mock false) are 0; a mixed
mock/non-mock provider row is non-mock and a pure mock row stays mock. Planted defect: the provider label written to
JSON drops the mock flag (writes false).

### (d) `core.theme_recurrence_known_answers` (MG-615 FR-005, FR-006)

Program `r6_theme_recurrence_ka_check <fixture json>`, fixture `tests/fixtures/r6/hardening/theme_recurrence.json`:
three unknown cases (no motifs; no sections; motifs but no tagged note) with reason substrings; four sections of
one bar each with cases: no recurrence (main theme in 1 of 4 = 0.25), exact recurrence (4 of 4 = 1.0), transposed
recurrence (tagged notes transposed by +5 semitones in 2 sections, 3 of 4 = 0.75), tie between two motifs (first
recorded named), and the boundary note (onset exactly at the next section's first tick counts only there). Values
via the baseline metric set; the explanation must name the main theme. Planted defect: tie-break picks the last motif
(`>=` instead of `>`).

### (e) `unit.mcp_mgl_registers_bounds` (MG-638 FR-009)

Program `r6_mcp_registers_bounds_check <tests/fixtures>` linking `mg_mcp` (Qt-free). Calls `mgl.registers` through the
built-in registry with: empty source; source of 262145 characters; seeds `[]`, four seeds, `[-1]`, `[2147483648]`;
each must be an error whose text starts with `mcp.tool.invalid_arguments` and whose structured errors name `/source`
or `/seeds`. Accepted edges: the register-planner fixture plan padded with a trailing MGL line comment to exactly 262144
characters with seeds `[0]`, and the plain plan with seeds `[2147483647]`, are not errors and conform to the output
schema. Planted defect: the declared source `maxLength` raised to 262145.

### (f) `core.r6_metric_expressive_known_answers`, `core.r6_metric_groove_known_answers`

Programs `r6_metric_expressive_ka_check` and `r6_metric_groove_ka_check`, fixtures
`tests/fixtures/r6/hardening/expressive_known_answers.json` and `groove_known_answers.json`. Each case is a small
composition (tracks, notes, tempo map, meter) with the expected raw value of every descriptor of the family (six
expressive, five groove) or the expected unknown reason, and a `derivation` text. Expected values are computed by an
independent Python derivation, `tests/r6/hardening/derive_known_answers.py`, that re-implements the documented formulas
(the registry formula strings), never the C++ code; `--check` verifies the committed fixture values. Comparison
tolerance 1e-9 on raw values. Cases are chosen so that each formula branch matters: a legato overlap (articulation
clamp), a bass onset 45 ticks after a kick (tolerance ppq/8 = 60), a tempo change (tempo deviation), phrases split by a
rest of at least one beat, repeated bar positions (accent consistency and agreement), and unknown cases (constant
velocity; a single part). Planted defects: the articulation clamp removed; the groove tolerance halved to ppq/16.

### Registration

Per-area lists (MG-652): `core.*` in `tests/core/CMakeLists.txt`, `unit.mcp_mgl_registers_bounds` in
`tests/mcp/CMakeLists.txt`, `governance.round5_journey_record_hygiene` in `tests/governance/CMakeLists.txt` (inside the
existing Python guard). No `add_test` in the top-level list. Sources live in `tests/r6/hardening/`.

## Files

- `tests/r6/hardening/`: six C++ programs, `known_answer_fixture.h` (shared fixture loader),
  `check_journey_record_hygiene.py`, `derive_known_answers.py`.
- `tests/fixtures/r6/hardening/`: `lead_rule.mgl`, `theme_recurrence.json`, `expressive_known_answers.json`,
  `groove_known_answers.json`.
- `tests/core/CMakeLists.txt`, `tests/mcp/CMakeLists.txt`, `tests/governance/CMakeLists.txt`: registration.
- `.autonomy/evidence/MG-658/`: `planted-defects.md`, test logs with sha256, revision.

## Project Structure

### Documentation (this feature)

```text
specs/658-mg-658-test-hardening-round-5-requirements-without-a-di/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/named-tests.md, contracts/known-answer-fixtures.md
└── checklists/requirements.md, checklists/build.md
```

### Source Code (repository root)

```text
tests/r6/hardening/            # new test programs and scripts
tests/fixtures/r6/hardening/   # new fixtures
tests/{core,mcp,governance}/CMakeLists.txt   # registration only
```

**Structure Decision**: tests only; no `src/`, `include/` or product CMake change.

## Evidence

`.autonomy/evidence/MG-658/planted-defects.md`: per test the planted diff, the command, exit code and failing output
excerpt, the revert, and the passing output; plus the test-count check log, the named-test run log and the full
Release ctest log (sha256 of each log, revision). Core-release: skipped in the slot (B6), the gate covers it.

## Assumptions

- RP-173's T2..T5 and T7 plus the two metric modules are this feature's scope; T1 and T6 are a Round 5 chore.
- The CLI text form of the flip report is already asserted (`cli.judge_flip_mock`, every row `mock=true`); this
  feature asserts the core forms. Recommended default; no new CLI test.
- "Hand-computed" means computed independently of the product code: by hand for the theme and lead cases, by an
  independent Python re-implementation of the documented formulas for the descriptor families.
- Default time map: 480 ppq, 120 BPM, 4/4 unless a fixture states otherwise.
- The hygiene test runs the process journey only when the Qt workspace executable exists; in other presets it states
  `process journey skipped`.
- Planted defects are applied in the slot only, built, run and reverted before any commit; the branch's `src/` and
  `include/` equal main (checked with `git diff --stat main -- src include`).

## Known issues

- LOW (analyze T1): "planted defect" is called "mutation by hand" once in research.md; same concept.

## Complexity Tracking

No constitution violations.
