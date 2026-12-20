# Contract: fallback records (MG-2605)

- `gen::refusalStage(code)` -> "validation" | "engine" (rule above).
- `runWithFallback`: when the requested engine fails, the record keeps `code`, `message` and sets `stage`; this holds
  whether a fallback writes the section (`used` set) or not (`used` empty).
- MGL compile with fallback on: one `mgl.compile.engine_fallback` warning per fallback cell (text unchanged) and one
  `FamilyFallback` row with `code` = the refusal code and `stage`.
- Unchanged: announcement text, song report notes, studio JSON, notes.
- Check: CTest `backlog.r8_332.ac01_validation_and_compiler_codes_separate` (`fallback_stage_check: OK`).
