# Converge: MG-1365 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commits on feat/group-19-studio-window: 29719fe748 (clarify), 7788998917 (FR-001 name),
  82c799755b (FR-003), c10fcc977c (FR-004), 66499e815b (FR-004 test reads the schema's refusal). Logs:
  C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log, t6.log; plants and red logs in C:/GIT/MidiGenesis-tmp/spec-handover/
  (planted-1365-*, red-g19-roundA/B.log).
- Outcome: PART. FR-001..FR-005 are built and tested. Two gaps: (1) owner item: an option that lets an approved remote
  service skip this computer's proxy is not built (lead ruling: the passed proxy rule at src/qt/llm.cpp:397-399 stands;
  the option waits for the owner). (2) FR-003's test drives the core send (sentence_song.cpp), not the studio window's
  Brief editor (src/gui/brief_editor.cpp:775 calls the same sendBrief); rule 4 counts FR-003 as not met until a window
  test reads the share line. No text sent to an AI changed; the share line holds counts only.
- New public names (generated lists renewed in the last commit): `studio role run --output-budget` (0..65536, 0 = off)
  and `--min-tool-tokens` (1..65536, default 128); diagnostic codes studio.usage.output_budget,
  studio.usage.min_tool_tokens, proof_e.no_local_read; event proof_e.local_share, schema mg.local_share/1.
- Equivalent plant, recorded: planted-1365-loopback-through-proxy (the NoProxy line of llm.cpp:399 removed) stays green:
  Qt itself never sends a loopback request through a proxy. planted-1365-lan-through-proxy (requestGoesDirect false for an
  approved LAN server) is red, so the rule is guarded.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, SC-001 proxy rule (passed, unchanged) | src/qt/llm.cpp:399 > src/qt/netpolicy.cpp:185 requestGoesDirect | backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas (tier_gate) |
| FR-002 redirects refused | src/qt/llm.cpp:396 (manual redirect policy) | backlog.cap_0079.ac01 (existing MG-139 tests) |
| FR-003, SC-002 local read and one share line before the send | src/gui/brief_editor.cpp:775 > src/orchestration/sentence_song.cpp:194 sendBrief (:201 refusal, :216 share line) | backlog.cap_0079.ac02_process_free_text_locally_before_clo (tier_gate) |
| FR-004, SC-003 output budget and minimum tool call | src/mcp/studio/studio_roles.cpp:304-316 > role options outputBudgetTokens/minToolCallTokens | backlog.cap_0079.ac03_set_role_call_token_limit_budget (tier_gate) |
| FR-005 loopback fakes and scripted providers only | — | all three |

Planted faults (red, green after revert): planted-1365-lan-through-proxy, planted-1365-no-local-line,
planted-1365-share-not-read, planted-1365-no-refusal, planted-1365-budget-not-passed.

Acceptance (research template):

```
PATH      command: studio role run --role <r> --output-budget 600 --min-tool-tokens 200 --events (real binary, mock provider
          on 127.0.0.1)
INPUT     a planted song; a mock answering with usage 450 output tokens, then 40
SEES      on stderr "tools withheld: budget left 150 < minimum call 200"; --output-budget 70000 refused with
          studio.usage.params naming output_budget, exit 2, nothing run
STORED    the role run's usual records; nothing new is stored by the budget
KILL      not applicable to FR-004 (nothing booked by the option); FR-003's share line is appended before the send, in the
          same song database (a kill test of that line is a gap, see above)
NOT       without --output-budget no tools are withheld (as before); planted-1365-budget-not-passed fails the check
TEST      backlog.cap_0079.ac03_set_role_call_token_limit_budget (gate tier); ac01 and ac02 as in the table
```

Task boxes: T008, T009, T012 ticked from the logs. T002-T007, T010, T011, T013 describe the design before the 2026-12-24
rewording (a remote no-proxy option, cases in test_proof_e_flow and content_scope_check); the built tests are
local_share_check and roles_check `output_budget`, so those boxes stay open for the reader. T014/T015 wait for the final
merge of integ/rolling.
