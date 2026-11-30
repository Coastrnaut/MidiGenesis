# Tasks: MG-483 Provider profile IDs

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/provider-profile.md
**Tests**: required (test-first, with a red-phase log)

## Phase 1: Setup
- [X] T001 Register S404 and S405 (S403 already exists, add MG-483 to it) in docs/research/sources.json and source-register.md; run `python -I scripts/research_check.py`

## Phase 2: Foundational tests (red)
- [X] T002 [P] Write tests/unit/test_provider_profile.cpp: canonicalOrigin (case, default port, `/v1` path dropped, user info -> `profile.origin_userinfo`, query -> `profile.origin_query`, bad scheme); deriveProfileId format `pp_` + 16 hex and determinism; makeProviderProfile refusals (`profile.secret` for a fake key, e-mail or path in model or label; `profile.model`; `profile.label` over 80 characters); JSON round trip; secret-like key -> `profile.secret_field`; reference ID mismatch -> `profile.id`; registry limit 256 -> `profile.too_many`; resolution with missing message content; offline always resolves
- [X] T003 [P] Write tests/qt/test_provider_profiles_store.cpp: profileFromSettings for Claude (empty endpoint = official origin), local and offline; save/load round trip; corrupt settings load the offline-only registry; the settings file contains no key-shaped text
- [X] T004 [P] Write tests/core_standalone/provider_routing_check.cpp (the Qt-free check, extended by MG-484) and register `core.provider_routing` in tests/CMakeLists.txt
- [X] T005 Build and run the red-phase tests; save the logs to .autonomy/evidence/MG-483/red-phase-build.log

## Phase 3: US1 - nonsecret stable profiles (P1)
- [X] T006 [US1] Implement include/midigenesis/ai/provider_profile.h and src/ai/provider_profile.cpp (identity, validation, JSON)

## Phase 4: US2 - actionable missing profiles (P1)
- [X] T007 [US2] Implement references, registry and resolveReferences with describeMissingProfile in src/ai/provider_profile.cpp

## Phase 5: US3 - settings persistence (P2)
- [X] T008 [US3] Implement include/midigenesis/qt/provider_profiles.h and src/qt/provider_profiles.cpp
- [X] T009 [US3] Register the current profile in ModelManager::persistProvider (src/gui/panels.cpp) and add `providerProfiles()`; add a check to tests/gui/test_provider_panel.cpp (restart keeps the profile; no key text in settings)

## Phase 6: Polish
- [X] T010 Builds (Release and core-only; Debug is skipped in worktrees by the lead rule of 2026-11-30), targeted ctest, evidence README in .autonomy/evidence/MG-483/
- [X] T011 Scoped commit

## Dependencies
T001; T002-T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Requirement map
FR-001 → T002, T004, T006; FR-002 → T002, T006; FR-003 → T002, T003, T006; FR-004/005/006 → T002, T007; FR-007 → T003, T008; FR-008 → T009.

## Phase 7: Convergence

- [X] T012 Document in .autonomy/evidence/MG-483/README.md that every complete provider choice saved in the Models panel stays registered (bounded at 256; removing profiles needs a later UI, MG-485+), per FR-008 / Edge Cases (partial)
