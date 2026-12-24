# Contract: how a Claude Code reply ended (MG-4619)

Codes (product-facing; tests and records name them):

| Code | Where | Meaning | Resent? |
|---|---|---|---|
| `cli.empty_reply` | provider (stream reader) | success result with empty or whitespace text and no tool calls, whose stop is not max_tokens or the context window (an empty cut reply stays ok with its stop) | never |
| `route.cli.reply_cut_off` | Claude Code verb route, call record | reply stopped at the output limit or the context window; text shown, never applied | never |
| `route.cli.reply_empty` | Claude Code verb route | the provider's `cli.empty_reply` as the verbs see it | never |
| `proof_e.reply_cut_off` | Proof E writer | the write reply's song is cut off; no draft commit, no repair | never |
| `chart.repair.reply_cut_off` | Proof E repair | no stop reported and the block is shorter than the block sent; not applied | only a send the person confirms |

Unchanged: `route.api.reply_cut_off`, `cli.cancelled`, `route.cli.stopped_by_settings`, factory classes.

Stop-reason handling by caller:

| Caller | max_tokens / context | not reported | empty |
|---|---|---|---|
| Verb route (Create, GlobalChange, SectionEdit, Ask) | refused `route.cli.reply_cut_off` | shape checks; Ask adds T5 | `route.cli.reply_empty` |
| Proof E writer | send fails (transport) | refused when cut (`cutOff`) | send fails |
| Proof E repair | attempt failed (transport) | length check | refused (existing `chart.repair.reply`) |
| Factory classify | `truncated` held (unchanged) | `truncated` held when no END OF SONG | `malformed` failed (code `cli.empty_reply`) |
| Tool loop | `tool.truncated` (unchanged) | like end_turn, in the turn loop and the final turn without tools; with tool calls `tool.protocol` | `cli.empty_reply` failure |

User-visible texts (each waits for the owner's yes): T1-T6 in spec.md "Owner texts". No text sent to the AI changes.
