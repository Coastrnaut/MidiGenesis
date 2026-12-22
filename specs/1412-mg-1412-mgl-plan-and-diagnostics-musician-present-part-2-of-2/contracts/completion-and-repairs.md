# Contract: completion values and conflict repairs

## Completion (`completeAt`, editor Ctrl+Space and Complete)

| Caret after | Context | Values |
|-------------|---------|--------|
| `BAR`, `BARS`, `BARS a..` in SECTION or IN | bar | 1..bars of that section (range end >= a) |
| same in PATCH block | bar | the patch region |
| same in HARMONY | bar | 1..expanded harmony bars |
| `TEMPO ... AT BAR`, `METER ... AT BAR`, `PATCH TRACK x BAR(S)` | bar | 1..song bars |
| `REST`, `RHYTHM` (each value), `PICKUP`, `LENGTH` | duration | whole-tick 1/1..1/32, dotted, triplet |
| `ROLE` | role | roles used by other tracks first, then the rest |

Bars already used by the same kind of item are left out. Every value offered validates at its place.

## Repairs (MG-750 fix-its; `mgl validate --json`, MCP mgl.validate, studio editor Fix)

| Code | Repair (rationale) |
|------|--------------------|
| mgl.parse.duplicate_item | "remove the repeated KW on line N and keep the first one" |
| mgl.arr.duplicate_override | "remove the later IN S block and keep the first one" / "remove the later curve of controller C in section S ..." |
| mgl.motif.duplicate_name | "rename the later declaration 'X' to the unused name 'X_2'" |
| mgl.harm.duplicate_modulation | "remove the later MODULATE at harmony bar B and keep the first one" |

The codes, messages, hints and their order do not change. JSON plans get no text repair for these codes.
