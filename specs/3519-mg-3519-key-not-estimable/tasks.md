# Tasks: Key is "cannot be estimated" when no pitched note sounds

**Input**: spec.md, plan.md, research.md, quickstart.md

## Phase 1: User Story 1 and 2 - the adherence reports (P1)

- [ ] T001 [US1] [US2] In src/analysis/analysis.cpp promptAdherence: compute the notes-only estimate; undefined -> declared text + " (declared; from the notes the key cannot be estimated (<cause>))" or "not run: the key cannot be estimated (<cause>)" with satisfied false when no key is declared; defined -> unchanged bytes (FR-001, FR-004, FR-005)
- [ ] T002 [US1] [US2] In src/analysis/adherence/adherence_instrument.cpp adherenceInstrumentJson: undefined notes-only estimate -> key field actual "cannot be estimated (<cause>)", margin null, pass null; realised_key key = wording, confidence null; undefined shipped -> shipped key = wording, confidence null; undefined and no declared key -> declared_key null; defined -> unchanged (FR-002, FR-003, FR-005, FR-007)

## Phase 2: User Story 3 - every surface (P2)

- [ ] T003 [US3] Write tests/core_standalone/key_not_estimable_check.cpp: empty and drums-only songs (plus a flat one-pitch-class song) through promptAdherence, adherenceInstrumentJson, estimateKeyWith, computeMetrics, chartTerms and actualEventFindings; no "C major", wording present, no pass or distance; a pitched song keeps its defined key (FR-006)
- [ ] T004 [US3] Register core.key_not_estimable in tests/brief_adherence.cmake

## Phase 3: Checks

- [ ] T005 Build Release; run core.key_not_estimable, core.brief_adherence, cli.adherence, cli.r6_studio_adherence, the key estimate and chart analysis tests and `ctest --preset agent-ninja-product`; record results in quickstart.md

## Dependencies

T001, T002 before T003's assertions pass; T004 with T003.
