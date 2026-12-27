# Contract: chart-replace entry refusals (MG-4142)

| Mistake | Code | Exit | Message starts |
|---------|------|------|----------------|
| entry not an object | chart.replace.field | 5 | `REQ line N: [chart.replace.field] lanes[I]: each lanes entry is an object {lane, notes[, generated]}` |
| stray field F | chart.replace.field | 5 | `... lanes[I].F: unexpected field (a lanes entry holds lane, notes and generated)` |
| `section` in lanes | chart.replace.field | 5 | `... lanes[I].section: a lanes entry replaces the whole lane and has no section; put a section entry in scopes` |
| missing F | chart.replace.field | 5 | `... scopes[I]: the field F is missing (a scopes entry holds lane, section, notes and generated)` |
| `lane` not a string | chart.replace.field | 5 | `... lanes[I].lane: a lane code string` |
| unknown lane code | chart.replace.lane | 2 | `... lanes[I]: Unknown lane: NOPE` (unchanged) |

All other refusals unchanged. `--out` is never written on a refusal.
