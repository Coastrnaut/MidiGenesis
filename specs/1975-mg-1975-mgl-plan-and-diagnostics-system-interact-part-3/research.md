# Research: MG-1975

- **Decision**: Opt-in block appended to the system text. **Rationale**: keeps every default request and every pinned
  plan.system text unchanged; experiments can turn it on per arm. **Alternative**: a plan.system v4 with the lessons
  (changes the default when it becomes newest, and doubles the system texts).
- **Decision**: Lesson texts are summaries in this repository's words of the source section, with the numbers checked
  against the engines' own minimum registers (kMinRegister = 24 in the canonic, counterpoint, groove and rhythm grammar
  engines) and the chord table (maj9, m9, m11, 9, 13, maj13, m13, 7#11, 6/9, add9 all parse). **Alternative**: copying the
  notes verbatim (longer, and carries listening-free phrasing that could read as a claim).
- **Decision**: v1 (MG-593) prompts never get the block. **Rationale**: v1 is historical and frozen.
