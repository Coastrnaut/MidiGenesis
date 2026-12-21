# Data model: MG-3487

| Item | Values | Rule |
|---|---|---|
| Song metadata `mgl.sound_rules` | `2` or absent | written by compile when a rules-2 note could differ from rules 1; absent means "old or not affected" |
| Compile option sound rules | 1, 2 (default) | 1 = output before MG-3487 |
| Reproduce result `sound_rules` | 1 | present only when rules 1 were used |
| Strategy version of `arp_*` | 2 | was 1 |
