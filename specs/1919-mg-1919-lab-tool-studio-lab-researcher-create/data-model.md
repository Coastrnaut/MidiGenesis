# Data model: MG-1919

`mg.stats.paired/1` result (existing) gains exactly one of:

| Key | Type | When |
|---|---|---|
| `rank_biserial` | number in [-1, 1] or null | zero method wilcox, drop, or permutation test |
| `rank_biserial_pratt` | number in [-1, 1] or null | zero method pratt |

Null when W+ + W- = 0; the existing `reason` then reads "no non-zero differences" (or "no units" for no differences).
`zeros` (existing) is the zero count reported beside it.
