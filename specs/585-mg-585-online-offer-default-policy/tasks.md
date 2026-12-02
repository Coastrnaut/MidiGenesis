# Tasks: MG-585 Online-offer default policy

**Input**: Design documents from `specs/585-mg-585-online-offer-default-policy/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/online-offer-policy.md, quickstart.md

**Tests**: Required (constitution V, test-first with red logs under `.autonomy/evidence/MG-585/`).

## Phase 1: Setup

- [X] T001 Create `tests/round4_online.cmake` (empty registration file with header comment) and include it from `tests/CMakeLists.txt` just before the final "Host-independent studio tests" block
- [X] T002 Create evidence folder `.autonomy/evidence/MG-585/` for red/green logs

## Phase 2: Foundational

- [X] T003 Declare the contract in `include/midigenesis/ai/online_offer.h` exactly as in contracts/online-offer-policy.md (enums, ProviderTarget, ContactDecision, FallbackAnnouncement, OnlineOfferPolicy, `kOfferChoiceSettingKey = "ai/onlineOffer/choice"`); add `src/ai/online_offer.cpp` with stub bodies that compile but return wrong answers (for the red phase)

## Phase 3: User Story 1 - Nothing contacted before acceptance (P1)

**Goal**: contact refused until accept + consent. **Independent test**: core decision table; probe on a launched studio.

- [X] T004 [P] [US1] Write `tests/core_standalone/online_offer_check.cpp`: default mode `offered`, contact refused `offer.not_accepted` for every kind; accept(Offline kind) refused `offer.not_a_provider`; remote Claude without consent -> `offer.consent_missing`; loopback LocalCompatible allowed under Exempt and refused under Require without consent; provider mismatch -> `offer.provider_mismatch`; decision table vs an independent oracle in the test (FR-001, FR-003); register `core.online_offer` in `tests/round4_online.cmake` (core preset too)
- [X] T005 [P] [US1] Add `pre_acceptance_verdict()` fixtures to `tests/scripts/test_offline_probe.py` (clean pass; external endpoint; proxy attempt; missing state line; `contact=allowed`; non-zero exit) (FR-002, FR-010)
- [X] T006 [US1] Record red logs (core check against stubs; probe fixtures without the function) in `.autonomy/evidence/MG-585/red-*.log`
- [X] T007 [US1] Implement accept/mayContact/connected/mode/stateLine in `src/ai/online_offer.cpp` using `mg::ai::consentRequired` (MG-486)
- [X] T008 [US1] Add `--smoke-offer-pending` in `src/gui/main.cpp`: smoke start (no recovery prompt), build the policy from the stored choice (read only, never written), print `policy.stateLine()` to stdout, quit after 1500 ms
- [X] T009 [US1] Add `pre-acceptance` command and `pre_acceptance_verdict()` to `scripts/offline_probe.py` (observer + ProxySink + scrub_env, loopback allowed, report schema `midigenesis.offline-pre-acceptance` v1, prints `pre-acceptance: NO OUTBOUND CONNECTION`)
- [X] T010 [US1] Register `release.offline_pre_acceptance` in `tests/round4_online.cmake` (Qt build, Python, Windows; RUN_SERIAL; TIMEOUT 300)

## Phase 4: User Story 2 - Fallback always announced (P1)

- [X] T011 [P] [US2] Extend `online_offer_check.cpp`: every FallbackReason from Accepted/Connected yields one announcement with non-empty message and retry hint; chooseOffline yields `declined`; construction with stored `offline` yields `stored_offline`; repeated identical trigger adds none (FR-004, FR-004a); announcements contain no `sk-ant-`, `@` or prompt fixture text (FR-011)
- [X] T012 [US2] Implement chooseOffline/fallback/announcements in `src/ai/online_offer.cpp`

## Phase 5: User Story 3 - No automatic switch, no automatic resend (P1)

- [X] T013 [P] [US3] Extend `online_offer_check.cpp`: requestSwitch Automatic always refused `offer.switch_refused` and moves to Fallback `switch_refused` (remote->remote, remote->loopback, loopback->remote); PersonChoice without required consent `offer.consent_missing`; PersonChoice with consent changes the target; `mayAutoResend` true only for NotSent (FR-005, FR-006); 2,000 random operation sequences keep the invariants of data-model.md
- [X] T014 [US3] Implement requestSwitch/mayAutoResend in `src/ai/online_offer.cpp`

## Phase 6: User Story 4 - Choice remembered per user (P2)

- [X] T015 [P] [US4] Extend `online_offer_check.cpp`: choice text round trip; damaged values (`AI`, ` ai`, `online`, empty, 1 KB junk) -> Undecided; a policy built from stored `ai` refuses contact until accept() (FR-007)
- [X] T016 [US4] Implement parse/text in `src/ai/online_offer.cpp`; add `src/gui/online_offer_store.h/.cpp` (load/save of `ai/onlineOffer/choice` through QSettings; save only on explicit person's choice)

## Phase 7: User Story 5 - Documents and probes (P2)

- [X] T017 [P] [US5] Write `scripts/online_offer_docs_check.py` (required statements in the constitution and the three guides; no "offline is default"/"offline by default" claims; constitution version 2.2.0 with amendment note) and register `docs.online_offer_policy` in `tests/round4_online.cmake`; record its red log
- [X] T018 [US5] (ordered before T007, see Dependencies) Amend `.specify/memory/constitution.md` through the speckit-constitution skill (principle III, version 2.2.0, sync impact report)
- [X] T019 [P] [US5] Update `docs/guides/privacy-security.md`, `docs/guides/provider-operations.md`, `docs/guides/ai-composer.md` (online-offer default, five safeguards, pre-acceptance probe command); update `docs/release/offline-regression.md` with the new probe command

## Phase 8: Polish & verification

- [X] T020 Release build (`cmake --build --preset windows-msvc-release -j 6`) and core-only Release build; /W4 /WX clean
- [X] T021 Run `ctest -R "core\.online_offer|docs\.online_offer_policy|governance\.offline_probe|release\.offline_pre_acceptance|release\.offline_smoke|test_consent_policy"` in Release and `core\.online_offer` in the core preset; save green logs in `.autonomy/evidence/MG-585/`
- [X] T022 Commit MG-585 (scoped; no ledger, CLAUDE.md or owner-review changes)

## Optional real validation (not automated, not claimed)

- Running the pre-acceptance probe on the packaged ZIP and on a clean machine is left to the lead/owner gate.

## Dependencies

Analyze D1: T018 (constitution amendment) runs right after T006 and BEFORE T007, so no implementation flips the
default while the constitution still says "Offline is default".

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 (core file shared, sequential) ; US5 independent after Setup; Polish last.

## Parallel examples

T004, T005 and T017 are separate files (parallel). T019 guides are separate files.

## Implementation strategy

MVP = US1 (policy refusal + probe). Then US2/US3 (safeguards), US4 (persistence), US5 (governance).

## Phase 9: Convergence

- [X] T023 Run `core.online_offer` in the core-only Release preset (`ctest --preset windows-msvc-core-release`) and record the log in `.autonomy/evidence/MG-585/` per FR-008 (partial)
- [X] T024 Run the MG-493/MG-494 regressions `core.failover_policy_standalone`, `core.pause_resume` and `test_pause_resume` in Release and record the log per FR-012 (partial)
