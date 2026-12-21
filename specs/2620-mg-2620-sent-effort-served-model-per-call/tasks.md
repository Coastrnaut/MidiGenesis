# Tasks: Sent effort and served model joined per call (MG-2620)

**Input**: specs/2620-mg-2620-sent-effort-served-model-per-call/ (spec, plan, data-model, contracts/audit-effort.md)

## Phase 1: Setup

- [x] T001 Register `backlog.r8_347.ac01` (mg_core_tests `sent_effort_audit_check`, PASS_REGULAR_EXPRESSION "sent_effort_audit_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake

## Phase 2: Foundational

- [x] T002 Add `std::string sentEffort;` to `StructuredResponse` in include/midigenesis/ai/provider.h ("" = none sent or not handed over; never serialised to a provider, hashed or shown)
- [x] T003 Add `effortSent` to `AuditRecord` and "effort_sent" to `kAuditRecordFields` in include/midigenesis/ai/audit.h

## Phase 3: User Story 1 - one call record joins sent effort and served model (P1)

**Independent test**: `backlog.r8_347.ac01`

- [x] T004 [US1] In src/ai/consent/audit.cpp stamp `rec.effortSent` from the answer ("at most 16 printable ASCII characters"; longer cut, non-printable replaced), write `effort_sent` as string or null in `auditToJson`, read it back (absent or null -> "")
- [x] T005 [US1] Write tests/core_standalone/sent_effort_audit_check.cpp: four planted calls through `RecordingProvider` (high/served=requested; none; off; medium with served != requested), checks record fields, JSON round trip, an older record without the field reads "", a 40-character value is bounded to 16
- [x] T006 [US1] Add `effort_sent` to the "Recorded fields" list in docs/guides/privacy-security.md

## Phase 4: User Story 2 - adapters report what they put on the wire (P1)

**Independent test**: `test_sent_effort_adapters`

- [x] T007 [P] [US2] In src/qt/claude.cpp set `sentEffort = cfg_.effort` on every result after `guardedPostJson` (success, stream, transport and HTTP failures)
- [x] T008 [P] [US2] In src/qt/llm.cpp set `sentEffort = req.reasoning` on every result after `guardedPostJson`
- [x] T009 [US2] Write tests/qt/test_sent_effort_adapters.cpp: loopback MockHttpServer; Claude effort "medium" reported; local reasoning "low" reported; a refused request (invalid effort / no consent) reports ""

## Phase 5: Polish

- [x] T010 Build `mg_core_tests mg_qt_tests` through the token and run the quickstart regex; check `core.provider_ops` and `docs.audit_fields` stay green

## Dependencies

T002-T003 before T004-T009; T001 with T005. US1 and US2 are independent after Phase 2. MVP = US1.
