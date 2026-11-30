# Tasks: MG-179 Privacy and retention

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/privacy-api.md, quickstart.md
**Tests**: required (constitution §V): written and seen failing before `privacy.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-179/` for the red-phase log and feature-check evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/unit/test_privacy.cpp` (core): redaction of Windows/forward-slash/UNC/Unix/home/file-URL paths, e-mails, `sk-ant-` tokens, Bearer and x-api-key forms, listed secrets, personal terms (whole word, case-insensitive, "length >= 3"); slash chords `C/G`, `V/V`, `4/4` untouched; idempotence; counts in `RedactionReport` (FR-002); `minimalScoreContext` withholds title, track names and metadata by default and includes tempo/key/sections/roles, shares the title when allowed (still redacted), truncates at the cap with `[truncated]` (FR-001); `sanitizeRequest` caps turns and redacts tool descriptions (FR-002a); `PrivacyFilteredProvider` over a scripted provider: the inner request carries no seeded strings (FR-003); `retentionDisclosure` for Claude has the source URL and `2026-11-30` and the 30-day/2-year/training facts, local says "this computer", remote compatible says retention unknown, offline says nothing leaves (FR-005)
- [X] T003 [P] Write `tests/qt/test_privacy_payload.cpp`: seeded private strings (path, UNC path, e-mail, user, computer, key, title, track name, metadata) through `PrivacyFilteredProvider` + Claude adapter to a 127.0.0.1 mock -> none received (SC-001); preview body == received body for Claude and compatible (SC-002); preview never contains the key and lists `authorization: [REDACTED]`; credential source not called by the preview (FR-004); loopback preview says "this computer", remote names the host; local-only: Claude at `https://api.anthropic.com` refused with zero connections and the preview reports `net.local_only` while a loopback compatible request succeeds (FR-007, SC-003); `TranscriptStore`: retention 0 writes nothing, 7 days purges the 8-day entry and keeps the 1-day one, delete session/all, stored text redacted, bad session id refused, unwritable directory -> `transcript.io` (FR-006, SC-004); `noTelemetrySurface`: scan `src/` -> network client code only in `src/qt/llm.cpp` (FR-008, SC-005)
- [X] T004 [P] Append a privacy step to `tests/core_standalone/provider_ops_check.cpp` (redaction counts, minimal context without title)
- [X] T005 Build Debug and record the failing output to `.autonomy/evidence/MG-179/red-phase-build.log`

## Phase 3: User Story 1 - Only the music leaves (P1) MVP

- [X] T006 [US1] Create `include/midigenesis/ai/privacy.h` / `src/ai/privacy.cpp`: `PrivacyPolicy` (maxContextChars "500..100 000", default 8000; maxTurnChars 20000), `RedactionReport`, `redactText`, `minimalScoreContext`, `sanitizeRequest`, `PrivacyFilteredProvider` (FR-001..FR-003)

## Phase 4: User Story 2 - Payload preview (P1)

- [X] T007 [US2] Factor `buildChatCompletionsBody()` out of `OpenAiCompatibleProvider::send` into `include/midigenesis/qt/llm.h` / `src/qt/llm.cpp` (identical bytes)
- [X] T008 [US2] Create `include/midigenesis/qt/payload.h` / `src/qt/payload.cpp`: `defaultPrivacyPolicy` (Windows user and computer names), `PayloadPreview`, `previewClaudePayload`, `previewCompatiblePayload` (FR-002a, FR-004, FR-007)

## Phase 5: User Story 3 - Retention (P2)

- [X] T009 [US3] `retentionDisclosure` in `src/ai/privacy.cpp` (FR-005); create `include/midigenesis/qt/transcripts.h` / `src/qt/transcripts.cpp`: `TranscriptStore` (retention "0 = off, 1..365 days", JSON per session, purge, delete, ids `[A-Za-z0-9_-]{1,64}`), `defaultTranscriptDirectory` (FR-006)

## Phase 6: User Story 4 - Local-only and no telemetry (P1)

- [X] T010 [US4] Preview reports the policy decision for local-only refusals; confirm no new network code outside `src/qt/llm.cpp` (FR-007, FR-008)

## Phase 7: Polish

- [X] T011 Flip T10 "Redacted logs and minimised retained payloads" in `docs/security/threat-register.json` to implemented citing `test_privacy` / `test_privacy_payload` slots; `python scripts/threat_check.py --write`; clean (FR-009)
- [X] T012 [P] Docs: privacy section in `docs/guides/provider-operations.md`
- [X] T013 Feature check: Debug + Release builds, Release ctest of the gate set, core-only build + `core.provider_ops`; save `.autonomy/evidence/MG-179/feature-check.log`
- [X] T014 Commit `feat(mg-179): ...`

## Dependencies

T001 -> T002..T004 -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011, T012 -> T013 -> T014.

## Implementation Strategy

MVP = US1 redaction wrapper. US2 makes it visible, US4 proves local-only and no telemetry, US3 adds
disclosure and local retention.

## Phase 8: Convergence

- [X] T015 Make `summarizeForCritic()` (`src/ai/ai.cpp`, the MG-067 critic context) withhold the song title and label tracks `<role> <n>` instead of their names (densities kept); add `test_privacy::criticSummaryWithholdsTitleAndTrackNames` per FR-001, US1/AC1 (partial)
