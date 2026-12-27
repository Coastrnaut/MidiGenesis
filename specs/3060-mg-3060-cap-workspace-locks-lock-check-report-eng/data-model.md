# Data Model: MG-3060

## SettingChange (computed)
| Field | Rule |
|---|---|
| setting | one of: channel, program, muted, solo, role, engine, group, name, source route, controllers (this order) |
| before, after | display text: channel 1..16; booleans on/off; controllers as event counts |

Text form: `<setting> <before> to <after>`, joined with ", ".
