# Research: Evidence C08-R1

- **Decision**: Merge Polfreman et al. 2006 into C08-R1 `links` as `indirect`.
  **Rationale**: its locator (Sec. 2, p. 231) states generic MIDI files remain loadable when proprietary sequencer data
  is not; this is exchange across tool generations, not a test on symbolic-music generation.
  **Alternatives**: contrary entry (rejected: it supports exchange); direct (rejected: no mechanism tested).
- **Decision**: Keep the three counted links and their reviewer labels unchanged.
  **Rationale**: lead decision: review labels are authoritative; round-2 review accepted the R1 note.
  **Alternatives**: re-label MusPy/Partitura (rejected: not the worker's call).
- **Decision**: Verify identity via Crossref DOI 10.1017/S1355771806001543 (title, authors, year, journal 11(3),
  pages 229-242) and OpenAlex; recompute sha256 of `docs/pdf/repro-timetorewire-os2006.pdf`.
  **Rationale**: brief requires registry identity and a cached hashed PDF. Pre-check 2026-12-03: hash matches the
  candidate (e6eb5a01...).
  **Alternatives**: publisher PDF (paywalled; rejected).
- **Decision**: No new supporting search. **Rationale**: P2, 3 counted, 3 direct. **Alternatives**: search for a
  second toolkit that writes MIDI to close the "MusPy only" gap (deferred; converge may append it if the lead asks).
