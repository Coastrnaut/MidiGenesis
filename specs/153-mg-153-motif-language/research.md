# Research: MG-153 Motif language

## R-153-1 Transform set
- **Decision**: transposition, inversion about a pitch axis, retrograde, augmentation/diminution by exact ratio, fragmentation.
- **Rationale**: the classical motivic operations (e.g. Schoenberg, *Fundamentals of Musical Composition*, ch. on motive variation; standard set-theory operators T_n and I_n) — textbook conventions already reflected by the MG-147 `development` enum. Exact ratios keep durations rational, matching MG-151's exact time model.
- **Alternatives**: diatonic (scale-step) transposition — deferred (needs key context; MG-223 strategy library scope).

## R-153-2 Identity function
- **Decision**: FNV-1a 64-bit over a canonical content string with a version tag (`mot1`).
- **Rationale**: public-domain, trivially reimplementable (independent oracle in tests), deterministic across compilers; content-only so enharmonic spellings and equivalent forms collide intentionally. Collision risk (2^-64 per pair) is acceptable for identity labels; equality checks still compare content where it matters.
- **Alternatives**: SHA-256 (no in-core implementation; heavier), structural hashing of names (not content-stable).
- **Source**: Fowler/Noll/Vo hash, FNV-1a 64 parameters (offset basis 14695981039346656037, prime 1099511628211), IETF draft-eastlake-fnv.

## R-153-3 Cycle handling
- **Decision**: DFS with on-path tracking; report rotated cycle path once.
- **Rationale**: same presentation as MG-150 `mgl.sem.cycle` (rotation to smallest index) for consistency.

Provenance: textbook operations and a public-domain hash; no novel technique claimed. No external code or data used.
