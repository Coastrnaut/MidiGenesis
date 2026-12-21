# Contract: combined mode and baseline (MG-3806)

`studio screen --references FILE --mode combined --score FILE` and the option `ScreenMode::Combined`.

The report has the fields of the mode `top`, with these differences:

| Field | Content |
|---|---|
| `mode` | `combined` |
| `outcome` | `hit` only when `spans.entries` is not empty |
| `outcome_rule` | the rule in words |
| `matches[].hit`, `matches[].run_hit` | true only when the reference also has a span on that song track |
| `matches[].below_minimum_span` | true on a row that would be a hit in the mode `top` and has no such span |
| `spans` | `version` `mg-3806/1`, `lines`, `minimum`, `tolerance`, `entries`, `dropped`, `short_matches`, `longest_short` |
| `within_song_reuse` | `note` (never a hit), `entries`, `dropped` |
| `baseline` | as in data-model.md |

`originality_screen.json` of a bundle: the report of the mode `top`, unchanged, plus `baseline`. Without references the
baseline has `status` `absent` and the reason "no reference sources".

The reports of the modes `top` and `all_voice` of the studio command and the tool `score.screen` are unchanged.
`--mode` with another name is refused with `studio.usage.mode` as before.
