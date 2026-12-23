# Data model: MG-4314

No stored format changes. All fields below live in memory.

## Message size (part of the redaction report)

| Field | Meaning |
|---|---|
| `textLimit` | The limit in bytes that was applied to each message |
| `longestText` | Size in bytes of the longest message after private data was replaced |
| `longestPlace` | `instructions`, `message` or `tool answer` |
| `withheld` | A text was over 8 MiB and could not be checked for private data |
| `tooLong()` | `longestText > textLimit`, or `withheld` |

Rules: sizes are bytes; the size of exactly the limit is allowed; the lowest limit is 16 bytes, as before.

## Refusal

See [contracts/refusal.md](contracts/refusal.md).

## Send report, `mg.ai.send_report/2`

For each route and model:

| Field | Meaning |
|---|---|
| `prepared` | Requests that passed the privacy layer |
| `too_long` | Requests refused with `privacy.text_too_long`. They are not in `prepared`. |

`cut` of version 1 is gone, because nothing is cut. The report was never stored.

## Tool loop event

`shortenedFrom`: the full size in bytes of a tool answer that the loop shortened to its own limit; 0 when it went out whole.

## States of a request

```text
made -> private data replaced -> measured -> too long  -> refused (nothing booked, nothing sent)
                                          -> fits      -> budget -> consent -> sent
```
