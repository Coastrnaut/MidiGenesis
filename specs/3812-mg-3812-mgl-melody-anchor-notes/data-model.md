# Data model

**Anchor** (in a section override of a track; at most 64)

| Field | JSON | Rule |
|---|---|---|
| pitch | `pitch`, a note name such as `"D5"` | inside the track's range |
| at | `at`: `{"bar": n, "beat": "b"}`, as in PATCH | bar 1 is the first bar of the section; inside the section |
| length | `length`, a duration such as `"1/4"` | positive; ends inside the section; whole ticks |
| velocity | `velocity`, optional | 1 to 127; 96 if left out |

Anchors of one block do not overlap. The order in the plan is kept when the plan is written again.

**Track range**: REGISTER if both ends are given, otherwise the range of the track's instrument.

A block with anchors has no engine, theme, params, density, variation or mute. Controller curves (`CC`) are allowed.
