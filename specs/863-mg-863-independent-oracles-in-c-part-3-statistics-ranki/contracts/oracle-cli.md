# Contract: `mg_oracle_stats` command line

| Command | Output (stdout) | Exit |
|---|---|---|
| `plan <kind> <work> [--lab D] [--only S]` | none; writes `<work>/plan.txt` | 0, 2 usage/IO |
| `check calibration <work> [--perturb C:F:D]` | `MISMATCH ...` lines (first 20), `<n> targets, <m> mismatches; pooled held-out coverage <x>` | 0 / 1 / 2 |
| `check ranking <work> [...]` | `<n> candidates x <p> policies, <m> mismatches` | 0 / 1 / 2 |
| `check study <work> [...]` | `<k> cases, <m> mismatches` | 0 / 1 / 2 |
| `check validity <work> [...]` | `<k> cases, <m> mismatches` | 0 / 1 / 2 |
| `check song-fit <work> --lab D [--only S] [...]` | per-value lines, `compared values: <n>, worst delta: <w>, tolerance: 0.02`, `song_fit_oracle: OK` | 0 / 1 / 2 |
| `reference-song <bundle>` | JSON report with `problems` | 0 / 1 / 2 |
| `math` | the eight reference lines of the former math oracle | 0 |
| `euclid k,n ...` | `E(k,n)=x..x.` per argument | 0 / 2 |
| `xoshiro [seed]` | three hex outputs | 0 / 2 |

Exit codes: 0 no mismatch; 1 mismatch or failed predicate; 2 usage error or unreadable/missing input (message names the
file). `--perturb <case>:<field>:<delta>` adds `delta` to one product value in memory (parity test support only).
