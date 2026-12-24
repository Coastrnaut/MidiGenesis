# Quickstart: validating MG-4619

Prerequisites: the slot's Release build (`agent-ninja-release`) through the build token. Qt tests run with
`QT_QPA_PLATFORM=offscreen`. No live provider: all streams are synthetic fixtures replayed by `fake_claude_cli`.

## Scenarios

1. Stream reader: `ctest --preset agent-ninja-release -R "claude_cli_stream"`. `inferredStopReason` expects `None` + inferred;
   `emptyResult` expects `cli.empty_reply`; `maxTokensKept` expects ok + `MaxTokens`.
2. Verb route over the fake CLI: `-R "verb_reply_kept"`. `cliCutOffReplyNotUsed`, `cliEmptyReplyNotDeclined`,
   `askNoStopReasonMarked`; each counts one fake CLI start.
3. Call record: `-R "claude_cli_studio_route"`. Record checks for `stop_reason`, `stop_reason_inferred`, `failure_code`, and no
   reply text in the record.
4. Proof E: `-R "proof_e_flow|proof_e_gui"`; `cutOffWriteNotResent` in proof_e_gui. `cutOffWriteNeverOnDraft` (no stop reason, cut chart; and max_tokens) and
   `cutRepairBlockRefused`; the industrial repair case stays green.
5. Factory and roles: `-R "factory_run_check|role_tool_use_check"`.
6. Regression: `-R "mg4048_verb_reply_refused|claude_cli_flags|claude_cli_invoker|proof_e_gui"`.

## Plants (patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4619/; each must turn its test red, then be reverted)

| Plant | FR | Patch | Test that goes red |
|---|---|---|---|
| P1 | FR-001 | restore `stop = "end_turn"` when no stop is reported | `test_claude_cli_stream` `inferredStopReason` (missing-stop-reason case) |
| P2 | FR-002 | remove the empty-text failure | `test_claude_cli_stream` `emptyResult` |
| P3 | FR-003 | fail max_tokens in the stream reader | `test_claude_cli_stream` `maxTokensKept` |
| P4 | FR-004 | remove the max_tokens/context mapping in the CLI verb transport | `test_verb_reply_kept` `cliCutOffReplyNotUsed` |
| P5 | FR-005 | map `cli.empty_reply` to ok "" in the transport | `test_verb_reply_kept` `cliEmptyReplyNotDeclined` |
| P6 | FR-006 | drop `stop_reason`/`stop_reason_inferred` from the call record | `test_claude_cli_studio_route` record checks |
| P7 | FR-007 | remove the `cutOff` refusal in the Proof E writer | `test_proof_e_flow` `cutOffWriteNeverOnDraft` (no-stop-reason case) |
| P8 | FR-008 | skip the repair length check | `test_proof_e_flow` `cutRepairBlockRefused` |
| P9 | FR-009 | drop the Ask notice | `test_verb_reply_kept` `askNoStopReasonMarked` |
| P10 | FR-010 | drop the factory no-stop/no-end rule | `factory_run_check` no-stop-reason cut chart |
| P11 | FR-011 | remove `case StopReason::None` in the tool loop | `role_tool_use_check` no-stop-reason answer |
| P12 | FR-012 | resend once on `route.cli.reply_cut_off` in the Proof E dispatcher | `test_proof_e_gui` `cutOffWriteNotResent` (fake CLI starts must be 1) |
| P13 | FR-013 | write the reply text into the call record | `test_claude_cli_studio_route` no-text record check |
