# Contract: texts (MG-4307)

`<mode>` is the refusal's own text, unchanged (it names the mode and where to change it).

| Text | Case | Wording |
|---|---|---|
| A | songs left | unchanged: "<mode>; the batch is paused and no further song was touched; start it again to go on" |
| B | none left | "<mode>; the account's usage after the last song could not be read, so the batch is paused. Every song of this start was sent; nothing is left to send. Start it again to finish the batch; that sends nothing" |
| C | stopped song, songs left | unchanged |
| D | stopped song, none left | "cell N: <reason>; the batch is paused. No other song is left to send; this one is sent again only by factory rerun" |
| W1 | wait before a repeat | "<mode>; the provider had refused the request because of its rate limit, and the program was waiting to repeat it; nothing more was sent" |
| W2 | wait for the pace | "<mode>; the program was waiting for the pace of requests; nothing was sent" |

Codes: `net.offline` or `net.local_only`. A start after text B: exit 0, "done", 0 songs; with a release still open: exit 4, `factory.pilot_hold`.

Guide, `docs/guides/ai-composer.md`, with what **Offline** does to a batch: "If you choose it while the last song is being made, the finished song is kept and the batch still shows as paused; **Resume** ends it without sending anything."
