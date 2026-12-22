# Tasks: MG-1116 Citations check sources (F43-D2)

**Input**: specs/1116-mg-1116-citations-check-sources/ (spec, plan, research, data-model, quickstart)
**Tests**: requested (spec test map). Start: after the experiments end; MG-1099 and MG-1017 recorded.

## Phase 1: Setup

- [X] T001 Confirm the start conditions (experiments ended, MG-1099 and MG-1017 recorded); note the base SHA _[experiments ended (research ruling 175); MG-1099 and MG-1017 are not recorded pass: disjoint files, divergence noted in the hand-back; base a1369a447 (baseline-recount.json)]_
- [x] T002 On the base commit, save the current recount output to tests/fixtures/citations/baseline-recount.json (`{ "base", "perReason", "countedLinks", "provenanceGated", "sourcesJson", "sourcesMdLine" }`, base = 40-hex SHA); record sha256 of the 10 paths `integrate.py` writes

## Phase 2: Foundational

- [ ] T003 Tests first: add `governance.r8_citations_rule_parity` in tests/r6/paper/citations/citations.cmake (C++ rule vs baseline-recount.json and every planted fixture under tests/r6/paper/citations/fixtures/, "key order ignored"; hashes the 10 written paths before and after) and `governance.r8_citations_readers` (no hit of `docs/lab/paper/tools/integrate.py` or `docs/lab/paper/SOURCES.md` in tests, tools, scripts, cmake, .github); both fail before the port _[governance.r8_citations_rule_parity is written; governance.r8_citations_readers does not exist and is parked with T010]_

## Phase 3: User Story 2 - Counting rule in C++ (P1)

- [x] T004 [US2] Port `countable`, `review_order` and the revision >= 3 provenance gate from docs/lab/paper/tools/integrate.py (read, never run) into tools/evidence/sources.cpp and tools/evidence/sources.h as `mg_evidence sources recount --paper <dir> [--pin <commit>]`
- [X] T005 [US2] Run `governance.r8_citations_rule_parity` -> 0 differences; on any difference stop and report the reason id to research (feature does not land) _[governance.r8_citations_rule_parity passed 2026-12-22, slot-1: 0 differences]_

## Phase 4: User Story 1 - Same counted links from new sources (P1)

- [X] T006 [US1] Inputs: read `sources.md`/`assertionoutline.md` when the merged topic files exist, else the old paths by `git show <commit>:<path>` with sha256 check (source pins `{ path, commit, sha256 }`), in tools/evidence/sources.cpp _[done by T013: old paths read by git show <commit>:<path> with a sha256 per file (paper-pins.json); the topic-file reader follows MG-1121]_
- [ ] T007 [US1] Switch `governance.r6_citations_recount` in tests/r6/paper/citations/citations.cmake to the C++ recount compared with baseline-recount.json; make `recount` in scripts/experiments/citations.py a thin call with no import of integrate.py _[C++ half done (T015: governance.r6_citations_recount is the C++ recount on the pinned source vs baseline-recount.json); open: citations.py still loads integrate.py, because it is the parity oracle of governance.r8_citations_rule_parity until research retires integrate.py (MG-1121, MG-3446 order)]_
- [X] T008 [US1] Run `governance.r6_citations_(recount|keys|cache_hashes|source_pins)` -> pass _[governance.r6_citations_recount passed 2026-12-22, slot-1; the keys and cache checks run inside the same mg_evidence sources check; governance.r6_citations_keys/cache_hashes/source_pins were retired by Phase 2 D3 with the Python harness]_

## Phase 5: User Story 3 - SOURCES.md to sources.md (P2)

- [ ] T009 [US3] `git mv docs/lab/paper/SOURCES.md docs/lab/paper/sources.tmp.md`, then `git mv docs/lab/paper/sources.tmp.md docs/lab/paper/sources.md` (bytes unchanged); change every reader in the same change; rename test fixture copies only if the new reader expects `sources.md`, bytes unchanged _[parked: research owns the file and its generator (MG-1121)]_
- [ ] T010 [US3] Run `governance.r8_citations_readers` -> pass _[parked with T009]_

## Phase 6: User Story 4 - integrate.py writes nothing (P2)

- [X] T011 [US4] Compare the 10 written paths' sha256 with T002's record after all tests -> unchanged (assertionoutline.md included) _[governance.r8_citations_rule_parity hashes the 10 paths before and after; passed 2026-12-22, slot-1]_

## Phase 7: Polish

- [X] T012 Targeted tests: feature tests, `^(governance|docs)\.`, tests/r6/paper/citations and tests/evidence/sources suites; hand-back note to research (rename done, readers moved, integrate.py untouched) _[feature tests passed 2026-12-22, slot-1; research note in the hand-back]_

## Dependencies

T001 -> T002 -> T003 -> US2 (T004-T005) -> US1 (T006-T008) -> US3 (T009-T010) -> US4 (T011) -> T012.

## Implementation strategy

MVP: US2 + US1 (rule parity and the recount switched); the rename follows in the same change.

## Implementation notes

T006-T010 are parked (implement-start.md). T004 was delivered by MG-1017. T003/T011 compare the two rules live on the
real paper; the planted fixtures are covered by evidence.r8_sources_equivalence.

## Phase 8: Convergence

- [X] T013 Add a pinned-source input to `mg_evidence sources check` (`--paper-pins FILE --root DIR`, the file naming the commit and path): every paper file is read as `git show <commit>:<path>/<rel>` and its sha256 must equal its row in the pins file; a mismatch, an unpinned read or an absent commit is refused with exit 5 (kExitValidation) and code `sources.validation.pin`; never a working-tree fallback per FR-002, US1/AC2 (missing) _[tools/evidence/sources.cpp --paper-pins FILE --root DIR; passed 2026-12-22, slot-1]_
- [X] T014 Record the pins file tests/fixtures/citations/paper-pins.json (`schema mg.sources_paper_pins.v1`, commit a1369a447 = the baseline base, one `{ path, sha256 }` per file the check reads) per FR-002, SC-001 (missing) _[tests/fixtures/citations/paper-pins.json, 151 files at a1369a447, sha256 of the committed blobs]_
- [X] T015 Register `governance.r6_citations_recount` as the C++ recount on the pinned source compared with tests/fixtures/citations/baseline-recount.json (counted links, per reason, provenance-gated, sources.json and SOURCES.md summaries), with planted cases (one changed pin refused, one changed baseline value seen) per SC-001, FR-003 (missing) _[tests/r6/paper/citations/recount_pinned.cmake: 392 counted links, 392 provenance-gated, 80 reasons equal the baseline; changed pin and unpinned read refused (exit 5); passed 2026-12-22, slot-1]_
- [X] T016 Register `governance.r8_citations_rule_parity` again (tests/r6/paper/citations/rule_parity.cmake, retired by Phase 2 D3 cf1b87619f) and list both names in tests/gate_scope.cmake per SC-002, SC-003 (missing) _[tests/r6/paper/citations/citations.cmake, MG_GATE_GOVERNANCE; passed 2026-12-22, slot-1]_
- [X] T017 Leave `scripts/experiments/citations.py`'s integrate.py loading (T007 second half), the SOURCES.md rename (T009, T010) and the integrate.py/build_sources.py retirement in the ledger acceptance to research's merge (MG-1121, research-owned files, MG-3446 order); record them as open in the hand-back per FR-004, FR-006, SC-004 (partial) _[recorded in the hand-back as open for research's merge]_
