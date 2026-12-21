# Contract: `studio album bible` and `studio album opinion`

```text
studio album bible   --project DIR --prompt TEXT --provider mock:FILE|replay:FILE [--approval CODE] [--session NAME] [--max-tokens N]
studio album opinion --project DIR [--prompt TEXT] [--provider mock:FILE|replay:FILE [--approval CODE]] [--session NAME] [--max-tokens N]
```

| Given | Outcome | Exit | Stored |
|---|---|---|---|
| no `--approval` | `announced`: `system`, `text`, `receiver`, `max_tokens`, `approval` | 0 | nothing |
| the code of this announcement, good reply | `stored` | 0 | one album revision, or one opinion |
| the bible the album already has | `unchanged` | 0 | nothing |
| `album opinion` without `--provider` | `listed`: `opinions`, oldest first, each with `current` | 0 | nothing |
| `--dry-run` with the code | `would_send` | 0 | nothing |
| another code | `studio.refused.approval` | 7 | nothing |
| no album | `ws.album.none` | 7 | nothing |
| `album bible` without a receiver | `studio.usage.provider` | 2 | nothing |
| a local or cloud model | `studio.provider.unavailable_in_cli` | 7 | nothing |
| no consent / no budget | `studio.consent.required` / `studio.budget.*` | 8 / 9 | nothing |
| refused, failed, cancelled or timed-out call | the pipeline's `studio.provider.*` | 10 | nothing |
| a reply that is no valid bible or opinion | `studio.provider.invalid_reply`, with the album's reason | 10 | nothing |

A call that was made shows its run manifest in `call`. It is made once, never again by itself, and never by another receiver.
If the album changed while the call ran, the store refuses the bible with `ws.album.stale`; nothing is stored.
