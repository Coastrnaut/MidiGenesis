# Data model: MG-3920

Export report item (existing, unchanged shape): target `score.musicxml`, kind `key_change`, disposition, track -1, tick (the
bar's start), pitch -1, detail.

| Case | Disposition | Detail |
|------|-------------|--------|
| a later change in the same bar replaces it | `dropped` | `key change to <key> at bar N: replaced by a later key change in bar N` |
| its signature equals the bar before | `changed` | `key change to <key> at bar N: same signature as before; written as no change` |

N is the 1-based bar. Changes after the last measure keep their existing item only.
