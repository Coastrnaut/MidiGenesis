# Claude Code CLI backend fixtures (MG-1205..1209)

What this is: hand-written Claude Code stream examples replayed by the fake claude program in tests.
How to run it: nothing to run here; the Claude Code backend tests replay them (run with `ctest --preset
windows-msvc-release`).

Hand-written stream-json examples in the documented Claude Code shapes (research.md R4 of spec 1205; stream fixtures of MG-1207 cover each parse outcome). They contain no
real prompt, reply, account or credential data. They are replayed byte for byte by the fake claude executable
(tests/tools/fake_claude_cli.cpp); every result made from them is a mock and never evidence.

`factory_limit_error.jsonl`, `factory_limit_error_continued.jsonl` (MG-3912): an answer that ends with the output limit error,
built from the public report anthropics/claude-code#69434, not from a real stream. `factory_limit_error_thinking.jsonl` has the shape
of eleven real streams (2026-12-22, Claude Code 2.1.355): four replies that hold thinking only, then the error. All its values are planted.
`factory_two_turns.jsonl` (MG-3656): a reply in two assistant text turns, taken as continued by the factory (MG-3912).
`factory_truncated.jsonl`, `factory_truncated_empty.jsonl` (MG-3912): a reply cut off at the output limit (stop reason
`max_tokens`), with and without text. `factory_truncated_continued.jsonl`: cut off in the first turn, finished in the second.
`factory_one_reply.jsonl` (MG-3912): one reply in two lines (thinking, then text) with one message id; a normal reply.
`factory_continued_*.jsonl` (MG-3912): Claude Code went on by itself after the output limit, with its own `isSynthetic` message
and a second reply. `thinking`: the first reply holds only thinking. `line_end` and `in_line`: the text is split at a line end or
inside a line. `restart`: the second reply starts the song again. `cut_again`: the second reply is cut off too. The texts are planted words, no real song.
`factory_refusal.jsonl` (MG-3668): a reply that ends with stop reason `refusal` (a model-side safeguard refusal).
`limit_wordings.jsonl` (MG-4047): the usage limit wordings of https://code.claude.com/docs/en/errors (section "Usage limits" and the table
at its top, read 2026-12-22), with the kind the parser must give it. The wordings are the page's; no real stream was used.
`throttle`, `none`, `login` and `overload` lines are no usage limits. `limit_session.jsonl`, `limit_weekly.jsonl`, `limit_model.jsonl`, `limit_credit.jsonl`:
one of these wordings as Claude Code's own error result. `login` and `overload` lines: the page's wordings for an ended login and for
servers without room; `login_ended.jsonl`, `overloaded.jsonl` hold one each. `error_unknown.jsonl`: a planted error that no rule knows.
`limit_event.jsonl`: a rejected rate-limit event (documented fields of the Agent SDK) with error words that name no limit.

MG-4119 (made up; the real streams of 2026-12-22 were read for their shape only):
`safety_stop.jsonl` (a reply stopped by Claude's safety check: Claude Code's notice, its retry line with `isSynthetic` and
`refusal_retry`, the system event `model_refusal_no_fallback` with a category, a `<synthetic>` message with stop reason
`refusal` and an error result with stop reason `refusal`), `safety_stop_text.jsonl` (the same with song text before the
stop), `safety_stop_bare.jsonl` (only the error result with stop reason `refusal`), `safety_stop_retry_ok.jsonl` (the
first answer stopped with thinking only, Claude Code's retry line, then a complete answer; with continuation allowed it
is an answer with a mark), `safety_stop_retry_held.jsonl` (the same stream, used with an arm that allows no
continuation: held) and `safety_stop_retry_text.jsonl` (song text before the stop, then the retry line and a complete
answer: held for a person).
- `weekly_limit_shape.jsonl` (MG-4047 FR-018): made up, in the shape of a real weekly limit of 2026-12-22: a first reply with text, a continuation line, a rejected seven_day rate_limit_event, a `<synthetic>` message with error rate_limit and api_error_status 429, and an error result with Claude Code's words.
- MG-4369 (made up; what Claude Code writes for a network fault without a repeat is not confirmed, so the structure decides
  and the words only add to it): `api_retry_two.jsonl` (two `system/api_retry` lines, error "unknown" without a status and
  "rate_limit" with 429, then a complete answer); `net_fault_nothing.jsonl`, `net_fault_text.jsonl`, `net_fault_usage.jsonl`
  (Claude Code's error mark, `error` on its `<synthetic>` message and `terminal_reason` "api_error" on the result, without
  an HTTP status; before it nothing, part of the model's text, or only usage figures came back); `net_fault_words_only.jsonl`
  (the same words without the mark: not a network fault); `rate_429.jsonl` (the server refused with 429).

`net_break_no_result.jsonl` (MG-4369, made up): the init line and part of a reply, then nothing; replayed with
`FAKE_CLAUDE_MODE=exit:1` it is the second shape of a broken connection (no result line, the program ended non-zero by
itself), and with exit 0 it stays `cli.uncertain`.

`net_fault_other_class.jsonl` (MG-4369, made up): `net_fault_nothing.jsonl` with an error class not known here; it stays
`cli.uncertain` (research ruling 262).

`success_opus56.jsonl`, `success_sonnet56.jsonl` (MG-3909): `success.jsonl` answered by `claude-opus-5-6` and by
`claude-sonnet-5-6`, for a model alias that resolves to a newer model mid-run and for an answer outside the alias family.

`FAKE_CLAUDE_QUESTION_ENV=<file>` (MG-4369): the stand-in adds one line to the file for each `--version` or `--help` start,
the question, the value of `CLAUDE_CODE_MAX_RETRIES` ("unset" when absent) and how many credential-named variables were
set, for example `--help 0 credentials=0`. These two questions write no record, so this is how a test reads their
environment.

`FAKE_CLAUDE_HELP_FILE=<file>` (MG-4369): while the file exists, its first line is the `FAKE_CLAUDE_HELP` value. The
studio starts `--version` and `--help` with the child environment of a send, so a variable of the test's own process does
not reach them; a test that changes the help in mid-run (Claude Code updated itself) writes this file instead.

MG-4619 (synthetic, written by hand for MG-4619; copies of `success.jsonl`): `max_tokens.jsonl` (stop reason `max_tokens` on the
assistant and the result line, the placeholder text kept), `empty_result.jsonl` (no assistant content, an empty result, stop reason
`end_turn`), `no_stop_success.jsonl` (no stop reason on any line, the placeholder text kept).

MG-4745 (made up; the reset time is planted far ahead, 2099-01-01T00:00:00Z):
`usage_stop_first.jsonl`, `usage_stop_thinking.jsonl`, `usage_stop_text.jsonl` (the weekly limit on the first request, and on a continuation after an
answer with thinking only or with text), `usage_stop_continued.jsonl` (the same without a result line: the factory ends the program there),
`usage_stop_no_result.jsonl` (only Claude Code's own message names it), `usage_event_answer.jsonl`, `usage_event_answer_no_result.jsonl` (an answer comes after
the rejected event), `usage_event_extra_no_result.jsonl` (the event reports extra usage and nothing follows), `usage_stop_other_model.jsonl` (a second model first).
