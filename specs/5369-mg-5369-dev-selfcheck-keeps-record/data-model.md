# Data model: MG-5369

| selfcheck.json in the folder | Check with `--bin-root` | Check with `--dev-bin` or without programs |
|---|---|---|
| not there | saved | saved |
| `mode` is `dev` or `none` | saved | saved |
| `mode` is `registered` | saved | kept, note 1 |
| can't be read, or any other `mode`, or none | saved | kept, note 2 |

"Saved": selfcheck.json is written, and selfcheck-probe.json too when the programs were checked. "Kept": neither is.
