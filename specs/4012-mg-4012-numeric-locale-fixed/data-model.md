# Data model: MG-4012

No stored format changes. run.json keeps its fields; the pinned cap and worst case are the plain decimals read.

| Name | Rule |
|------|------|
| Plain decimal | `[0-9]+(\.[0-9]+)?` in words: digits, then at most one point followed by digits; read to the last character; no sign, space or comma |
| Range | each option keeps its own (cap and worst case above 0 and at most 100000; percent 0..100; tempo 40..200) |
| Number format | LC_NUMERIC "C" after the application object; every other category unchanged |
