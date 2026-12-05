# Tasks: Stale script instructions in research-owned docs (RP-181)

**Input**: spec.md, plan.md, research.md (D1-D5), data-model.md, contracts/decisions.md, quickstart.md
**Tests**: none requested beyond the quickstart checks.

## Phase 1: Setup

- [X] T001 Write the offline pre-classifier `out/rp181/rp181_classify.py` (`python -I`, gitignored): read the scan list `out/rp181/docs-lab-stale-refs-research.txt`, re-read each line at eac7a8875, mark protected (research D4 paths, `*.json`/`*.jsonl`/`*.csv`, tool code), gone (script no longer on the line) and clear history (table rows, past tense, inventory/profile/survey files), mark the rest `candidate`; write `out/rp181/decisions.json` per contracts/decisions.md and a `--check` mode (one class per line, sum = scan total)

## Phase 2: Foundational

- [X] T002 Build the successor map `out/rp181/successors.json` from `docs/lab/process/cpp-tooling-renames.md`, `tests/repo_check/parity/*.json` and the specs named there at origin/main 2a5a225ee, plus MG-869 (e9bd49e26) for gate, slot and owner scripts; each entry: old path, successor, drop-in yes/no (spec FR-002 definition), feature id

## Phase 3: User Stories 1 and 2 (P1) - instructions updated, history kept

Goal: every candidate line is decided; instructions name a successor or retirement; history is untouched.
Independent test: quickstart steps 2 and 3 for the group's files.

- [X] T003 [P] [US1] Review and edit candidates in `docs/lab/round6/**` (research-owned) per spec D1/D3; record decisions in `out/rp181/decisions-round6.json`
- [X] T004 [P] [US1] Review and edit candidates in `docs/lab/process/**`; record in `out/rp181/decisions-process.json`
- [X] T005 [P] [US1] Review and edit candidates in `docs/lab/eng-support/**`; record in `out/rp181/decisions-eng-support.json`
- [X] T006 [P] [US1] Review and edit candidates in all other research-owned `docs/lab/**` paths (not `docs/lab/engineering/**`); record in `out/rp181/decisions-other.json`

## Phase 4: User Story 3 (P2) - auditable report

- [X] T007 [US3] Merge group decisions into `out/rp181/decisions.json`; run `rp181_classify.py --check`
- [X] T008 [US3] Write `docs/lab/process/stale-script-refs-rp181.md` per contracts/decisions.md (summary, rules, per-file table, updated and noted lines)

## Phase 5: Polish

- [X] T009 Run the quickstart checks: byte identity of history/protected lines against eac7a8875, successor existence on origin/main, `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`
- [X] T010 Update `docs/lab/paper/ledger.json` RP-181 (done, evidence), `specs/rp-181-stale-script-refs/status.md`, tick tasks, run /speckit-converge, commit and push

## Dependencies

T001 → T002 → T003-T006 (parallel, disjoint files) → T007 → T008 → T009 → T010.

## Parallel example

T003, T004, T005 and T006 run as four agents at once; each edits only its own paths and writes only its own decisions
file.

## Implementation strategy

MVP is US1+US2 for `docs/lab/round6` and `docs/lab/process` (most lines); the report closes the feature.

## Implementation notes (2026-12-05)

- T003 ran as two agents (`decisions-round6-tools.json` 197, `decisions-round6-docs.json` 190); T005 and T006 ran as one
  agent (`decisions-eng-support-other.json` 50: 49 eng-support plus `docs/lab/paper/baseline.md:22`); T004 408.
- All 845 non-protected lines were history; no document was edited. T009: ctest not run (no Release build in the
  research worktree), stated in the report per FR-008.
