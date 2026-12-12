# Tasks: Live engineering docs in backlog words (MG-1194)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/wording-rules.md](contracts/wording-rules.md), [quickstart.md](quickstart.md)

Evidence folder: `specs/1194-mg-1194-live-engineering-docs-in-backlog-words/evidence/` (called `evidence/` below).
Tests run through the test token at below-normal priority. Markdown only; CLAUDE.md is never edited.

## Phase 1: Setup (before evidence)

- [ ] T001 Write `evidence/untouched.tsv` (columns `path blob_before blob_after`) with the blob hashes of `docs/lab/engineering/autocreator.md`, `release/final-reconciliation.json`, `release/final-reconciliation.md`, `release/final-reconciliation-scope.md`, `release/release-readiness.json`, `release/quality-gate.json`, `backlog/coverage-index.tsv`, `docs/metrics/metric-registry.json`, every `docs/cli/schema/*.json`, `docs/mcp/tool-catalog.md` and `CLAUDE.md`
- [ ] T002 Write `evidence/validate-before.txt` (`mg_ledger validate` stdout, stderr, exit code) and `evidence/area.tsv` (columns `path group before after`, the 17 area files with their live-line counts from `mg_repo_check round-wording --inventory`)

## Phase 2: User Story 1 - current work and feature backlog (P1)

**Independent test**: area live lines equal kept-lines rows; `docs.links` passes.

- [ ] T003 [P] [US1] Reword the public docs `README.md`, `docs/cli/README.md`, `docs/mgl/README.md`, `docs/mgl/grammar/versioning.md`, `docs/guides/engines.md` by `contracts/wording-rules.md` (date or MG id first, then "current work" or "feature backlog")
- [ ] T004 [P] [US1] Reword the living prose of `docs/lab/engineering/README.md` and `docs/lab/engineering/steer.md`, keeping quotes, dated entries, branch names and dated paths
- [ ] T005 [P] [US1] Reword the living prose of `docs/lab/engineering/backlog.md` and `docs/lab/engineering/backlog/backlog.md`, keeping owner quotes and dated entries
- [ ] T006 [P] [US1] Reword only the introduction of `docs/lab/engineering/backlog/plan.md` (every `#### MG-NNNN` allocation entry kept byte for byte) and the explanation in `docs/lab/engineering/backlog/claude-md-proposal.md` (proposed CLAUDE.md text kept)
- [ ] T007 [P] [US1] Reword the runbooks `docs/lab/engineering/process/regression-and-ci.md`, `docs/lab/engineering/security/security.md`, `docs/lab/engineering/release/packaging.md`, `release/release-readiness.md`, `release/release-readiness-gate.md`, `release/offline-regression.md`
- [ ] T008 [US1] Write `evidence/kept-lines.tsv` (columns `path line reason owner`; reasons `quoted`, `dated-entry`, `allocation-record`, `dated-path`, `branch-name`, `ledger-key`, `test-name`, `command-name`, `plan-id`, `generated`, `other-meaning`; owners `MG-1165`, `MG-1191`, `MG-1195` or `-`) from the inventory of the 17 area files; any further file the inventory finds goes into `evidence/notes.md`, not into the area

## Phase 3: User Story 2 - records, quotes and data untouched (P1)

**Independent test**: `untouched.tsv` rows equal; validate identical.

- [ ] T009 [US2] Fill the `blob_after` column of `evidence/untouched.tsv` (all equal) and write `evidence/validate-after.txt` (identical to `validate-before.txt`)

## Phase 4: Polish

- [ ] T010 Through the test token run `ctest --preset windows-msvc-release -R "^(governance|docs)\.|^mcp\.tool_catalog_current$" -j 8` (`docs.links` and `governance.no_round_wording` included); fill the `after` column of `evidence/area.tsv`
- [ ] T011 Lower the area rows with `mg_repo_check round-wording --lower-ratchet` in `docs/lab/history-words/engineering-ratchet.tsv`; run quickstart.md steps 1-5

## Dependencies

T001-T002 before any edit. T003-T007 in parallel (disjoint files), then T008. T009 after US1. T010-T011 last.

## Implementation strategy

One commit for the before evidence, one per rewording task group, one for the after evidence and ratchet.
