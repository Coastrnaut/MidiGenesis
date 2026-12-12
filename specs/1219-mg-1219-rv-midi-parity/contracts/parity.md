# Contract: CLI MIDI parity (MG-1219)

| Item | API backend | CLI backend |
|---|---|---|
| songs arm | `claude` | `claude-cli` |
| index columns | 9, unchanged | 9, unchanged |
| index command | `real_validation aisong --provider claude[ --model M]` | same + ` --backend cli` |
| `.mid`/`.mgl`/`.mgproj` bytes for equal answers | X | identical to X |
| `final.song_sha256`, `final.plan_sha256` | present when kept | present when kept, equal to API for equal answers |
| fullsong tool_use window outcome | Y | identical to Y |
| `--keep-copy` verify | verified | verified (cost 0.000000) |
