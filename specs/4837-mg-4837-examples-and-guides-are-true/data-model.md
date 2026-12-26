# Data model: MG-4837

| Item | Value | Rule |
|---|---|---|
| Finding | `lint.harmony.cadence_not_realised` | warning; one for each cadence of the song that isn't realised |
| Message | compile's words, then "(compiled with seed 1)" | names the cadence, its bar, the reason |
| Place | the harmony's line, `/harmonies/N/cadences` | |
| Hint | compile's hint | more notes in the cadence bar, a register that holds the target |
| `rulesRun` | lists the rule only when it reports | as for `lint.engine.precondition` |

No stored format changes.
