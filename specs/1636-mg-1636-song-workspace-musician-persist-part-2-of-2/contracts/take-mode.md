# Contract: take placement with offset and mode (core, Qt-free)

| Call | Result |
|------|--------|
| `compensate(take, 0)` | equal to `take` |
| `compensate(take, 40)` | every on/off 40 ms earlier, clamped at 0, length >= 1 ms |
| `compensate(take, -1)` / `(take, 501)` | `record.offset_range`, nothing returned |
| `applyTakeMode(c, t, n, Overdub, s, e)` | same song as `applyTake(c, t, n)`; removed 0 |
| `applyTakeMode(c, t, n, Replace, s, e)` | notes of t with start in [s, e) removed, n added; other tracks and notes byte-identical |
| locked track, locked note in span, region lock hit | `edit.locked`, `c` unchanged |

Refusal codes are product-facing: `record.offset_range`, `record.span`, plus the existing `record.*` and `edit.locked`.
