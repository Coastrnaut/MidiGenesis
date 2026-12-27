# Data model: MG-4139

## RangeUse (analysis, new)
| field | meaning |
|---|---|
| track | track name |
| instrument | catalogue name of the range used |
| low, high | MIDI notes |
| source | "program", "tuning" or "role_default" |

## GateResult (extended)
- `rangeCheckVersion` = 2; `ranges`: one RangeUse per range-checked track, in track order.
