# Research: MG-4205 cut reply named

All questions were settled by reading main at 837576e347 and the spec's clarifications; nothing is left open.

## R1. Where the stop reason is read

- Decision: in `dispatchProvider`, right after `p.provider->send(req)`, before settlement is described and before the
  JSON-object check.
- Rationale: it is the one place every studio provider command passes; song create, provider send and the album bible
  all get the same rule (spec clarification 4).
- Alternatives: read it in each command (three copies, the album bible would stay unguarded).

## R2. What counts as cut

- Decision: a delivered reply with `ai::StopReason::MaxTokens`, or a failed one whose failure code is
  `response.truncated` (resilience.cpp:100/170 reports a cut that way). The code is `studio.provider.reply_cut`, which
  maps to exit 10 through the existing `studio.provider.*` rule (studio_core.cpp:184).
- Rationale: the spec's edge cases name both; ContextWindowExceeded is a different limit (the request, not the reply)
  and stays as today.
- Alternatives: treat `pause_turn` as cut too (rejected: it is not an output limit and no studio provider sends it).

## R3. Run record outcome and settlement

- Decision: outcome `cut` (US2 scenario 1), `error_code` `studio.provider.reply_cut`, `exit` 10, `cut: true`,
  `received_bytes`, `received_sha256`, `stop_reason`, `stop_reason_raw`; the settlement stays `Completed` with the
  reported usage (FR-005: the reply was delivered and is charged).
- Rationale: content-free record (clarification 1); a person can see the cut without reading the text.
- Consequence: song create's fallback rule (studio_song.cpp:578) allows `--fallback offline` after outcome
  `provider_failure` only; it must also allow `cut` (clarification 5). `failedResponse` maps the cut to
  `FailureKind::LimitExceeded`, so the planner's attempt record says why it failed.

## R4. How the received text reaches the caller

- Decision: a new optional last parameter `std::string* receivedOnError = nullptr` of `dispatchProvider`; it is set to
  the reply text whenever a delivered reply is refused (cut or malformed). On success the text is in
  `DispatchResult::reply` as today.
- Rationale: the error path returns `Result::fail` and drops the `DispatchResult`; the run manifest must not hold text.
- Alternatives: put the text in `manifestOnError` (rejected: the manifest is written to `--out` and must stay
  content-free).

## R5. One code fence

- Decision: after trimming spaces and line ends, the text starts with a line that is three backticks, optionally
  followed by one word of letters, digits, `-` or `_`; it ends with a line that is exactly three backticks; no other line
  starts with three backticks; and the inner text is a JSON object. Then the inner text is used and `fence_removed: true`
  is set in the run record. Anything else is left as received (and refused as not a JSON object, as today).
- Rationale: clarification 3; a strict rule keeps prose around a fence refused (US3 scenario 2).
- Cut first: the stop reason is checked before the fence, so a cut fenced reply is reported as cut.

## R6. Naming every reply turn in song create

- Decision: `plan.replies` = [{`turn`, `stop_reason`, `fence_removed`}], one entry per delivered reply of the plan
  request (the first turn and the repair turn); the error result after a cut carries the same list and `received`
  {`text`, `bytes`, `sha256`, `stop_reason`, `turn`}. The flow record stores `cut_reply` (its facts only, never the text, by the lead's correction) and
  `replies`, so a later `song status` can show them.
- Rationale: clarifications 1 and 2; AC-1 and AC-3.

## R7. Tests

- Decision: a new mode `cut` in tests/cli/studio/song/song_flow_check.cpp (it already has in-memory projects, consent,
  budget and mock scripts), registered as `core.mg4205.cut_reply`; the mock script writer gains an optional stop reason
  per reply. Each AC check names its planted fault in a comment: stop reason ignored (AC-2), received text dropped
  (AC-3), stop reasons not listed (AC-1), fence not taken off or taken off around prose (AC-4).
- Rationale: the user's way is the studio command line (`st::run`); no provider, no network.
