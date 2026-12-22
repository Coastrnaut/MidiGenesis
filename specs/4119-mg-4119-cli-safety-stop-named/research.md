# Research: MG-4119

## R1. How a safety stop looks in Claude Code's stream

- Decision: the result decides (is_error true and stop_reason `refusal`). The system event `model_refusal_no_fallback`
  gives the category (`api_refusal_category`); Claude Code's own message has model `<synthetic>` and stop_reason
  `refusal`; Claude Code's retry is a user line marked `isSynthetic` and `refusal_retry`; the result carries
  `safety_stops` and terminal_reason `api_error`.
- Rationale: two real streams of 2026-12-22 (read for their shape only) have this form; the result is the one line that
  is always there when the run ended.
- Alternatives: decide by the system event alone (missing when the first try passes and the last fails? not seen;
  kept as a recorded fact only); decide by the result text (wording changes; rejected).

## R2. Rule order

- Decision: after the isolation, API key, model-swap and usage-limit rules; before execution error, throttle, login,
  overload and the unknown error.
- Rationale: a void session or a real swap means the record is not trustworthy; a usage limit changes the whole run;
  every other error rule would lead to a rerun.
- Alternatives: before the usage limit (would let a run go on at a reached limit; rejected).

## R3. The retry message and the continuation watcher

- Decision: `cliSyntheticUserLine` is false for a line with `refusal_retry` true; the watcher and `streamFacts` both use
  it, so neither ends the process nor marks a cut.
- Rationale: research's replay of one stream without allow_continuation held the cell as `factory.cli_continued`; the
  retry carries a changed instruction from Claude Code and is no continuation of the reply.
- Alternatives: end the process at the retry and call it a safety stop (loses the result that names the stop and a
  possible good second try; rejected, reversible).

## R4. Rerun of a stopped cell

- Decision: refuse with `factory.safety_stop_unchanged`, before consent; also for old records whose stream shows a stop.
- Rationale: the pool and plan of a run folder are pinned; a rerun is the same request. A changed brief is a new plan.
- Alternatives: `--brief-edit` in the same folder (conflicts with the approved-plan rule; rejected).

## R5. The studio

- Decision: no code change; a test pins the verb panel: after a failed send the request is dropped and the send control
  is disabled; the status names the code and the message.
- Rationale: reading `AiVerbPanel::reply` shows `request_.reset()` on every failure; the "Answer lost" retry question of
  the composer session is only for answers that were lost, not for refusals.
