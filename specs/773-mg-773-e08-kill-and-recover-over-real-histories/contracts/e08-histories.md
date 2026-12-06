# Contract: E08 histories (frozen before any run)

| Item | Rule |
|------|------|
| Histories | h = 0..999, seed 20261203 + h, `random.Random(seed)` |
| First revision | song main-NN, NN = (h mod 24) + 1, imported with the runner's `workspace_import` (seed 20261203 + h) |
| Steps 1..4 | each drawn from commit (another song on main), branch_commit (create draft `d1` once, commit a song on it), merge (d1 into main, only after d1 has a commit; else commit) |
| Songs of steps | `rng.choice` over the 24 frozen songs for a commit on main; a branch_commit recompiles the history's own song with seed + step (so merges can apply cleanly); a merge refused with conflicts (exit 7, nothing written) is recorded, not accepted |
| Stopped step | `rng.randrange(4)` + 1 |
| Stop moment | uniform(0, median duration of that op in calibration) |
| Calibration | 20 histories, seeds 20262203 + k, no stop, not counted; fixed steps branch_commit, merge, commit (another song), branch_commit so every type completes |
| Lost | unreadable after reopen, or content_hash or score_hash changed; never reopened -> all accepted lost |
| Outcome order | not_estimable, support (raw p < 0.05 and 0 losses), contrary (any loss), null |

Result keys: `primary.estimate`, `primary.interval`, `primary.p_raw`, `primary.mde`, `primary.n`.
