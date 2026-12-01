# Research: MG-466 Composer journey gate

## R1 - One end-to-end vertical slice

- **Decision**: One journey over one real workspace file, every step checking its durable effect, with a full
  close/reopen of the studio window.
- **Rationale**: autocreator.md section 7 asks for a vertical slice (create -> edit -> generate -> persist -> reopen ->
  approve -> export) before claiming integration; the MG-356 persistence matrix and MG-376 session gate cover crash
  points, so this gate covers the composer path end to end.
- **Alternatives**: per-feature tests only (rejected: they do not show the features work together).

## R2 - Mocks and real checks

- **Decision**: No provider object is constructed; budget rows are scripted; the report states real API and listening
  are owner-pending.
- **Rationale**: constitution V/VI (mocks never count as real models; listening only when performed); the source used
  by MG-496 (S794, test doubles) applies.

## Sources

No new source; reused S794 (test doubles), S459 (SQLite durability, via MG-356).
