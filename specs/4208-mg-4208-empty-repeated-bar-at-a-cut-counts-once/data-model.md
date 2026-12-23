# Data model: MG-4208

- **Seam** (include/midigenesis/ai/factory.h, unchanged fields): `note` gains the sentence "an empty BAR line (line N) was
  written twice at the cut and counted once"; for `inside_line` seams `reason` gains it too.
- **Empty BAR line**: a `BAR n` line of a pattern followed only by blank or `#` lines up to the next `BAR` line; ended by
  any other line, or by `PAT`, `SECTION` or `END`.
- No new record field, no new status group (FR-002).
