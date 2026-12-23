# Converge: MG-4171 (2026-12-22, by reading branch head 1c2acba81e; nothing built or run)

Outcome: converged; tasks.md unchanged. The only open task is T009, the owed run in the shared build.

| Item | Met by | Test |
|------|--------|------|
| AC-1 (decision by reading) | spec.md "AC-1 decision" with file:line references | reading only |
| AC-3 / FR-001 tool inputs redacted, keys and non-strings kept | src/ai/consent/audit.cpp:55-67 (redactJson), 413-418 | tests/unit/test_audit.cpp:284 toolCallsAreRedactedLikeText |
| FR-002 request tool calls and results, with error mark | src/ai/consent/audit.cpp:71-78 | test_audit.cpp:284 (t1 lines) |
| AC-3 / FR-003 flag covers what a replay serves | src/ai/consent/audit.cpp:421; replay reports it at 458 | test_audit.cpp:329 flagCoversWhatAReplayServes |
| AC-4 / FR-004 nothing kept without the switch | src/ai/consent/audit.cpp:407 (transcript only under the switch) | test_audit.cpp:359 nothingKeptWithoutTranscript |
| FR-005 hashes over what was sent | src/ai/consent/audit.cpp:392-393, 401 (req and r, not the redacted copy) | test_audit.cpp:320 |
| FR-006 fields and version unchanged | include/midigenesis/ai/audit.h:31, 53 untouched | existing jsonRoundTripAndVersionGuard |
| FR-007 Qt-free, no network | change is in mg_core only (audit.cpp, audit.h) | configure-time mg_core guard |
| SC-001 | as FR-001/FR-002 | test_audit.cpp:284 holdsNoPlanted on input, request and serialised audit |
| SC-002 (4 cases) | as FR-003 | test_audit.cpp:329 records 0-3 |
| SC-003 | as FR-004 | test_audit.cpp:359 |
| SC-004 | T008 re-read in tasks.md | test_audit, test_audit_replay:114, test_mg3474_redaction_parity, r6_studio_provider_check:227 |
| US1 AS1-AS3, US2 AS1-AS4, US3 AS1 | as above | the three new cases |

Owed: T009, regex `^(test_audit|test_audit_replay|test_mg3474_redaction_parity|r6_studio_provider_check)$`.
User's way: none in this part (no product code reaches the recorder with the transcript on); MG-4207 brings the way.

The analysis (findings and coverage) that held this table moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4171/analysis.md.
