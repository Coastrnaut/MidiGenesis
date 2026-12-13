# Data model

| Item | Rule |
|---|---|
| tempo list | one change per tick, ascending; starts at tick 0 |
| metre list | one change per bar, ascending; starts at bar 0 |
| starts of the metre changes | one tick per metre change, derived, never saved |
| last bar | 2,000,000,000 (0-based) |
