# Implementation Plan: Automatic intended-versus-actual coverage receipts (MG-3647)

**Branch**: `feat/mg-3647-coverage` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3647-mg-3647-morph-experiment-coverage-receipts/spec.md`

## Summary

Add one small Python module, `scripts/experiments/review/coverage.py`, that turns the review rows Morph and the
experiment runner already produce into per-request coverage records (requested, applicable, changed, scored and accepted
counts by lane, section and field; lead changed with event ids; untested outcomes with reasons) and a per-run coverage
receipt (expected playable lanes of the parent against tested lanes, arm kind, COMPLETE or INCOMPLETE, LEAD-NOT-TESTED
summary). `morph.py` and `experiment.py` get short call sites only. A `merge` command combines single-lane receipts of one
parent into an arm receipt. One test file with dev-fixture rows covers the five required cases and runs one real Morph
call on the funk-002 fixture.

## Technical Context

**Language/Version**: Python 3 (the experiment pipeline exception in CLAUDE.md), run with `python -I`.

**Primary Dependencies**: the existing review modules (`review_evidence` for canonical JSON and SHA-256 through
`mg_evidence review-serve`, `score_audit.read_smf` for track names), the `midigenesis` CLI (`midi-export`,
`chart-extract`).

**Storage**: JSON files: `coverage.json` in the experiment workspace; `--coverage-out` file for Morph.

**Testing**: `tests/coverage_test.py` (plain asserts, exit status decides), CTest `core.experiment_coverage` with
`MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>`; run directly against the prototype binaries
(`C:/GIT/MidiGenesis-tmp/build-proto-2f2b53476/bin`) since this feature does no native build.

**Target Platform**: Windows x64 of record; the module is portable Python (Linux/macOS name the binaries without
`.exe`, as review_evidence already does).

**Project Type**: CLI experiment tooling.

**Performance Goals**: expected-lane reads add at most one `chart-extract` per playable track per touched section (about
0.05 s each on the dev fixture), done once per run after scoring.

**Constraints**: no change to existing result fields, scores, rankings or exit codes (FR-011); no new hashing code
(FR-010); short call sites in morph.py and experiment.py, which other agents (MG-3641, MG-3644 follow-ups) also edit.

**Scale/Scope**: up to 50 Morph settings or 256 experiment choices per run; up to 4096 changed events per request.

## Constitution Check

| Principle | Check |
|-----------|-------|
| I Native toolchains | Pass: no native change; Python is the approved experiment-pipeline exception. |
| II Offline, deterministic core | Pass: no network; mg_core untouched; receipts are deterministic for the same rows (sorted lanes and ids). |
| III Modular, optional integrations | Pass: reads only the existing CLI; no downloads. |
| IV Verified MIDI correctness | Pass: MIDI is only read through the existing reader. |
| V Proportionate verification | Pass: focused test with the five required fixtures plus one real Morph call; states what ran. |
| VI Honest claims | Pass: the feature exists to stop untested leads being reported as tested; no quality claims. |
| VII Provenance, privacy | Pass: fixtures are dev charts only; no private songs; the holdout guard in `review_evidence.safe` applies to every path. |
| Workflow | Pass: full Spec Kit workflow in this folder. |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/3647-mg-3647-morph-experiment-coverage-receipts/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/coverage-receipt.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/review/
├── coverage.py                 # new: records, receipt, expected lanes, merge CLI
├── morph.py                    # call site: records + receipt in the result, --coverage-out, stderr summary
├── experiment.py               # call sites: requested counts per choice, coverage.json and summary on save
└── tests/coverage_test.py      # new: five fixture cases, merge, one real Morph run
tests/cli/CMakeLists.txt        # register core.experiment_coverage
```

**Structure Decision**: one new module beside the existing review modules; the two tools import it.

## Design

1. `coverage.requested(changes, lane, section)`: count the fields a list of supplied changes asks for (pitch/octaves →
   pitch; start* → onset; release*/duration → duration; velocity*/accent_from → velocity; policy, select or other keys →
   `other`) per (lane, section). A replace request counts its notes under `replace` per lane.
2. `coverage.record(id, requested, row, lead, outcome=None, reason=None)`: from a review row (`evidence` blocks with
   `lane`, `section`, `events[].changed_fields`, `events[].id`, `omissions[].id`, `added`, `removed`), derive changed
   counts; scored = changed when the row has scores; accepted = changed when the row is eligible (and, in experiments,
   its acceptance verdict is a strict pass where acceptance ran). Outcome: given outcome, else `refused` for a row without
   scores, `no-op` when nothing changed, `tested` otherwise. Lead: changed events and omissions of the lead lane give ids;
   added notes give a count.
3. `coverage.expected(cli, chart, dialect, sections)`: export the parent MIDI to a temp folder, list tracks with notes,
   extract each in each touched section with `--boundary-policy preserve`; record lane code, notes and locked counts;
   empty sections are skipped; other errors become `unknown` entries.
4. `coverage.receipt(records, expected, lead, parent_sha256)`: arm kind, tested and changed lanes, accounting, status,
   totals, `lead_tested`, summary line and the receipt hash (`review_evidence.fingerprint`).
5. `coverage.merge(receipts)` and `python coverage.py merge A.json B.json --out ARM.json`.
6. morph.py: build a record per setting row (requested from the setting's changes; applicable = requested), plus untested
   records for the skipped strategies and the observation-only and no-distinct-settings exits; attach `coverage` to the
   result; write `--coverage-out`; print the summary on stderr.
7. experiment.py: `readback` keeps the row's evidence-derived change summary (no evidence copy); `save` builds records
   from rows and choices and writes `coverage.json` plus `report["coverage"]`; main prints the summary on stderr.

## Complexity Tracking

None.
