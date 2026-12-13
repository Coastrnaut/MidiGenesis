# Data Model: Cantus harmonisation shows the candidates it rejected

| CounterpointReject | Type | Meaning |
|---|---|---|
| index | size_t | cantus position |
| pitch | int | the rejected counterpoint pitch |
| previous | int | the counterpoint pitch before it, -1 at position 0 |
| rule | string | out-of-scale, dissonance, perfect-start, perfect-end, leap, voice-crossing, range, parallel-perfect, dead-end |

| CounterpointTrace | Type | Meaning |
|---|---|---|
| chosen | vector<int> | the line (same as generateFirstSpecies) |
| rejected | vector<CounterpointReject> | distinct rejections in search order, at most 256 |
| totalRejected | size_t | all distinct rejections found |
