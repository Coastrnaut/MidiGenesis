# Converge (first look, the builder's own): MG-4619

Date 2026-12-24. Branch feat/t1-cli-cutoff (from spec/t1-cli-cutoff 261b7077d8). Built and run in slot-4 on a local build-only merge with
feat/t1-repairs-b (5bf7c0f1ac; never merged anywhere). Fake Claude Code and scripted providers only. Logs:
MidiGenesis-tmp/spec-handover/mg-4619/green.log (6/6), P1..P13, P11b logs; MidiGenesis-tmp/t1-build-logs/cutoff-targeted1.log (91 tests).

| Item | Entry point | Test | State |
|---|---|---|---|
| FR-001 | src/ai/provider/claude_cli_stream.cpp (no stop = "" / None, inferred) | `test_claude_cli_stream` inferredStopReason | passes; P1 red |
| FR-002 | same (`cli.empty_reply`, usage kept) | `test_claude_cli_stream` emptyResult | passes; P2 red |
| FR-003 | same (MaxTokens stays ok) | `test_claude_cli_stream` maxTokensKept | passes; P3 red |
| FR-004 | src/gui/cli_verb_transport.cpp (`route.cli.reply_cut_off`, T1) | `test_verb_reply_kept` cliCutOffReplyNotUsed (whole and half section) | passes; P4 red |
| FR-005 | same (`route.cli.reply_empty`, T2) | `test_verb_reply_kept` cliEmptyReplyNotDeclined | passes; P5 red |
| FR-006, FR-013 | src/qt/cli_studio_route.cpp (record keys, failure code) | `test_claude_cli_studio_route` recordSaysHowTheReplyEnded | passes; P6, P13 red |
| FR-007 | src/ai/verb_reply.cpp (`cutOff`), src/orchestration/sentence_song.cpp (T3) | `core.proof_e_flow` caseCutOff (a), (b), (d) | passes; P7 red |
| FR-008 | src/orchestration/chart_repair.cpp (`writtenLength`, T4), src/gui/brief_editor.cpp (`stopReported`) | `core.proof_e_flow` caseCutRepair | passes; P8 red |
| FR-009 | src/gui/ai_verb_panel.cpp (T5 under the Ask answer) | `test_verb_reply_kept` askNoStopReasonMarked | passes; P9 red |
| FR-010 | src/ai/factory/factory_join.cpp, factory_run.cpp `classify` (T6) | `core.factory_run` (no-stop block) | passes; P10 red |
| FR-011 | src/ai/provider/toolloop.cpp (None as an ended turn) | `core.role_tool_use` | passes; P11, P11b red |
| FR-012 | brief_editor.cpp dispatcher (never resends) | `test_verb_reply_kept` cutOffWriteNotResent (1 program start) | passes; P12 stays green (open) |

Open: T005 (grep done, no log: only `inferredStopReason` asserted a stop; T032: no test planted a None stop expecting tool.protocol),
T019 (the Proof E status shows "Write did not complete (proof_e.send_failed)": the transport's cut reason is not passed through the
dispatch, and P12's second send starts no program, so P12 does not turn red), T027 (T1-T6 wait for the owner's yes and are not in the code:
the product shows the texts it showed before; see the note below),
T029 (13 of 14 red), T030 (no final run after a main merge), T031 (ledger, not the builder's).

Owner texts held back (2026-12-24, lead's brief): T1-T6 wait for the owner's yes, so none ships yet. Each place keeps its code
and logic and has a comment naming its T number. Until the yes: T1 shows the raw stop reason (for example `max_tokens`); T2 shows
the stream reader's failure message; T3 uses the existing no-whole-song sentence of the same function; T4 names only the refused
block; T5 adds no notice (askNoStopReasonMarked checks the stop-reason flag the panel receives); T6 is the plain
`factory rerun --cell N` step. The tests check these texts and the codes. Logs: MidiGenesis-tmp/group-logs/t1fin/cutoff-own3.log
(6/6, branch alone at 0a760a6cf8), P9v2.log (P9 redone as `P9-v2.patch`, the flag dropped: askNoStopReasonMarked red). P4 and P5
are redone as `P4-v2.patch` and `P5-v2.patch` beside the old ones and not yet run.
