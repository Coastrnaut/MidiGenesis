# Contract: the class `truncated` (adds one row to the MG-3668 class table)

| class | from | cell | run | next_action |
|---|---|---|---|---|
| truncated | a reply, with or without text, whose final stop reason is `max_tokens` or `model_context_window_exceeded` | held (`factory.reply_truncated`) | goes on | the reply was cut off at the output limit; read what came, then `factory rerun --cell N` |

| continued | a Claude Code answer that the program continued by itself (spec FR-008), arm without `allow_continuation` | held (`factory.cli_continued`) | goes on | Claude Code continued the reply past the output limit; read what came, then `factory rerun --cell N` |

| limit_reached | an error result that names the output token maximum, all replies from the pinned model | failed (`factory.reply_limit_reached`) | goes on | the same settings may well end the same way; choose a lower effort in a new arm |

Rules are tried in this order: `continued` when a continued answer ends with the output limit error and the arm does not allow it, `limit_reached`, model refusal, `continued`, `truncated`, `ok` (text), `malformed` (no text), failures.
The factory ends its Claude Code process at the synthetic message; the process result is `cli.continued`, run end `continued`.
With `allow_continuation` the row `continued` is not used; an unclear join is held with `factory.seam_unresolved`.
The run's arm envelope lists the cell as failed with code `factory.reply_truncated` and reason `held`.
The attempt import refuses both classes with `factory.record_attempt`.
A person can still use `factory rerun --cell N` on a `limit_reached` cell on purpose; the program does not offer it.

Readers of an attempt's text (import, `factory post`, studio) refuse with:

| code | when |
|---|---|
| `factory.reply_incomplete` | (`factory post`) the attempt's class is `limit_reached`, `truncated` or `continued` |
| `factory.joined_unresolved` | the record says that the replies could not be joined |
| `factory.joined_missing` | the record says joined, but `joined.txt` cannot be read |
| `factory.joined_mismatch` | `joined.txt` does not have the sha256 of the record |
| `factory.reply_mismatch` | `reply.txt` does not have the sha256 of the record |

`factory accept-join --run DIR --cell N` shows the seams and the sha256 of the joined text and writes nothing. With
`--author NAME --joined-sha256 SHA` it writes `joined.txt` and `acceptance.json`. It refuses with `factory.accept_join` (exit 2) when no
join waits for a person, the name is missing, the sha256 is another one, the stream does not hold the replies of the record, or the join
is already accepted.
