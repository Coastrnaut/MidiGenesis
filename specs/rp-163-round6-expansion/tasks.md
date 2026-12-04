---

description: "Task list for RP-163 Round 6 expansion"
---

# Tasks: RP-163 Round 6 expansion: fully autonomous features, scriptable studio CLI, evidence release

**Input**: Design documents from `specs/rp-163-round6-expansion/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/README.md

**Tests**: the validator (`docs/lab/round6/tools/validate_round6.py`) and scratch checks are the acceptance tests.
Scratch dir: `C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-rp163/`.

## Phase 1: Setup

- [X] T001 Confirm every block in docs/lab/round6/tools/blocks/ imports (a9_agent_session_harness.py included only if it imports; never edited) and record the block list in specs/rp-163-round6-expansion/status.md

## Phase 2: Foundational

- [X] T002 Render the artefacts with `python -I docs/lab/round6/tools/build_proposal.py` (writes docs/lab/round6/ledger-proposal.json, prompts.md, experiments-r6.md, round6-plan.md)
- [X] T003 Run `python -I docs/lab/round6/tools/validate_round6.py`; on errors, fix only clear defects in docs/lab/round6/tools/blocks/*.py (not a9) and re-run until `errors: 0`

## Phase 3: User Story 1 - meaningful expanded Round 6 (P1)

**Independent test**: feature count > 60; every present theme has a feature; gapped reasons covered = total; plan names the evidence release.

- [X] T004 [US1] Scratch check (sk-rp163/check_counts.py) over docs/lab/round6/ledger-proposal.json: feature count > 60, experiment count, every theme in `themes` has >= 1 feature, kinds breakdown; docs/lab/round6/prompts.md has one section per feature with 8 `/speckit-` prompts (FR-005)
- [X] T005 [US1] Check docs/lab/round6/round6-plan.md summary counts (features, experiments, themes, batches) equal the rendered proposal and the deliverable section names the producing feature

## Phase 4: User Story 2 - full autonomy (P1)

**Independent test**: 100% features cost offline, blocker null, real_validation not_applicable; all experiment cost classes offline.

- [X] T006 [US2] Scratch check in sk-rp163/check_counts.py: count features with cost != offline, blocker != null, owner-run wording, and paid/live arms not phrased as optional extension in docs/lab/round6/ledger-proposal.json (expect 0)

## Phase 5: User Story 3 - scriptable studio CLI (P1)

**Independent test**: every experiment feature reaches R6-061.

- [X] T007 [US3] Scratch check in sk-rp163/check_counts.py: every kind=experiment feature has R6-061 among transitive predecessors; docs/lab/round6/round6-plan.md contains "Scriptable studio CLI"

## Phase 6: User Story 4 - verified sources (P2)

**Independent test**: 10/10 DOIs resolve with matching first author and year.

- [X] T008 [US4] Sample 10 DOIs (first DOI per present block in filename order, topped up from docs/lab/round6/tools/r6_*.py) into sk-rp163/dois.json
- [X] T009 [US4] Query each at https://api.crossref.org/works/<doi> (DataCite fallback; DOI only, generic client name; never OpenAlex) via sk-rp163/spotcheck.py; record doi, block, cited author/year, registry author/year, verdict
- [X] T010 [US4] Fix any verified-wrong DOI in docs/lab/round6/tools/blocks/*.py (not a9) and re-render; report unresolved ones

## Phase 7: Polish & cross-cutting

- [X] T011 Add RP-163 to docs/lab/round6/ledger.json (keys as RP-162: id, title, kind, priority, acceptance, status "implemented_awaiting_review", evidence, blockers, spec, progress), update `current` and append a history line; validate JSON
- [X] T012 Write specs/rp-163-round6-expansion/status.md (skills run, checklist counts, validator output, spot-check table, files changed, persist step skipped)
- [X] T013 Quality-gate scan of changed files (no attribution lines, no banned words) across specs/rp-163-round6-expansion/ and docs/lab/round6/, and `git status --short` boundary check: no change by RP-163 under src/, CMake files, tests/, .autonomy/, docs/lab/paper/ or blocks/a9_agent_session_harness.py (FR-010)

## Dependencies

T001 -> T002 -> T003 -> {T004..T007 (same scratch script), T008 -> T009 -> T010} -> T011 -> T012 -> T013.
US1-US3 share one scratch script (sequential); US4 is independent of US1-US3 after T003.

## Parallel example

T008-T009 (network spot-check) can run while T004-T007 run.

## Implementation strategy

MVP = Phases 1-3 (rendered, validated, counts). Then autonomy and CLI checks, then sources, then ledger and status.
