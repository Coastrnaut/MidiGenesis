# Contract: `form.section_exact_repeat_share`

| Field | Value |
|---|---|
| family, category, kind, version | `literature`, Longform, descriptor, 1 |
| raw and normalized value | exact repeats / compared transitions, 0..1 |
| confidence | min(1, compared transitions / 6) |
| unknown | fewer than two sections; no transition with a pitched note |
| advisory range | 0.05..0.4 around the published 0.2, uncalibrated |
| explanation (known) | `R of T section transitions play the previous section again` |
| source | Dai, Zhang and Dannenberg 2020, arXiv:2010.07518, Sec 4.1-4.2, with the adaptation stated |

Planted values: A A B 0.5; A B A 0; A A A 1; one pitch, one duration or a semitone shift changed: 0.
