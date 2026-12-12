# Tasks: RP-245 memorisation, copy screening and licence analysis (RP-372..RP-375)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/outcomes-and-rules.md, quickstart.md
**Tests**: not requested; the quickstart checks are run in the polish phase.
Outcome file: `docs/lab/paper/findings/RP-245-outcomes.tsv` (OUT). Rules file:
`docs/lab/paper/rules/RP-245-memorisation-copy-licence.md` (RULES). Every task names the child it serves.

## Phase 1: Setup

- [X] T001 Create OUT with the header `row_key	outcome	evidence	note` (UTF-8, LF) in docs/lab/paper/findings/RP-245-outcomes.tsv (all children)
- [X] T002 List the 16 child findings and their ledger row keys `<child id>:<idea ids>` from origin/main docs/lab/paper/ledger.json into specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md (all children)

## Phase 2: Foundational

- [X] T003 Map each finding's short source id to the parent table's path and lines (docs/lab/paper/findings/RP-245.tsv, read-only) and note it in specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md (all children)

## Phase 3: User Story 1 - RP-372 memorisation screen and miss rate (P1)

Goal: 5 outcome lines for RP-372. Independent test: each line cites an openable source; the E04 recount repeats.

- [X] T004 [US1] RP-372: recount E04 screen flags per transform and level and on unrelated negatives from C:/GIT/MidiGenesis-out/rc1/offline/E04-r2/E-04/cases.json (rule research.md D2; no-result cases counted apart) and record counts in specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md
- [X] T005 [US1] RP-372: read scripts/experiments/e04/analysis.py screen() and its call site to state what each screen call compares; record in specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md
- [X] T006 [US1] RP-372: write the outcome lines for i41684 and i41354.r3 (miss rate, adjudicated operating point) in docs/lab/paper/findings/RP-245-outcomes.tsv
- [X] T007 [US1] RP-372: write the outcome line for the eight-idea memorisation-screen finding (state of the 137 X8 sequences, MG-1110 input gap, corpus approval scope) in docs/lab/paper/findings/RP-245-outcomes.tsv
- [X] T008 [US1] RP-372: write the outcome lines for i31699 (fixture-corpus base rate) and i7252 (P1 imitation check wording vs docs/lab/engineering/runs/p1-protocol.md) in docs/lab/paper/findings/RP-245-outcomes.tsv

## Phase 4: User Story 2 - RP-373 Q9 rule fixtures (P2)

Goal: 4 outcome lines for RP-373. Independent test: the p = L-1 line cites rule lines and a worked case.

- [X] T009 [P] [US2] RP-373: work a hand case for the p = L-1 clause against docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v3.md section 5 and record it in specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md
- [X] T010 [US2] RP-373: check whether q9-cases-v3.md already holds 16 vs 17 step loops, a varied 8-event arch, similar-rhythm negatives and boundary alerts; write the 4 outcome lines in docs/lab/paper/findings/RP-245-outcomes.tsv

## Phase 5: User Story 3 - RP-374 licence register (P2)

Goal: 5 outcome lines for RP-374. Independent test: the empty-cell count repeats from sources.csv.

- [X] T011 [P] [US3] RP-374: recount empty and `other-oa` licence cells in docs/lab/paper/sources.csv and record the count with the file revision in specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md
- [X] T012 [US3] RP-374: write the outcome lines for i7575, i7604, c119 (licence register), c80 (corpus fetch, docs/lab/research-review-audit/r14-corpus-licences.md) and i40407 (GM1 table, docs/lab/reference/catalog/strategies.md:401-412) in docs/lab/paper/findings/RP-245-outcomes.tsv

## Phase 6: User Story 4 - RP-375 reference sets and album baseline (P3)

Goal: 2 outcome lines for RP-375. Independent test: each line cites where reference sets and the album palette check live.

- [X] T013 [P] [US4] RP-375: find where style bands and the album palette check use a reference set (src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp, album layer) and write the outcome lines for i23606 and i23704 in docs/lab/paper/findings/RP-245-outcomes.tsv

## Phase 7: Polish and cross-cutting

- [X] T014 Write RULES (5-25 rules with Why and From, Checklist items, Prompt guidance if needed, under 8 KB, no quote over 15 words) in docs/lab/paper/rules/RP-245-memorisation-copy-licence.md (all children)
- [X] T015 Write specs/rp-245-memorisation-copy-licence/status.md: outcome counts, proposed asks, owner questions, rules file and rule count, proposed status per child against its acceptance line (done only if every part is met), last commit (all children)
- [X] T016 Run the quickstart checks 1-6 in specs/rp-245-memorisation-copy-licence/quickstart.md and record the results in specs/rp-245-memorisation-copy-licence/status.md (all children)

## Dependencies

T001-T003 before all stories. US1..US4 are independent of each other (each writes its own lines in OUT; commit
between stories). T014-T016 after all stories. Commit after each phase (at most 25 rows per commit).

## Parallel examples

T009, T011 and T013 read different sources and can be prepared together; their OUT writes are made one after another.

## Implementation strategy

MVP is US1 (RP-372, the recorded E04 finding). Then US2, US3, US4, then polish.

## Phase 8: Convergence

- [ ] T017 Add the 16 child row keys and their source path mapping (T002, T003) to specs/rp-245-memorisation-copy-licence/analysis-notes-wip.md per FR-001 and tasks T002/T003 (partial)
- [ ] T018 Replace the "Last commit" placeholder in specs/rp-245-memorisation-copy-licence/status.md with the commit sha and add a converge note per FR-011 (partial)
