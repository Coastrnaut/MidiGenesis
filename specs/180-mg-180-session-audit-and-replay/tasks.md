# Tasks: MG-180 Session audit and replay

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-api.md, quickstart.md
**Tests**: required (constitution §V): written and seen failing before `audit.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-180/` for the red-phase log and feature-check evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/unit/test_audit.cpp` (core): hash oracle (SHA-256 of the documented canonical JSON recomputed in the test) for schema/request/response hashes, "64 lowercase hex", equal for identical inputs, different when the schema changes (FR-002, SC-004); `RecordingProvider` over scripted providers records provider, kind, mock flag, model, tool names, usage, stop reason, failure code (no response hash on failure) (FR-001); no transcript text when transcripts are off (US1/AC4); with transcripts the stored request/response are redacted and `redactionAltered` is set when redaction changed an answer (FR-003); request id secret-redacted; JSON round trip and newer version refused `audit.version` (FR-006); `ReplayProvider` serves in order, `isMock()`, name `replay:...`; `replay.diverged` (record number in message), `replay.exhausted`, `replay.no_transcript`, `replay.truncated_audit` (cap "1 000") (FR-005); nondeterminism note present in JSON (FR-009); `markAccepted` (FR-004)
- [X] T003 [P] Write `tests/qt/test_audit_replay.cpp`: `replayReproducesAcceptedScore` (127.0.0.1 mock plan answer -> `planWithModelFallback` via Recording(Privacy(OpenAiCompatible)) -> `requestFromPlan` -> `gen::composeSong` -> `midi::writeSmf(compositionToSmf)` -> SHA-256 H, `markAccepted(H)`; save encrypted; destroy the mock; load; replay -> same H; zero connections) (SC-001); divergent prompt -> `replay.diverged` (SC-002); encrypted file has no readable plan/tool/prompt text and round-trips; plain file holds no key/path/personal terms; tampered plain -> `audit.integrity`; tampered encrypted -> `audit.decrypt_failed`; wrong header -> `audit.format` (FR-007, SC-003); `AuditStore` retention 0 saves nothing, purge by age, delete session/all (FR-008)
- [X] T004 [P] Append an audit step to `tests/core_standalone/provider_ops_check.cpp` (record + replay round trip with scripted provider)
- [X] T005 Build Debug and record the failing output to `.autonomy/evidence/MG-180/red-phase-build.log`

## Phase 3: User Story 1 - Reviewable calls (P1) MVP

- [X] T006 [US1] Create `include/midigenesis/ai/audit.h` / `src/ai/audit.cpp`: canonical hashes, `AuditRecord`, `SessionAudit`, `auditToJson`/`auditFromJson`, `RecordingProvider` (record cap 1 000 + overflow), `kNondeterminismNote` (FR-001..FR-004, FR-006, FR-009)

## Phase 4: User Story 2 - Replay (P1)

- [X] T007 [US2] `ReplayProvider` in `src/ai/audit.cpp` with typed failures and redaction-altered reporting (FR-005)

## Phase 5: User Story 3 - Private, expiring audit files (P2)

- [X] T008 [US3] Create `include/midigenesis/qt/auditstore.h` / `src/qt/auditstore.cpp`: `encodeAuditFile` / `decodeAuditFile` (plain with SHA-256 line; DPAPI current user, `CRYPTPROTECT_UI_FORBIDDEN`, `LocalFree`), `AuditStore` (retention "0..365", purge by file age, delete), `defaultAuditDirectory`; link `Crypt32` in `src/qt/CMakeLists.txt` (FR-007, FR-008)

## Phase 6: User Story 4 - Nondeterminism documented (P2)

- [X] T009 [US4] Audit/replay section in `docs/guides/provider-operations.md` including the nondeterminism statement and the encryption limitation (FR-009)

## Phase 7: Polish

- [X] T010 Flip T11 "Session audit log with replay" in `docs/security/threat-register.json` to implemented citing `test_audit` / `test_audit_replay` slots and `core.provider_ops`; regenerate; clean (FR-010)
- [X] T011 Feature check: Debug + Release builds, Release ctest of the gate set, core-only build + `core.provider_ops`; save `.autonomy/evidence/MG-180/feature-check.log`
- [X] T012 Commit `feat(mg-180): ...`

## Dependencies

T001 -> T002..T004 -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.

## Implementation Strategy

MVP = US1 audit records; US2 replay is the acceptance; US3 storage/encryption; US4 documentation.

## Phase 8: Convergence

- [X] T013 Add `test_audit::replayReportsRedactionAlteredAnswers` (a recorded answer containing a path is served redacted and `ReplayProvider::redactionAltered()` turns true) per US2/AC5 (partial)

## Follow-up note (defect fix after the gate, 2026-12-03; spec.md, plan.md and contracts left unchanged)

- Audit format is now version 2 (`kAuditFormatVersion = 2`): each record adds `stop_reason_raw` (the provider's own
  stop reason) and `latency_ms` (steady-clock wall time around the wrapped provider call). Version 1 files still load;
  their latency is unknown (omitted, never 0) and their raw stop reason empty. plan.md ("version 1", "new format,
  version 1"), data-model.md and contracts/audit-api.md (`kAuditFormatVersion = 1`) describe the original format.
- `ReplayProvider` already refused a request whose hash differs from the recorded one (`replay.diverged`, no answer
  served, record not consumed); checks added in `core.provider_ops`. The developer tool's checkpoint replay
  (`tests/tools/real_validation.cpp`) now does the same (`real.replay_diverged`; checkpoints without a request hash
  are refused).
- Recorded field lists `kAuditRecordFields` / `kAuditTranscriptFields` (and the wire-log lists in
  `tests/tools/real_validation.h`) are documented in docs/guides/privacy-security.md and checked by `docs.audit_fields`.
