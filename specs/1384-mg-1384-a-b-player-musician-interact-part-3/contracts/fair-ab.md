# Contract: fair pair

| Function | Result |
| --- | --- |
| make a fair pair (workspace, branch, request) | the pair, or an error; the branch is never changed |
| read the origin (workspace, candidate) | the recorded seed, tracks, bars, starting version and method, or "not recorded" |
| judge two origins | fair, or the list of what differs |

Errors: `fair_ab.track` (no such track), `fair_ab.bars` (range outside the song), `fair_ab.side_a` and `fair_ab.side_b` (that
side could not be made; the reason of the job follows). All other errors come from the existing services unchanged.

Text of a side: "A: seed 7, track Lead, whole song, plain generation" or "B: no seed recorded".
Text of the verdict: "Fair pair: same seed, track, bars and starting version." or "Not a fair pair: the seeds differ."

Tests: `cli.candidate.fair_ab_seed_lock`, `gui.ab_audition.fair_pair`.
