# Tasks: A brief in another mode is never called a missed key

**Input**: plan.md, spec.md, research.md

## Phase 1: User Story 1 - No false miss

- [ ] T001 [US1] Add the modal cases to `tests/core_standalone/requested_key_check.cpp` (brief check, plan check, asks, card, section) and `tests/core_standalone/findings_check.cpp` (V1 and V2)
- [ ] T002 [US1] Add the rule V2 in `include/midigenesis/analysis/brief_adherence.h` and `src/analysis/adherence/adherence_instrument.cpp`
- [ ] T003 [US1] Word it in `src/analysis/analysis.cpp`, `src/analysis/adherence/brief_parse.cpp`, `src/analysis/adherence/structure_adherence.cpp` and `src/analysis/findings.cpp`
- [ ] T004 [US1] List it as not judged in `src/shell/adherence_card.cpp`
- [ ] T005 [US1] Build; the key and adherence tests pass

**Order**: as listed.
