# Outside converge: MG-4047

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged** (code and gate tests present for every FR/SC; task boxes T017, T021-T025 left open by the builder)

Entry point: `midigenesis factory run|interleave` (src/cli/factory_batch_cli.cpp:275 runFactoryCommand, :309 interleave,
:590 fac::runFactory) -> the CLI route (src/qt/factory_cli_route.cpp:104 hands the limit over) -> stream parsing
(src/ai/provider/claude_cli_stream.cpp:178-199 cliLimitFromText / cliLimitFromEvent) -> run classification
(src/ai/factory/factory_run.cpp:82 spendLike, :311-312 rate limit and overload decided before spend, :1581-1585 halt
codes, :1319-1327 text before a limit kept as reply-N.txt and named incomplete) -> interleave arms
(src/ai/factory/factory_interleave.cpp).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 event first, then words, one shared reader | claude_cli_stream.cpp:182-193 via factory_cli_route.cpp | test_claude_cli_stream (tier_gate, Passed) | n/a | met |
| FR-002 every page wording + unknown "hit your ... limit" | claude_cli_stream.cpp cliLimitFromText | test_claude_cli_stream (Passed); fixture tests/fixtures/claude_cli/limit_wordings.jsonl | n/a | met |
| FR-003 model text never read as limit | stream parser | test_claude_cli_stream (Passed) | n/a | met |
| FR-004 five kinds | claude_cli_stream.cpp:183-187 | test_claude_cli_stream :244-252 (Passed) | n/a | met |
| FR-005 refused, no further cell; session pauses, others stop | factory_run.cpp:311-312, :1581-1585 | core.factory_run (tier_gate, Passed); cli.factory_cli_route (tier_gate, Passed) | n/a | met |
| FR-006 code/message name kind; record fields | factory_run.cpp | core.factory_run (Passed) | halt message names kind and reset | met |
| FR-007 session hold until reset, <=6 h, other-login exception | factory_run.cpp sessionLimitUntil | core.factory_run, core.factory_interleave (Passed) | n/a | met |
| FR-008 model limit stops only that family | factory_interleave.cpp | core.factory_interleave (tier_gate, Passed) | n/a | met |
| FR-009 refused cell stays open, never `done` | factory_run.cpp | core.factory_run (Passed) | next action names the rerun | met |
| FR-010 no resend/switch | factory_run.cpp header: "a failure is recorded, never retried" | core.factory_run (Passed) | n/a | met |
| FR-011 throttle / 429 pause with rate-limit code | factory_run.cpp:311, :1581 | cli.factory_cli_route :477-479 (Passed) | "wait a while" checked | met |
| FR-012 old records unchanged, `cli.usage_limit` kept | parser | test_claude_cli_stream (Passed) | n/a | met |
| FR-013 no reply/request/account text in record | cliLimitJson :199 | core.factory_run (Passed) | n/a | met |
| FR-014 command reference | docs/cli/README.md | docs checks (CI) | n/a | met |
| FR-015 login ended / overloaded codes | cliLoginEnded, cliOverloaded | test_claude_cli_stream, core.factory_run (Passed) | n/a | met |
| FR-016 repeated unknown error stops, hash only | cliErrorKey; factory_run | core.factory_run :699 (Passed) | n/a | met |
| FR-017 spend decided by kind/code; rate limit first; no "login" word | factory_run.cpp:81-82, :311-312 | cli.factory_cli_route :477-479 exit 4 factory.rate_limited (Passed) | n/a | met in code; T021-T023 boxes open, plant T023 has no log |
| FR-018 weekly shape -> cli.weekly_limit from resetsAt; text kept incomplete | claude_cli_stream.cpp:187,193; factory_run.cpp:1319-1327 | test_claude_cli_stream :345 weekly_limit_shape.jsonl (Passed); core.factory_run :1515-1516 (Passed) | next action "an incomplete song" checked | met in code; T024/T025 boxes open |
| SC-001..SC-007 | as above | core.factory_run, core.factory_interleave, test_claude_cli_stream, cli.factory_cli_route (all Passed) | | met |

Gaps: 0 code gaps. Record note: T017 and T021-T025 are unticked although their code and tests are present and passed
at this commit; T023's planted run has no log in group-logs/g1. tasks.md unchanged.
