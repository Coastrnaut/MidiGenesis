# Research: MG-4048

## R1 Where the answers are lost (verified in the code, 2026-12-22)

- src/gui/ai_connection.cpp `StudioAiConnection::contextReply`: loop `for (int i = 0; i < n; ++i)` sends, and at
  `if (!resp.ok) return Error{...}` and `if (!j.ok() ...) return Error{"ctx.reply_malformed"...}` drops `reply`.
- src/orchestration/contextual_actions.cpp `ContextActionService::create`, provider route: `auto reply = seam(call);`
  then `if (!reply.ok()) { outcome = "failed"; ... }` with `requests` left at 0; candidates are stored only in the
  loop over `reply.value().roleResults` after the reply.
- Decision: store per answer through a callback in the call. Rationale: the provider loop lives in the GUI host, the
  storing in Qt-free orchestration; a callback keeps the split and the order "send, store, send".
- Alternatives: (a) move the provider loop into orchestration with a one-request seam: changes every host and test
  seam; (b) return partial replies only: does not survive a crash. Rejected.

## R2 After a malformed or cut-off reply

Decision (clarify Q1): stop. An answer that is one object but refused by the role-result checks is judged and does not
stop the action (it is not a provider problem).

## R3 Record shape

Decision (clarify Q2): outcome `stored` plus `failure` (string code) in `context.result`; `requests` = requests sent.
Old records have no `failure` and read as before (new-songs-only).

## R4 Crash during a later request

The candidates are stored before the next send; a task that was running when the program stopped is shown on reopening
as recovered in Approvals (MG-1456, src/orchestration/approval_inbox.cpp, "listed apart as recovered"); startup recovery
never dispatches (MG-560 FR-003). The test checks the durable state while the third request is in flight and that a
reopened window sends nothing.

## R5 AC-4: other places that send several paid requests for one action

Audit of src/ (read-only, 2026-12-22):

| Place | Action | Earlier answers stored before the next send? | Disposition |
|---|---|---|---|
| src/gui/ai_connection.cpp `contextReply` (1-8 sends) | contextual AI action | no | this feature |
| src/orchestration/coordinator.cpp:893 role loop, send at src/orchestration/roles/role.cpp:512, run from src/gui/composer_session.cpp:454 (tools off) | Composer "Start session", "Approve plan and generate" | no: proposals saved by `persist()` at run end (composer_session.cpp:154); a provider failure falls back per role and keeps the others, a crash loses all | **needs its own id** (reported to the lead) |
| same run, tools on, durable session (src/orchestration/durable_role_loops.cpp:89, src/workspace/durable_tool_loop.cpp:581) | same | yes, per turn (journal) | keeps them |
| src/ai/factory/factory_run.cpp:683-794 | factory run | yes: record before send, reply.txt after each | keeps them |
| src/orchestration/sentence_song.cpp:228, 272 | Proof E send and repairs | yes: first chart on the draft branch before a repair | keeps them |
| src/ai/provider/structured.cpp:353/398, src/ai/ai.cpp:321, src/orchestration/llm_song_plan.cpp:828/992 | plan with repair or continuation | one logical answer (a rejected or cut text is not usable alone) | not in scope (repair turns) |
| src/ai/provider/toolloop.cpp:140 without a journal | tool-loop turns of one answer | one logical answer | not in scope |
| budget.cpp:541, resilience.cpp:206/218, provider.cpp:268/270, retry_policy.cpp:452 | resend after a failure | no answer to keep | not in scope |

Places that send nothing paid from product code today (no caller sets a provider): full_song_workflow.cpp (providers),
variant_jobs.cpp (native generator only), autonomy_loop.cpp (offline or mock), studio_roles.cpp (mock or replay),
batch_campaign.cpp, concurrent_realisation.cpp, long_plan.cpp, plan_rule_arms.cpp, album_bible_arm.cpp (no caller).
Not checked: src/evolution/comparative_benchmark.cpp:578/589 (studio lab), cp::repairChart internals.
