# Implementation Plan: Brief-perturbation robustness harness on the plan path

**Branch**: `feat/mg-716-740-robust-replay` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/716-mg-716-brief-perturbation-robustness-harness-on-the-pla/spec.md`;
prompts docs/lab/round6/prompts.md#r6-142 (MG-716).

## Summary

A `python -I` driver in scripts/experiments/validity.py (new area `robustness`, beside the MG-713 `paraphrase` area,
explicit sys.path insert for scripts/experiments/) sends the original text and each frozen paraphrase of an R6-004
brief through `midigenesis_ws studio song create` as a prose-only brief, reads the explicit fields of the plan the plan
step made, compares paraphrase with original per field and writes a deterministic report
(`mg.r6.brief_robustness/1`): field flips, silent defaults, misses and parse failures, with per-field and
per-template totals. The offline provider is the measured path; the mock provider with authored replies is a labelled
pipeline check. A pure comparison self-test (no binary) plants one template's tempo form ignored and must find exactly
the affected paraphrases. No src/ change.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`), driving the built `midigenesis_ws` (Qt CLI, Qt bin on
PATH as the runner does).
**Primary Dependencies**: `midigenesis_ws studio song create` (MG-696, R6-064), `--provider mock:<script>` (MG-656,
R6-032), consent and budget commands (MG-685, R6-063), the paraphrase set tests/r6/metamorphic/briefs (MG-713, R6-141).
**Storage**: report JSON and scratch files under a caller-given work directory (ctest binary dir); nothing in the repo
except the self-test fixture.
**Testing**: CTest `governance.r6_brief_robustness_selftest` (Python only, build-independent) and
`cli.r6_brief_robustness` (runs the built midigenesis_ws on a bounded subset).
**Target Platform**: Windows x64 (MSVC build); the driver is portable Python.
**Project Type**: experiment tooling (scripts and tests only).
**Performance Goals**: the bounded ctest subset (2 briefs, 22 offline texts plus the default probe and 2 mock runs)
finishes in under 5 minutes on a slot build; the full 24 x 11 run is E42's.
**Constraints**: offline, zero outbound connections, 0 USD; no src/ code; deterministic report bytes (sorted keys, LF,
no times, no absolute paths); at most 4 helper processes at once (CLAUDE.md), the driver runs the CLI sequentially.
**Scale/Scope**: 24 briefs x (1 original + 10 paraphrases) = 264 offline runs for a full run.

## Design

### Flow per text (offline arm)

1. Write the text as a prose-only brief `{"schema": "mg.composer.brief/1", "prompt": <text>}` into the scratch dir.
2. Run `midigenesis_ws studio song create --brief <file> --until generate --input
   tests/fixtures/r6/main/songs/main-01.mgl --seed 20261203 --clock <distinct per run> --plan-out <cell>.mgl --overwrite
   --json` (in-memory input, nothing persisted). The plan step's result is in `result.plan` (`source`, `status`,
   `text_sha256`); the fields are read from the generation plan MGL written by `--plan-out` (research R1: `--until plan`
   alone returns no field values, and the review step restores only explicit structured brief fields, so for a
   prose-only brief the generation plan carries exactly the plan step's values; the harness asserts
   `result.review.restored` is empty and treats anything else as a harness failure).
3. Extract: `TEMPO` (BPM), `METER` (n/d), `KEY` (tonic pitch class and mode), `SECTION <NAME> <n> BARS` lines (count,
   names, bars; length = sum of bars), genre = `result.genre.used` (catalog id).
4. A non-zero exit is a `parse_failure` with the envelope's `error.code`; the run continues.

### Defaults and silent defaults

A default probe runs the same flow on a neutral brief text that states no field ("A song."); its field values are the
plan's defaults for this build (measured, not hard-coded). Per stated field (`stated_in_text: true` in the
paraphrase's targets): `match` when the plan value equals the target by the comparison rule; otherwise
`silent_default` when it equals the probe's default value and no announcement names that field (the genre block's
`fallback_announced` counts as an announcement for genre), else `miss`.

### Comparison rules (Clarifications Q3)

Exact for tempo, metre and section count; key by tonic pitch class and mode; length within one bar; genre by catalog
id. Section names are compared exactly (upper-case MGL names) and reported as their own field. A pair verdict per
field is `same` or `flip`.

### Mock arm (pipeline check)

On a project directory made with `midigenesis_ws import <song> --into <dir>` and `studio consent record --scope mock
--i-agree` plus `studio budget set --session studio --max-requests N`, the harness runs `song create --until generate
--provider mock:<script>` where the script's authored reply is `{"mgl": <the offline plan MGL of that text>}` (the
R6-032 authored-reply format). Every mock row and the mock summary carry `"label": "mock"` and
`"is_model_result": false`; the report header says the mock arm is a pipeline check. Mock rows never enter the offline
totals. A report check (`check_report`) refuses a mock row without the label, a row with a provider other than
`offline` or `mock`, and a `result.provider.is_mock` that is not true on a mock row.

### Planted defect (self-test)

The self-test builds a perfect extraction for every one of the 240 paraphrases and their originals from the frozen
targets (the plan value equals the target for every field), no binary involved.
tests/r6/metamorphic/plan_path/selftest.json holds the planted template id `syn_tempo_words` (the set's template that
spells the tempo in words, 45 uses), the planted default tempo (120) and the expected affected paraphrase ids (every
paraphrase that applied that template, states a tempo and whose tempo target is not 120, listed explicitly so a set
change is caught). The self-test applies
the defect (the tempo of affected paraphrases replaced by the default 120), runs the same comparison and requires the
tempo flips to equal the expected ids exactly; a control run without the defect must report 0 tempo flips; a third run
with a broken comparator (planted: tempo comparison disabled) must make the self-test report the miss, proving the
check can fail.

### Report

`mg.r6.brief_robustness/1`: `arms` (offline, mock) with `label`, `is_model_result`, counts; `defaults` (probe values);
`paraphrase_manifest_sha256` (sha256 of the set's README manifest section, the same hash E42 freezes); `totals`
per field (`flips`, `silent_defaults`, `misses`) and per template (`flips` among paraphrases that applied it);
`pairs` sorted by paraphrase id. Written with sorted keys, LF, no times or absolute paths.

## Constitution Check

- Qt-free core: no src/ or mg_core change (PASS).
- Offline default: offline provider and local mock script only; zero outbound connections; 0 USD (PASS).
- Mocks never count as real models: label `mock` and `is_model_result: false` enforced by the report check (PASS).
- Python only in scripts/experiments, brief and readable, added to validity.py (PASS).
- Test-first: the two named ctests are written before the driver (PASS).
- No attribution, no copied music: inputs are the project's own frozen briefs (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/716-mg-716-brief-perturbation-robustness-harness-on-the-pla/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/brief-robustness-report.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/validity.py          # new `robustness` area: run | check-report | self-test
tests/r6/metamorphic/plan_path/
├── README.md                            # what the harness measures, the arms, the rules
├── selftest.json                        # planted-defect fixture (deliverable)
└── robustness_cli.cmake                 # cli.r6_brief_robustness driver (Qt PATH, bounded subset, label checks)
tests/governance/CMakeLists.txt          # governance.r6_brief_robustness_selftest
tests/cli/CMakeLists.txt                 # cli.r6_brief_robustness (needs midigenesis_ws)
tests/r6/end_user_paths/honesty-reasons.json  # entries for the two PASS_REGULAR_EXPRESSION tests
tests/fixtures/pins-manifest.json        # pins for the new files (goldens_update CLASS=pins)
```

**Structure Decision**: one new area in the existing validity.py (owner 2026-12-05: few Python files) and one test
folder; no new Python file.

## Assumptions

- The paraphrase set is frozen (MG-713); this feature reads it and never regenerates it.
- `--input` with an MGL song runs in memory, so offline runs need no project; distinct `--clock` values are still
  passed (known duplicate event-id issue under equal `--seed` and `--clock`).
- The neutral probe text "A song." states no field; if a future parser reads a field from it, the probe's value is
  still the plan's default for that text and the report names it.
- A field flip or silent default found here is a measured finding, not a defect of this feature; it goes to the lead as
  a new Round 6 id.
- Evidence: the ctest logs under `.autonomy/evidence/MG-716/` (command, exit code, log sha256, revision).

## Known issues

- `studio song create --until plan` returns no field values; the fields are read from the same flow's generation plan
  (R1). A product option to print the plan fields at the plan step would remove the generate step; proposed to the lead,
  not done here (no src/ change in this feature).
- Mock replies are authored from the offline plan, so the mock arm checks the pipeline, never parser robustness.
- Analyze C1: zero outbound connections is enforced by construction (only `offline` and a local `mock:` script are
  ever passed; the report check refuses any other provider name); no socket probe is added.
- Analyze D1: the prompt's core-release build is not run by the agent (CLAUDE.md B6, owner 2026-12-03); the batch gate
  builds and tests the Release core. This feature changes no core code.
- Analyze U1: the mock arm's budget is `--max-requests` = number of mock texts + 2.

## Complexity Tracking

None.
