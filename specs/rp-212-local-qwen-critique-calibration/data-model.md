# Data model: RP-212

| Entity | Fields | Rules |
|---|---|---|
| Base song | id B1..B8, path, sha256, tracks (bass, melody, second pitched, drums) | new research MGL; hashed before sends |
| Faulted version | base, class (6), size (2), planting seed, command, path, sha256, planted yes/no | labels from construction |
| Send | version, seed (1-3), prompt sha256, reply sha256, parsed, cited fact ids, technical failure | 312; one retry for technical failure only |
| Judgment unit | version, family, label 0/1, flag per seed, majority flag | 144 = 96 positive + 48 negative |
| Calibration row | class x size: n, flagged, recall, Wilson 95%; family: clean n, false flags, rate, Wilson 95% | filled after T6 |

State: protocol `hashed` → path `amended` → bases/versions `hashed` → sends `logged` → table `filled`.
