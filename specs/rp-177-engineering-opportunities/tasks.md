# Tasks: New engineering directions from the evidence corpus (RP-177)

**Input**: Design documents from `specs/rp-177-engineering-opportunities/` (spec.md, plan.md, research.md,
data-model.md, contracts/opportunity-entry.md, quickstart.md)

**Tests**: no test tasks beyond the deliverable checker (T002), which makes SC-001..SC-008 mechanically checkable.

**Format**: `[ID] [P?] [Story] Description`. Doc-only research feature: no product code, CMake, tests, engineering
specs or MG ids are touched (FR-010).

## Phase 1: Setup

- [x] T001 Create `docs/lab/eng-support/` deliverable stubs and record the tree commit read (research/paper HEAD) at the top of each theme file per contracts/opportunity-entry.md: `docs/lab/eng-support/opportunities-a.md`, `-b.md`, `-c.md`, `-d.md`

## Phase 2: Foundational

- [x] T002 Write the standard-library checker `docs/lab/eng-support/tools/check_opportunities.py` (`python -I`, exit 0/1, prints counts): every `## OPP-NN` block has keys Theme, Novelty, Sources, Code gap, Change, Acceptance test, Size, Placement, Dedup, Constraints, Risks, From, Score; >= 2 source lines with distinct work keys and non-empty locators; every quote "< 15 words"; every `R6-NNN` exists in `docs/lab/round6/ledger-proposal.json`; every backticked `path:line` exists with at least that many lines; Size L lists parts; >= 12 entries whose placement is not `strengthens`; handoff section has exactly 8 `Task:` lines. Also accepts a theme file (`--theme`) and checks >= 4 `## X-NN` candidates with the same keys minus From/Score

## Phase 3: User Story 1 - Ranked list of new, evidence-backed directions (P1)

**Goal**: four theme surveys, then one merged ranked document. **Independent test**: quickstart steps 1-2.

- [x] T003 [P] [US1] Theme agent A (symbolic generation, constraint and search: `src/generators`, `src/theory`, `src/arrange`, `src/composer`, `src/mgl`, `src/evolution`) writes >= 4 candidates to `docs/lab/eng-support/opportunities-a.md` per the contract: read sources (full text only, FR-004), RP-176 `docs/lab/paper/archive/reread-audit/reread-CXX.json` opportunity fields present at run time (listed), red-team files, open literature via the shared throttled OpenAlex client/arXiv/Crossref with queries logged (FR-012), code gap `path:line` with tree, dedup per plan §Dedup method, constraint checks C1-C6, rejected candidates table
- [x] T004 [P] [US1] Theme agent B (LLM agents, tool use, verification, reliability, cost: `src/ai`, `src/mcp`, `src/orchestration`, `src/workspace`) writes >= 4 candidates to `docs/lab/eng-support/opportunities-b.md` with the same rules as T003
- [x] T005 [P] [US1] Theme agent C (evaluation, metrics, listening-free validity, statistics: `src/analysis`, metrics catalogue, `docs/lab/round6/experiments-r6.md`) writes >= 4 candidates to `docs/lab/eng-support/opportunities-c.md` with the same rules as T003
- [x] T006 [P] [US1] Theme agent D (HCI, co-creation, DAW workflow, accessibility, provenance, privacy: `src/gui`, `src/pianoroll`, `src/workspace_qt`, `src/timeline`, `src/export`) writes >= 4 candidates to `docs/lab/eng-support/opportunities-d.md` with the same rules as T003
- [x] T007 [US1] Run `python -I docs/lab/eng-support/tools/check_opportunities.py --theme` on each theme file; return failures to the theme agent or fix sourcing gaps (drop sources not read in full)
- [x] T008 [US1] Lead merge into `docs/lab/eng-support/opportunities.md`: re-scan `docs/lab/paper/archive/reread-audit/` for RP-176 files that arrived after the theme runs and add their opportunity notes as candidates or extra sources; merge cross-theme duplicates (union sources, `From:` lists both ids); renumber as `OPP-NN`; write Summary, Method (inputs read, rule for "read", rubric, dedup rule), Source table (work key, locator, directions, read via)

## Phase 4: User Story 2 - No duplicate of Round 6 reaches engineering as new (P1)

**Goal**: every direction has a verified dedup verdict. **Independent test**: quickstart step 3.

- [x] T009 [US2] Dedup check in `docs/lab/eng-support/opportunities.md`: for every merged direction search name/scope/acceptance/files of all 184 features in `docs/lab/round6/ledger-proposal.json` and `docs/lab/round6/round6-plan.md`, read the 3 nearest in full, write the Dedup table (direction, R6 ids inspected, verdict, reason); move covered items to the "Strengthens Round 6" table with only the new evidence; split partly covered items

## Phase 5: User Story 3 - Directions respect the hard constraints (P1)

**Goal**: 0 constraint violations. **Independent test**: every entry's Constraints line has C1-C6 `ok`; rejected table lists failures.

- [x] T010 [US3] Constraint review of every entry in `docs/lab/eng-support/opportunities.md`: C1 no specialized neural music model/training/tokenizer expansion/distillation; C2 Claude only via official API or MCP, local Qwen optional; C3 core Qt-free and network-free; C4 offline default, consent before any connection; C5 no artist imitation; C6 agent-completable without owner gate. Reformulate or move failures to "Rejected candidates" with the failed check

## Phase 5b: User Story 1 completion - ranking

- [x] T011 [US1] Ranking (completes US1 after dedup and constraint review) in `docs/lab/eng-support/opportunities.md`: score every new direction 0-3 on evidence strength (0.30), novelty (0.20), user value (0.20), feasibility (0.15), testability (0.15) with the anchors of plan §Ranking rubric and one justification line each; order by weighted total, ties by evidence strength, then smaller size, then id

## Phase 6: User Story 4 - Top directions handed to engineering (P2)

**Goal**: handoff ready to send. **Independent test**: 8 `Task:` briefs present.

- [x] T012 [US4] Engineering handoff section in `docs/lab/eng-support/opportunities.md`: top 8 by rank, each `Task: <title>`, Finding (2 sentences), Evidence (work_key + locator, code file:line), Proposed change, Acceptance test, Size, Suggested placement (Round 7 backlog proposal)
- [x] T013 [US4] Run `python -I docs/lab/eng-support/tools/check_opportunities.py docs/lab/eng-support/opportunities.md` to exit 0; spot-check 3 code-gap lines and 3 source locators (quickstart steps 3-5) and record the results in status.md

## Phase 7: Polish

- [x] T014 Write `specs/rp-177-engineering-opportunities/status.md` (state, outputs, checker counts, spot-check results, checklist counts, `git status --short` shows changes only under `docs/lab/eng-support/` and this spec folder (FR-010), what the research lead still does: send the handoff, update `docs/lab/paper/ledger.json` RP-177 evidence, commit)

## Dependencies

- T001 -> T002 -> T003..T006 (parallel) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 (IDs in
  execution order).
- Ranking (T011) runs after dedup (T009) and constraint review (T010) so that only new, clean directions are scored;
  it carries the US1 label because the ranked list is US1's deliverable.
- T003-T006 write disjoint files and need only T001-T002.

## Parallel execution

Launch the four theme agents together (T003, T004, T005, T006), one file each, no shared writes.

## Implementation strategy

MVP = US1 with the checker passing (>= 12 directions). US2 and US3 harden it before anything reaches engineering;
US4 produces the handoff text the research lead sends.
