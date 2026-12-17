---

description: "Task list for MG-3647 coverage receipts"
---

# Tasks: Automatic intended-versus-actual coverage receipts (MG-3647)

**Input**: Design documents from `specs/3647-mg-3647-morph-experiment-coverage-receipts/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/coverage-receipt.md

**Tests**: requested by the spec (FR-009, AC-6): one test file, registered in CTest.

## Phase 1: Setup

- [x] T001 Confirm the prototype binaries (`midigenesis.exe`, `mg_evidence.exe`) in `C:/GIT/MidiGenesis-tmp/build-proto-2f2b53476/bin` answer `chart-extract` and `review-serve` on the funk-002 dev fixture `tests/fixtures/chart/funk-002.mgchart` (no native build in this feature)

## Phase 2: Foundational (coverage module)

- [x] T002 Create `scripts/experiments/review/coverage.py` with `FIELDS`, `requested(changes, lane, section)` (pitch/octaves → pitch; start* → onset; release*/duration → duration; velocity*/accent_from → velocity; anything else → `other`; replace → `replace` per lane) and `record(id, requested, row, lead, outcome=None, reason=None)` per data-model.md ("Only `tested` records add to changed, scored and accepted totals"; "A scored row with no changed event is `no-op`; a row without scores is `refused` unless the caller names another outcome")
- [x] T003 Add `expected(bin_dir, chart, dialect, sections)` to `scripts/experiments/review/coverage.py`: export the parent MIDI to a temp folder, list tracks with notes, `chart-extract --track NAME --section S --boundary-policy preserve`, record lane, track, section, notes, locked, eligible; empty sections skipped; other errors → `unknown` with the error; tracks with notes outside the sections → `other_lanes`
- [x] T004 Add `receipt(records, expected, lead, parent_sha256, sections)` and `summary` to `scripts/experiments/review/coverage.py` per data-model.md and contracts/coverage-receipt.md (arm kind, tested and changed lanes, accounting, untested, totals, status, `lead_tested`, summary line, `sha256` via `review_evidence.fingerprint`), sorted for a stable hash (FR-012)
- [x] T005 Add `merge(receipts)`, `write(path, receipt)` (canonical indent1 via `review_evidence.canonical`) and the `merge` command line to `scripts/experiments/review/coverage.py`

## Phase 3: User Stories 1-3 - records, untested outcomes and LEAD-NOT-TESTED in both tools (P1)

**Goal**: every Morph setting and experiment choice yields a record; the summary flags an untouched lead.
**Independent Test**: `tests/coverage_test.py` fixture cases.

- [x] T006 [US1] In `scripts/experiments/review/morph.py`: build records for each scored setting row (requested from the setting's changes, applicable = requested), untested records for `audit["skipped"]` strategies (disabled/incompatible → unsupported; field locked → refused; no change → no-op) and for the observation-only and no-distinct-settings exits; attach `coverage` `{summary, receipt}` to the result; add `--coverage-out`; print the summary on stderr
- [x] T007 [US2] In `scripts/experiments/review/experiment.py`: keep the evidence-derived change summary of each row in `readback` (lead passed in from `compare`), build requested counts per choice, compute expected lanes once per run, and on every `save` write `coverage.json` in the workspace and `report["coverage"]`; print the summary on stderr in `main`
- [x] T008 [US3] Map experiment row states to outcomes in `scripts/experiments/review/experiment.py` call site: invalid → refused (or empty-scope when the reason names empty section notes), failed → failed, pending → pending, skipped → no-op with its reason, alias → not recorded separately, acceptance not a strict pass → not accepted

## Phase 4: User Story 4 - receipts and arms (P2)

- [x] T009 [US4] Write `scripts/experiments/review/tests/coverage_test.py`: fixture rows for lead changed, lead untouched, empty scope, no-op and refused; single-lane INCOMPLETE with missing lanes; merge to COMPLETE; merge refusal for different parents; all-part arm lists changed lanes; one real Morph run on funk-002 (BASS edited, CLAV lead) showing LEAD-NOT-TESTED and the expected lanes
- [x] T010 [US4] Register `core.experiment_coverage` in `tests/cli/CMakeLists.txt` like `core.review_queue_unit` (`${MG_EXPERIMENT_PYTHON} -I -B`, `ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:midigenesis>"`, TIMEOUT 300)

## Phase 5: Polish

- [x] T011 Run `python -I -B scripts/experiments/review/tests/coverage_test.py` with `MG_BIN_DIR` set to the prototype bin, plus the existing `tests/test_queue.py` and `tests/card_test.py` that import the touched modules; record results in the drop note
- [x] T012 Update `scripts/experiments/review/tests/entry_points.expected.json` if the entry-point test lists command-line options of morph.py/experiment.py or the new coverage.py command

## Dependencies

T001 → T002 → T003, T004 → T005 → T006, T007, T008 → T009 → T010 → T011, T012. T006 and T007 touch different files
and can run in parallel after T005.

## Implementation Strategy

MVP: T002-T006 (Morph records and LEAD-NOT-TESTED), then the experiment call site, then the test and the CTest entry.
Ship the branch to the lead as soon as T011 passes; finish converge afterwards.

## Phase 6: Convergence

- [x] T013 Add a Morph `--edits` (supplied bundles) case to `scripts/experiments/review/tests/coverage_test.py`: one BASS morph change and one CLAV bundle with lead CLAV give two tested records and a tested lead, per FR-001 and FR-009 (partial)
