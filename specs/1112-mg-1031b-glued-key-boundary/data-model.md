# Data model: MG-1031b

| Family | Start | Body | Minimum | Glued start allowed after |
|--------|-------|------|---------|---------------------------|
| GitHub | `gh` + `p o u s r` + `_` | letters, digits | 20 | any byte |
| AWS | `AKIA` | capital letters, digits | exactly 16 | any byte |
| Slack | `xox` + `a b p r s` + `-` | letters, digits, `-` | 10 | any byte |
| generic | `sk-` | letters, digits, `_`, `-` | 20 | `-`, `_` (and today's non-key byte or text start) |
| Anthropic | `sk-ant-` | letters, digits, `_`, `-` | 8 | anywhere (unchanged, first stage) |
