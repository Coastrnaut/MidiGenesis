# Tasks: MG-488 Context minimization

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/context-scope.md, quickstart.md
**Tests**: required (constitution V). Record a red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register S438, extend S437 and S441 to MG-488 (docs/research/sources.json, docs/research/source-register.md), and write docs/round3/research/mg-488-context-minimization.md

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/unit/test_context_minimization.cpp: selection-only notes, chords and sections; locks as constraints; private tracks and regions (selected, locked, wider, whole-song); metadata, title and names; wider summaries; determinism, note cap, validation errors, clipping, redacted constraints; raw-media detection and the privacy-layer refusal with zero inner calls
- [X] T003 [P] Write tests/qt/test_context_chain.cpp: raw-media requests through a factory chain with a counting mock adapter are refused before the adapter, while a scoped-context request passes and the payload preview shows it
- [X] T004 Build Release and save the failing build to .autonomy/evidence/MG-488/red-phase-build.log

## Phase 3: User Stories 1-3 - scoped context (P1/P2)

- [X] T005 [US1] ContextScope, PrivateRegion, ScopedContext and buildScopedContext in include/midigenesis/ai/context_scope.h and src/ai/context_scope.cpp (errors "context.empty_selection", "context.unknown_track", "context.bad_range", "context.bad_limits"; maxNotes "1..20000"; at most "16 constraints of 400 characters")
- [X] T006 [US2] Private exclusion first, no metadata read, title and names only via PrivacyPolicy toggles (same files)
- [X] T007 [US3] Wider-context summaries only (sections; other non-private tracks by role, note count, low and high) (same files)

## Phase 4: User Story 4 - raw media (P1)

- [X] T008 [US4] rawMediaViolation in context_scope.h/.cpp; PrivacyPolicy::allowRawMedia (default false) and the refusal `privacy.raw_media` (PolicyRefused) in PrivacyFilteredProvider (include/midigenesis/ai/privacy.h, src/ai/privacy.cpp)

## Phase 5: Polish

- [X] T009 Qt-free smoke in tests/core_standalone/provider_routing_check.cpp
- [X] T010 docs/guides/provider-operations.md context minimization section
- [X] T011 Release build, targeted ctest, core-only build and test, arch and research checks; logs and README in .autonomy/evidence/MG-488/

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Parallel examples

- T002 and T003 (different test files).

## Implementation strategy

MVP: US1 and US2 (scope plus private exclusion), then the raw-media guard (US4), then wider context (US3).

## Phase 6: Convergence

- [X] T012 Test the constraint text cap (400 characters, report truncated) and the 16-constraint limit (context.bad_limits) in tests/unit/test_context_minimization.cpp per Spec Edge Cases (partial)
- [X] T013 Record that S441 is registered with MG-489 and lists MG-488 among its informed features there (docs/round3/research/mg-488-context-minimization.md already cites it) per T001 (contradicts)
- [X] T014 Make redactText robust to std::regex error_complexity on long unbroken runs (fallback: [long token], else withhold the text) in src/ai/privacy.cpp, with a regression test, per FR-005/NFR-002 and the never-throws chain contract (missing; defect found while testing T012)
