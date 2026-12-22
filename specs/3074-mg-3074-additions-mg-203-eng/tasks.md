---

description: "Task list for MG-3074"
---

# Tasks: MG-3074 cadence-goal harmony templates and ensemble asserted

**Input**: spec.md, plan.md, research.md, quickstart.md in `specs/3074-mg-3074-additions-mg-203-eng/`

**Tests**: this feature is tests only (FR-001..FR-003).

## Phase 1: Setup

- [X] T001 Confirm the existing `test_orch_lead_composer` cases build and pass in build/windows-msvc-ninja/Release (baseline)

## Phase 2: User Story 1 - harmony matches the narrative role (P1)

**Goal**: AC-1 first half. **Independent test**: slot `harmonyTemplatesByRole`.

- [X] T002 [US1] Add an independent table (role -> major/minor, 4/8-chord romans and cadence) and slot `harmonyTemplatesByRole` in tests/unit/test_orch_lead_composer.cpp: briefs with form intro, verse, chorus, bridge, build, breakdown, climax, outro in a major and a minor key at 120 s and 600 s; per section assert role (type mapping, climax override), cadence, harmony name, the plan document's harmony bars and its single cadence goal; record (role, length) pairs and require all 8 roles in both qualities and statement at both lengths
- [X] T003 [US1] In the same slot, plan the brief in D dorian: no section cadence, no harmony cadence goal, no harmony bar written as a roman numeral; and each section narrative names its cadence in major/minor plans

## Phase 3: User Story 2 - ensemble is profile minus exclusions (P2)

**Goal**: AC-1 second half. **Independent test**: slot `ensembleProfileMinusExclusions`.

- [X] T004 [US2] Add slot `ensembleProfileMinusExclusions` in tests/unit/test_orch_lead_composer.cpp: trance brief roles vs `gen::genreProfiles()` roles minus "track X omitted" notes; excluding two roles (one listed twice) removes exactly them, no track has an excluded role, one hard user constraint `exclude_<role>` each; excluding every role gives `orch.lead.no_roles`

## Phase 4: Polish and verification

- [X] T005 Build `mg_qt_tests` and run `ctest -R "^test_orch_lead_composer$"` through the tokens (quickstart.md)
- [X] T006 Planted fault 1 (local, reverted): release template cadence plagal -> authentic in src/orchestration/specialists/lead_composer.cpp; `harmonyTemplatesByRole` fails
- [X] T007 Planted fault 2 (local, reverted): skip the exclusion filter in src/orchestration/specialists/lead_composer.cpp; `ensembleProfileMinusExclusions` fails
- [X] T008 Confirm no change in src/, fixtures or goldens; commit tests/unit/test_orch_lead_composer.cpp

## Dependencies

T001 → T002 → T003 → T004 (same file) → T005 → T006, T007 → T008.

## Implementation Strategy

US1 first (MVP), then US2; one commit after verification.

## Phase 5: Convergence

- [ ] T009 Record in converge.md that `harmonyTemplatesByRole` plans at 60 s and 240 s, not the 120 s and 600 s of T002 (600 s cannot fill 8 sections of at most 32 bars at 128 BPM; 60 s and 240 s reach both template lengths), per T002 (contradicts)
