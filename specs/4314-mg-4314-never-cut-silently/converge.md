# Converge: MG-4314 (2026-12-23, branch feat/mg-4314-never-cut-silently)

Judged by reading the code after the merge of the big gate's branch (5133d44f24). A test named here counts only when it ran on
the built commit; the results stand beside the tasks T029 to T032.

Result: no requirement is without code. Three gaps in the tests are named at the end. No task was added.

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 whole or refused | `src/ai/consent/privacy.cpp:368-402` (measures, never shortens), `:439` (refuses) | `core.never_cut.whole`, `backlog.mg_4314.ac01_chain_whole` |
| FR-002 code and message | `privacy.cpp:405` | `core.never_cut.refused` (whole message), `ac02_chain_refused` |
| FR-003 nothing sent, nothing booked | `privacy.cpp:439`, before budget, consent, key and network | `ac02_chain_refused` (0 connections, 0 bookings), `ac02_claude_code_refused`, `core.never_cut.budgets` |
| FR-004 400,000 bytes; own limits stay | `include/midigenesis/ai/privacy.h` (`kMaxTextBytes`); `src/qt/cli_studio_route.cpp:49`, `src/qt/factory_cli_route.cpp:67` | `core.never_cut.whole`, `core.never_cut.refused`; the own limits by the existing tests of those routes |
| FR-005 bytes; exactly the limit is sent | `include/midigenesis/ai/privacy.h:47` | `core.never_cut.whole` and `refused` (last letter of 1 to 4 bytes) |
| FR-006 over 8 MiB | `privacy.cpp:123`, `:405` | `core.never_cut.refused` |
| FR-007 the same bytes up to 20,000 | `privacy.cpp:368-402` | `core.never_cut.whole`, `ac01_chain_whole` (20,000 bytes); comparison of the factory's requests with main (T032) |
| FR-008 AI verbs: size first | `src/ai/api_verb_route.cpp:135-140`, `:247`; `src/gui/api_verb_transport.cpp:78` | `core.never_cut.verbs`, `ac03_studio_ai_verb` |
| FR-009 budgets outside the chain | `src/orchestration/parallel_roles.cpp:234`, `role_output_budget.cpp:131`, `batch_campaign.cpp:806`, `src/workspace/retry_policy.cpp:432`, `src/orchestration/roles/role.cpp:519`, `routing.cpp:223`; passed on in `session_locks.cpp:76`, `roles/role.cpp:57`, `src/gui/composer_session.cpp:150` | `core.never_cut.budgets` |
| FR-010 the tool loop's own limit | `src/ai/provider/toolloop.cpp:242` | `core.never_cut.later` |
| FR-011 the person sees the reason | `src/gui/ai_song_flow.cpp:260`, `src/orchestration/contextual_actions.cpp:509`, `:834`, `src/ai/provider/structured.cpp:503`, `resilience.cpp:110`, `connection_status.cpp:49` | `ac03_studio_ai_verb`, `ac03_studio_compose_with_ai`, `ac01_studio_vary`, `ac03_compose_note`, `core.never_cut.budgets` (role), the connection status check |
| FR-012 send report | `src/ai/consent/send_report.cpp:60`, `:106`, `src/qt/provider_factory.cpp:164` | `tests/qt/test_send_report.cpp`, `tests/gui/test_send_report_window.cpp` |
| FR-013 payload view, privacy summary | `src/qt/payload.cpp:122`, `src/ai/consent/privacy_summary.cpp:69` | `ac03_preview_says_refused`, `core.never_cut.records` |
| FR-014 audit names no earlier booking | `src/workspace/provider_audit.cpp:219-224` | `core.never_cut.records`, `ac02_chain_refused` |
| FR-015 consent, usage guard, network rules | no file of theirs is changed | comparison with the big gate's branch: no difference |
| FR-016 `studio critique s5a` | `src/cli/studio/studio_critique_s5a.cpp:121`, `studio_core.cpp:116`, `:172` | `tests/cli/studio/critique/critique_s5a_check.cpp:255` |
| FR-017 public pages | `docs/guides/privacy-security.md` (Long texts), `docs/guides/ai-composer.md`, `docs/cli/README.md` | the guide checks; the wording is for a reader |
| US1/AC1 | as FR-001 | `core.never_cut.whole`, `ac01_chain_whole`, `ac01_studio_vary` |
| US1/AC2 | as FR-005 | `core.never_cut.whole` |
| US1/AC3, SC-004 | as FR-007 | `core.never_cut.whole`, T032 |
| US2/AC1, SC-002 | as FR-003, FR-009 | `core.never_cut.refused`, `budgets`, `verbs`, `ac02_chain_refused`, `ac02_claude_code_refused` |
| US2/AC2 | as FR-002 | `core.never_cut.refused` |
| US2/AC3 | as FR-008 | `core.never_cut.verbs`, `ac03_studio_ai_verb` |
| US2/AC4 | as FR-006 | `core.never_cut.refused` |
| US3/AC1 to AC3 | `toolloop.cpp:242`, `privacy.cpp:439` | `core.never_cut.later` |
| US4/AC1 | as FR-012 | `tests/qt/test_send_report.cpp` |
| US4/AC2 | as FR-013 | `ac03_preview_says_refused` |
| US4/AC3, SC-005 | as FR-017 | the guide checks; a reader |
| SC-001 | as FR-001 | as US1/AC1, for each class of route |
| SC-003 | the planted fault (T027) | T030 |

## Gaps in the tests

1. The tests cover each class of route (chain for Claude, for a local server and for Claude Code, AI verbs, batch, roles,
   budgets), not each of the 14 routes in research.md by name. All of them pass the same privacy layer.
2. **AI Regenerate** and **AI Revise** are covered only through the code that they share with **AI Vary**.
3. Consent wording, usage guard and network rules (FR-015) are compared by file, not by a test of this feature.

## Places that do not pass the question on

`RequestModelLabel` and `AttemptCollector` (`src/mcp/studio/studio_roles.cpp`), `IsolationLayer`
(`studio_toolsafety_propose.cpp`) and `CellCounter` (`src/evolution/comparative_benchmark.cpp`) do not pass on the question
before the send. They book nothing themselves. The first three serve only mock and recorded answers. Behind the last one the
send itself refuses, and it does not count that request.
