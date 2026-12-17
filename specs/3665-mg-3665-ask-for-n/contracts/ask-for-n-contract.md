# Contract: ask for N songs (MG-3665)

| Sentence | Result |
|---|---|
| "make 12 funk songs" | batch: 12, funk, note "" |
| "twelve industrial songs with a long intro" | batch: 12, industrial, note "with a long intro" |
| "make 3 funk songs" | batch: 3, pilot 3 (no release step) |
| "a funk song at 104 BPM" | not a batch (single Create, MG-3660) |
| "make 2000 funk songs" | refused `factory.ask.count` |

| View action | Sends |
|---|---|
| plan shown | 0 |
| Approve | pilot = min(4, N) |
| (nothing) | 0 more |
| Release | N - pilot |

Object names: `factoryAskView`, `factoryAskApprove`, `factoryAskRelease`, `factoryAskStatus`.
