# Tasks: MG-171 Network consent

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `consent.h` and the dialog exist.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-171/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/qt/test_consent.cpp` (Claude adapter against 127.0.0.1 `MockHttpServer`, fake key, temporary settings file): (a) no grant -> `consent_required`, 0 connections; session grant -> request sent, 1 connection (FR-001, SC-001); (b) session grant not visible to a new `ConsentStore` (FR-003); (c) persistent grant visible to a new store, settings file without the key text, revoke and revokeAll clear it (FR-003, FR-004); (d) other model or destination not covered (spec US2); (e) consented limits: 1000 tokens over a 256 limit -> `limit_exceeded`, 2-request session limit -> third refused, 2 connections (FR-005); (f) revoke cancels in flight and queued: silent server, 20 s timeout, three queued, revoke via a 300 ms timer -> results cancelled, consent.revoked, consent.revoked; 1 connection; elapsed < 2300 ms (revocation at 300 ms + the 2 s bound of SC-002); grant gone; gated provider revoked (FR-004, SC-002); (g) local scripted provider not gated, remote-shaped scripted provider gated with 0 calls (FR-006); (h) `describeConsentRequest` contains destination, model, limits, cost note and the first data category; categories mention "no audio" (FR-002, FR-007)
- [X] T003 [P] Write `tests/gui/test_consent_dialog.cpp` (offscreen): summary shows every disclosure field and category; "Do not allow" is default, Allow is not; session pre-selected; Allow -> Session or Persistent; Deny and reject -> None; `requestConsent` records only Allow and does not prompt again for an existing grant; all 4 buttons have accessible names and the summary label is named (FR-002, FR-008, SC-003)
- [X] T004 Build Debug and record the failing output to `.autonomy/evidence/MG-171/red-phase-build.log`

## Phase 3: User Story 1 - Nothing is sent until I say yes (P1) MVP

- [X] T005 [US1] Create `include/midigenesis/qt/consent.h` and `src/qt/consent.cpp`: `ConsentScope`, `ConsentRequest`, `defaultDataCategories`, `consentKey` ("key = providerName + "|" + destination + "|" + model"), `describeConsentRequest`, `ConsentGatedProvider` refusing `consent.required` when `requiresConsent` and no grant (FR-001, FR-002, FR-006, FR-007)
- [X] T006 [US1] Create `src/gui/consentdialog.h` / `src/gui/consentdialog.cpp`: `ConsentDialog` (object and accessible names per contract, Deny default) and `requestConsent()` (FR-002, FR-008)

## Phase 4: User Story 2 - This session or always (P1)

- [X] T007 [US2] `ConsentStore`: session grants in memory; persistent grants in settings `consent/<sha256 prefix>` holding only the key string (FR-003)

## Phase 5: User Story 3 - Revoking stops everything (P1)

- [X] T008 [US3] Revocation listeners in `ConsentStore`; `ConsentGatedProvider` cancels its inner provider and stays revoked (`consent.revoked`); `ProviderWorkQueue` processes sequentially with a consent check before each item (FR-004)

## Phase 6: User Story 4 - Consented limits (P2)

- [X] T009 [US4] Enforce `maxOutputTokensPerRequest` and `maxRequestsPerSession` in `ConsentGatedProvider` (`consent.max_tokens`, `consent.max_requests`) (FR-005)

## Phase 7: Polish

- [X] T010 Flip T09's "Explicit per-provider consent before the first remote call" mitigation in `docs/security/threat-register.json` to implemented citing `test_consent` and `test_consent_dialog` slots; regenerate `docs/security/threat-model.md`; threat check clean (FR-009)
- [X] T011 Docs: consent paragraph in `docs/security.md`
- [X] T012 Run `test_consent`, `test_consent_dialog`, `test_studio` (accessibilitySmoke), `test_claude_messages`, `test_endpoint_policy` until green
- [X] T013 Commit `feat(mg-171): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001 -> T002, T003 -> T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## Parallel example

T002 (service tests) and T003 (GUI tests) are in different files and can be written together.

## Implementation Strategy

MVP = US1 (gate + dialog). US2 and US3 complete the P1 scope; US4 enforces consented cost controls.

## Phase 8: Convergence

- [X] T014 Add a mandatory `ConsentCheck` (`std::function<bool()>`, empty = no consent) to `ClaudeConfig` (`include/midigenesis/qt/claude.h`) and `LlmEndpointConfig` (`include/midigenesis/qt/llm.h`); `ClaudeMessagesProvider::send` and a remote `OpenAiCompatibleProvider::send` refuse `consent_required` (`consent.required`) after the policy/request checks and before reading the credential or connecting; add `consentCheckFor(ConsentStore&, ConsentRequest)` to `consent.h`; existing adapter tests opt in explicitly; add `test_consent::directProviderRequiresConsent` (zero connections before the grant, request sent after) per FR-001 (partial)
