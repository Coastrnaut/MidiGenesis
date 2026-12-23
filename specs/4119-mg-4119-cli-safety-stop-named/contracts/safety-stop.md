# Contract: safety stop (MG-4119)

## Codes

| Code | Where | Meaning |
| --- | --- | --- |
| `cli.safety_stop` | stream reader, attempt record, studio status | Claude's safety check stopped the reply |
| `factory.safety_stop_unchanged` | `factory rerun --cell N` | refused: the cell's last attempt was a safety stop |
| `factory.reply_incomplete` | `factory post` | also for class `safety_stop` |
| `factory.record_attempt` | `factory record event --attempt` | refused: the attempt is no finished answer; the class is named |
| `factory.from_cell_refused` | `factory record from-cell` | the same for from-cell |
| `factory.safety_retry_limit_reached` | attempt record | held: the second try reached the output maximum |
| `factory.safety_retried` | attempt record | held: the answer came from Claude Code's own second try |
| `factory.safety_retry_unaccepted` | `factory post` | refused until a person accepts that answer |
| `factory.accept_retry` | `factory accept-retry` | refused: wrong class, wrong sha256 or already accepted |

## Words

- `cli.safety_stop` message: "Claude's safety check stopped this request; it was not sent again. Write the brief
  differently, or leave this song out."
- Attempt next step: "Claude's safety check stopped this request; it was not sent again. Write the brief differently in a
  new plan, or leave this song out."
- Rerun refusal: "cell N was stopped by Claude's safety check; it is not sent again unchanged. Write the brief differently
  in a new plan (a new run folder), or leave the song out."
- Status note for old records: "cell N: a safety stop recorded under an older name (CODE)".

## Rules

1. Order: void, API key source, model swap, no result, max turns, max budget, usage limit, **safety stop**, execution
   error, throttle, login, overload, unknown error.
2. A user line with `isSynthetic` and `refusal_retry` true is no continuation.
3. A safety stop never halts or pauses a run, never counts toward `factory.repeated_error`, is classified before the
   continuation and output-limit rules, and is never joined or posted.
4. A last attempt is a safety stop when its code is `cli.safety_stop`, or its code is `cli.model_swap`,
   `cli.error_result` or `factory.cli_continued` and its stream.jsonl shows a safety stop (a result with stop_reason
   `refusal`, the system event or a retry line) and no model other than `<synthetic>` and the pinned one.
5. An ok answer after one or more retry lines is held as `safety_retried` (before the continuation rules) until
   `factory accept-retry` writes `acceptance.json` (schema `mg.factory.retry_acceptance/1`), when the arm allows no
   continuation or model text came before the stop. Otherwise it is an answer (class `ok`) with the `safety_stop` block as its
   mark, and nobody has to accept it.
6. Next step of `safety_retried`: "Claude's safety check stopped the first answer and Claude Code tried again by itself;
   read reply.txt, then accept it with factory accept-retry --cell N --author NAME --reply-sha256 SHA, or leave the song
   out."
7. A song is filed or built only from class `ok` with state `replied`, or from class `safety_retried` with a person's
   acceptance. Every other class is refused by name. The mark `safety_stop` {stops, retries, category, accepted_by} goes into
   the result event and into the header's `from_cell` part.
