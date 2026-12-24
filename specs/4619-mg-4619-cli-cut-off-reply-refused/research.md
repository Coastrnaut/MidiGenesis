# Research: MG-4619

Sources: research R170 (17 caller rows) and R174 (per-caller checks, tests and the missing-stop_reason line), both under
`C:/GIT/MidiGenesis-tmp/research-r/`; code at main 06256a9e23.

## Fixture count: recorded Claude Code streams with no stop_reason (engineering count, 2026-12-24)

Scope: synthetic `.jsonl` test fixtures under `tests/` in this code copy. Nothing under MidiGenesis-out and no paid log was opened.

| Measure | Count |
|---|---|
| stream fixture files with a `"type":"result"` line | 57 (all in `tests/fixtures/claude_cli/`) |
| of those, the result line has no `stop_reason` | 29 |
| of the 29, success results (`subtype` success, `is_error` false) | 13 |
| of the 13, no `stop_reason` on any assistant line either, so today's reader writes `end_turn` with the inferred flag | 3: `malformed.jsonl`, `no_stop_reason.jsonl`, `two_lines.jsonl` |

The other 10 success files take their stop reason from the last assistant line (`api_key_source`, `api_retry_two`,
`aux_models`, `factory_two_turns`, `model_swap`, `no_init`, `void_hook`, `void_mcp`, `void_plugins`, `void_tools`). The 16 error
results never reach the stop-reason code. Streams written inline in `tests/core_standalone/factory_*_check.cpp` are not counted.

Effect of FR-001: of those 3, `malformed.jsonl` never reaches the stop-reason code (its second line is not JSON, so the reader
fails it as `cli.malformed` first, `claude_cli_stream.cpp:386-388`; `cli.factory_cli_route` expects that class). Only
`no_stop_reason.jsonl` and `two_lines.jsonl` change their parsed stop reason, from `EndTurn` (inferred) to `None` (inferred), and
their `ok` stays true (reader R4619 correction).

Effect of FR-002 (reader R4619): one fixture is a success with empty text, `factory_truncated_empty.jsonl` (stop `max_tokens`).
`cli.factory_cli_route` (`tests/cli/factory/test_factory_cli_route.cpp:305-310`) expects it held as `truncated` with stop reason
`max_tokens`, so FR-002 leaves empty replies stopped at max_tokens or the context window ok.

Effect of FR-001 on the tool loop (reader R4619): besides the turn switch at `toolloop.cpp:162`, the final turn without tools at
`toolloop.cpp:304` accepts only EndTurn/StopSequence, so a no-stop final answer would become `tool.final_turn_invalid`; FR-011
covers both places. Today `inferredStopReason` in `tests/qt/test_claude_cli_stream.cpp:76-85` asserts `EndTurn` and must change to
`None`. Tests that use `two_lines.jsonl` (`test_claude_cli_flags`, `test_claude_cli_invoker`) check bytes, flags and the
invoker, not the stop reason. The task T005 re-checks this with grep.

## Decisions

- **D1 No inferred end_turn (FR-001)**. Decision: a missing stop is `None` with the inferred flag; each caller's shape check
  decides. Rationale: R174 missing-stop line. Rejected alternatives: treat a missing stop as max_tokens, which refuses every
  older CLI reply; keep end_turn, which is today's harm.
- **D2 Empty reply at the provider (FR-002)**. Decision: `cli.empty_reply`, `MalformedResponse`, not retryable. Rationale:
  R174 provider row. The factory already classes an ok empty reply as malformed, so its class is unchanged.
- **D3 No provider-level normalising (FR-003)**. Decision: keep max_tokens/context as ok stop reasons at the provider.
  Rationale: `normalizeResponse` (`src/ai/provider/resilience.cpp:177`) fails context stops and empty max_tokens replies, so
  the factory's `truncated`/`held` classes (`factory_run.cpp:277`) would become failures. The ledger acceptance's
  "same normalizeResponse" is met by giving the verb route the API route's rule instead. A wording note is needed.
- **D4 Verb transport rule = API route rule (FR-004)**. `api_verb_route.cpp:356-365` refuses MaxTokens as
  `route.api.reply_cut_off`. The CLI transport uses `route.cli.reply_cut_off` with the same sentence and also refuses
  context-window stops (a context stop reaches the API route already failed by `normalizeResponse`).
- **D5 Proof E writer refuses only a cut song (FR-007)**. `refusingFindings` (`verb_reply.cpp:135-140`) holds reader errors,
  the fatal reading and the missing end line. The industrial repair case (`write_industrial_error.txt`, :271) has a reader error
  and must still be repaired, so only `!doc.finished || !doc.fatal.empty()` refuses. This is carried as `VerbCheck.cutOff`.
- **D6 Repair length check (FR-008)**. A repair block has no closing marker (`repair_industrial.txt`: `PAT hook LEAD` plus
  rows), so a cut between rows cannot be seen from its shape. The check runs only when no stop was reported, comparing the
  block's read length with the sent block's. With a reported stop, the transport has already failed max_tokens and context
  replies (`brief_editor.cpp:727` maps `!ok` to `Failed`).
- **D7 Ask (FR-009)**. Shown with notice T5 when no stop was reported; refused through FR-004 when cut.
- **D8 Factory (FR-010)**. "Not reported" comes from the cell's stream facts (a new `stopReasonInferred` in `StreamFacts`), not from `stopReasonRaw.empty()`. Planted test answers carry no stop reason and no stream (`factory_run_check.cpp:110-116`, :210), so a raw-value rule would flip them to `truncated`. `StopReason::Unknown` is a reported but new value and is
  left as today.
- **D9 Tool loop (FR-011)**. `toolloop.cpp:162` falls to `default` → `tool.protocol` for `None`. With D1, every
  no-stop CLI loop turn would then fail, so `None` joins EndTurn/StopSequence.
- **D10 Fixtures**. `max_tokens.jsonl` is `success.jsonl` with `stop_reason` `max_tokens` and the placeholder text kept, so the
  `Cli` helper of `test_verb_reply_kept` (:222-255) puts half a chart, a whole chart or half an answer in it. `empty_result.jsonl`
  holds a success result with `result` "". `no_stop_success.jsonl` is `success.jsonl` with no stop reason on any line. All three
  are synthetic, written by hand like `no_stop_reason.jsonl`, and get a line in `tests/fixtures/claude_cli/README.md`
  (reader R4619: placeholder form, third fixture).

## R174 rows folded in

R174 rows 1-6 and the provider and missing-stop lines map to FR-007, FR-004/005, FR-008, FR-006, FR-002, FR-005/009 and
FR-001/011. The factory row maps to FR-010. The rows marked "none needed" (Create, GlobalChange, SectionEdit, Proof E brief,
factory ask view, fullsong roles, fullsong plan, wrappers, MCP) become regression checks in the tasks. Where this spec departs
from R174: row 1 is narrowed (D5), and the empty reply's code is `cli.empty_reply` at the provider and `route.cli.reply_empty`
at the verb route.
