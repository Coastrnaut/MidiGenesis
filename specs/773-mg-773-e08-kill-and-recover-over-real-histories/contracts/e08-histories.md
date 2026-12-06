# Contract: E08 histories (frozen before any run)

| Item | Rule |
|------|------|
| Histories | h = 0..999, seed 20261203 + h, `random.Random(seed)` |
| First commit | song main-NN, NN = (h mod 24) + 1, on main |
| Steps 1..4 | each drawn from commit (another song on main), branch_commit (create draft `d1` once, commit a song on it), merge (d1 into main, only after d1 has a commit; else commit) |
| Songs of steps | `rng.choice` over the 24 frozen songs |
| Stopped step | `rng.randrange(4)` + 1 |
| Stop moment | uniform(0, median duration of that op in calibration) |
| Calibration | 20 histories, seeds 20262203 + k, no stop, not counted |
| Lost | unreadable after reopen, or content_hash or score_hash changed; never reopened -> all accepted lost |
| Outcome order | not_estimable, support (raw p < 0.05 and 0 losses), contrary (any loss), null |

Result keys: `primary.estimate`, `primary.interval`, `primary.p_raw`, `primary.mde`, `primary.n`.
