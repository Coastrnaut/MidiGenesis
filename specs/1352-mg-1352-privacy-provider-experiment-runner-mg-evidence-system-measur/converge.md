# Converge: MG-1352 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (1, low, privacy).

Entry point: `mg_evidence refusal-classes --wire FILE [--wire FILE ...] [--mock yes|no] [--json]`: tools/evidence/cli.cpp:117
`builtinCommands()` -> tools/evidence/commands.cpp:70 `refusalClassesCommand()` -> tools/evidence/refusal_classes.cpp:230.
R = refusal_classes.cpp. Test: backlog.cap_0066.ac01_classify_content_refusal_api_stop_re (evidence;tier_gate; **Passed**),
script tests/evidence/refusal_classes/refusal_classes.cmake (S).

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001 | R six classes | cap_0066.ac01 (S:77 classes) | - | none |
| FR-002 | R refusal only from stop reason "refusal"/"content_filter" | cap_0066.ac01 (each failed status alone a provider failure, S:92+) | - | none |
| FR-003 | R:40-48 limit stops, unknown stop reason | cap_0066.ac01 (S:82 note unknown_stop_reason) | - | none |
| FR-004 | R:152-157 | cap_0066.ac01 (5 songs, S:105-117) | - | none |
| FR-005 | R:129 exit 5 | cap_0066.ac01 (S:137-138 code and "request 3") | yes | none |
| FR-006 | R report codes/counts | cap_0066.ac01 checks that a planted failure message and the work path are absent (S:86-89) | summary line "refusal-classes: songs=2 refused=1 rate=1/2 ..." checked (S:130) | **low (privacy): no planted prompt, response text, request id, key label or account marker is checked absent** |
| FR-007 | R has no getenv, process, socket or file write | cap_0066.ac01 (read-only by design) | - | none |
| FR-008 | R refuses missing stop reason | cap_0066.ac01 (S:143 no_stop_reason) | - | none |
| FR-009 | planted records, `--mock` label (R:169-173) | cap_0066.ac01 (S:83) | - | none |
| SC-001..SC-004 | | cap_0066.ac01 (Passed) | - | none |

T009 and T010 (final run and converge) are open. Money: none (read-only over records). Lost work: none.
