# Research: MG-4907

- **Decision**: a command of its own, `midigenesis replies`, not `factory replies`. **Rationale**: it reads two kinds of folder; a research
  run isn't a factory run. **Alternative**: two commands; rejected, the person would have to know the kind first.
- **Decision**: also factory folders. **Rationale**: a musician has no other run folder; with research logs alone the command would exist
  but still serve nobody. `factory cells` keeps its own words and next steps and isn't changed.
- **Decision**: recompute from the stored facts instead of trusting a stored `diagnosis`. **Rationale**: one rule for old and new records;
  the stored one is for readers that open the log themselves.
- **Decision**: count only whole flat note entries (`pitch`, `start`, `duration` whole numbers). **Rationale**: this is the answer form of
  the role patches (src/orchestration/result_ingestion.cpp). A chart or plan text would need a tolerant reader; its count is `unknown`.
- **Decision**: the spend file's lines get no new key. **Rationale**: FR-007; they are the money record.
- **Finding**: `normalizeResponse` clears the text of an answer cut by the context window and keeps it in `refusedText`; the length
  is taken from there, or such an answer would look empty.
- **Finding**: an answer cut before any text has HTTP status 200 in its failure (`response.truncated`), and `response.empty` too (MG-1366).
