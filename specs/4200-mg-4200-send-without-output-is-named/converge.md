# Outside converge: MG-4200

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged

Entry points. (R) `midigenesis factory run` (Claude Code route): factory_batch_cli.cpp:590 `fac::runFactory`
(factory_run.cpp:785; also the studio's factory_run_page.cpp:321/:453 and factory_ask_view.cpp:251) -> :1140-1156
`sender->onNoOutput` (prints the line, writes `no_output` / `first_output`, owed retry :878) -> route
factory_cli_route.cpp:49-50 (limit `noOutputMs`, default 300 s, factory_cli_route.h:23; a test seam
`--fake-no-output-ms` only with the fake program, factory_host.cpp:73-79) -> claude_cli.cpp:323-331 `tellSilence`
(answer stream only; stderr drained :343). (S) `factory status [--json]`: factory_batch_cli.cpp:440-441 ->
factory_run.cpp:730 `runStatus` -> :720-725 `silentSends` -> :755-766 (`no_output_seconds`, note; needs entry AND empty
stream.jsonl AND >= `kNoOutputSeconds` factory.h:39). (W) `factory watch` prints the events.log entries
(factory_watch.cpp).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 status shows no output + whole minutes after 5 min | (S) factory_run.cpp:755-766 | core.factory_run (factory_run_check.cpp:445-454, 299 s none); cli.factory_cli_route; tier_gate; Passed | "no output for 5 min since the start; the request may have gone out; nothing is sent again by itself"; checked word for word (:454) | no |
| FR-002 `--json` field with seconds | (S) :763 | core.factory_run; cli.factory_cli_route; tier_gate; Passed | `no_output_seconds`; checked | no |
| FR-003 one printed line per send + one events.log entry; watch shows it | (R) factory_run.cpp:1150-1155; claude_cli.cpp:329-331 | cli.factory_cli_route (test_factory_cli_route.cpp:550-575); core.factory_run (:462, :488); tier_gate; Passed | "cell 1: Claude Code has written nothing for N min since its start. The request may have gone out; nothing is sent again by itself."; checked (:562, :488) | no |
| FR-004 any answer-stream output counts, stderr does not; nothing after first output | (R) claude_cli.cpp:326-328, :343 | cli.factory_cli_route (slow start, stderr only); tier_gate; Passed | - | no |
| FR-005 message stops nothing, changes no record/state/exit code, sends nothing | (R) callback only prints and logs | cli.factory_cli_route (one start, record unchanged, exit codes); core.factory_run (stall alarm ignores entries); tier_gate; Passed | - | no |
| FR-006 output after message: status clears, one line with time | (R) :1143-1148, :1153; (S) :725 | cli.factory_cli_route; core.factory_run; tier_gate; Passed | "cell 1: output has come, 9 min after the start."; checked (:489) | no |
| FR-007 message says may have gone out, nothing resent; reference says STOP does not end a running send | texts above; docs/cli/README.md:1170-1176 | core.factory_run; docs.jargon_check (docs, tier_gate); Passed | checked word for word; README text read here | no |
| FR-008 route without streaming storage says nothing | (R) only factory_cli_route.cpp:49 sets the limit; claude_cli.cpp:325 returns when unset | core.factory_run (planted route without callback); tier_gate; Passed | - | no |
| FR-009 no prompt/song text or login path in the message | texts are fixed strings with cell number and minutes | core.factory_run (exact texts); cli.factory_cli_route (whole output without prompt); tier_gate; Passed | - | no |
| FR-010 request and arguments unchanged | (R) route | cli.factory_cli_route (request bytes and args compared); tier_gate; Passed | - | no |
| FR-011 command reference describes message and what to do | n/a (doc) docs/cli/README.md:1170-1180 | docs.jargon_check; Passed | present | no |
| FR-012 stand-in program and set clock only | n/a (test) tests/tools/fake_claude_cli.cpp; factory_host.cpp:73 seam | cli.factory_cli_route; core.factory_run; tier_gate; Passed | - | no |
| FR-013 needs both facts; owed `first_output` retried | (S) :758-762; (R) :1144-1148, :878, factory_watch.cpp heartbeat | core.factory_run (planted refusal of the entry); tier_gate; Passed | - | no |
| SC-001 seen within 5 min + one reading | as FR-001 | core.factory_run; Passed | - | no |
| SC-002 0 messages when output within 5 min | as FR-004 | cli.factory_cli_route; Passed | - | no |
| SC-003 0 programs stopped, 0 requests sent | as FR-005 | cli.factory_cli_route; Passed | - | no |
| SC-004 after first output, 100% readings clear | as FR-006, FR-013 | core.factory_run; cli.factory_cli_route; Passed | - | no |
| SC-005 reference explains meaning and actions | n/a (doc) README:1170-1180 | docs.jargon_check; Passed | present | no |

## Gaps

None. Note (privacy, not a gap): claude_cli.cpp:343 drains stderr without logging it; the message texts are fixed.
The author's converge table in tasks.md cites line numbers of commit ca46a299a6; on fc642405e1 the code sits at the lines
above.
