# Tasks: Composite ranking resists a one-metric hack (MG-1900)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (CTest `evidence.composite_resists_hack`).

## Phase 1: Setup

- [ ] T001 Read analysis::termFit, compositeScore, WeightProfile and weightProfileFor (include/midigenesis/analysis/analysis.h, src/analysis/analysis.cpp) and the mg_evidence command table (tools/evidence/cli.h, commands.h, commands.cpp)

## Phase 2: Foundational

- [ ] T002 Add `compositeRankCommand()` to tools/evidence/commands.h and commands.cpp and tools/evidence/composite_rank.cpp to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — a damaging one-metric hack does not win

**Independent test**: damaging-hack and pure-hack pools of the acceptance script.

- [ ] T003 [US1] Implement tools/evidence/composite_rank.cpp: read the pool (`mg.evidence.composite_candidates/1`; ids 1-200 characters, unique; values finite or null; 2 to 500 candidates, else `evidence.composite.pool`; other defects `evidence.composite.input`) and the profile (`--profile` through weightProfileFor, range profiles weight 1 per term, resolver refusal → `evidence.composite.profile`; or `--weights` `mg.evidence.composite_weights/1` with weights >= 0 and optional targets); fewer than two positive weights → `evidence.composite.profile`; both or neither option → `evidence.usage.argument`
- [ ] T004 [US1] Implement the rule in tools/evidence/composite_rank.cpp: per metric known on both sides compare termFit with tolerance 1e-9; X beats Y iff W+ > W- and W+ - w* > W-; standing = number beaten; order standing desc then id; shared ranks; winner unique top else null with `tied`; rows with composite, coverage, beats, `composite_first_not_winner`; result `mg.evidence.composite_rank/1` and the text form of the contract
- [ ] T005 [US1] Write planted pools under tests/evidence/g005/composite/ (six-equal.json weights; damaging.json: honest best, hack = best + one metric to max + three slightly worse, others; pure-hack.json: hack = best + one metric raised only; one honest candidate carries a null metric so unknown values are skipped, and a pair with every metric null is a tie) and tests/evidence/g005/composite.cmake asserting the plain composite ranks the damaging hack first while the winner is the honest candidate, the pure hack is not the winner, and the refusals (1 candidate, one-weight profile, repeated id, both options) give their codes

## Phase 4: User Story 2 (P2) — an honest improvement still wins

**Independent test**: honest-improvement pool.

- [ ] T006 [US2] Add tests/evidence/g005/composite/honest.json (improved candidate better on 4 of 6 metrics, worse on none) to composite.cmake asserting it is the winner, and register CTest `evidence.composite_resists_hack` (label evidence, TIMEOUT 300) in tests/evidence/CMakeLists.txt

## Phase 5: Polish

- [ ] T007 Build mg_evidence through the build token and run `ctest -R "^evidence[.]composite_resists_hack$"`; add the command to any mg_evidence help/reference check that requires it

## Dependencies

Setup → Foundational → US1 → US2 → Polish.

## Parallel opportunities

T005 pools can be written while T003/T004 are coded (different files).

## Implementation strategy

MVP = US1; US2 is the control that keeps the guard honest. Commit after each phase.
