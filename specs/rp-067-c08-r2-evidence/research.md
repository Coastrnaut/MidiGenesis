# Research: Evidence C08-R2

- **Decision**: Merge mirdata (Bittner et al. 2019) into C08-R2 `links` as `indirect`, an analogy.
  **Rationale**: Sec. 4.2 and Figs. 3-5 show that when stored timing is missing, loaders infer it differently and
  melody metrics change; this is why explicit timing matters, but on audio annotations, not MIDI.
  **Alternatives**: drop as off-domain (rejected: the scout proposed include and the analogy is stated honestly);
  contrary (rejected: it supports the reason's rationale).
- **Decision**: Keep the three counted links and their reviewer labels unchanged.
  **Rationale**: lead decision; round-2 review accepted the R2 note.
- **Decision**: Verify identity via the DataCite/Zenodo DOI 10.5281/zenodo.3527749 (title, authors, ISMIR 2019,
  pp. 99-106) and OpenAlex; recompute sha256 of `docs/pdf/repro-mirdata-ismir2019.pdf`.
  **Rationale**: brief requires registry identity and a cached hashed PDF. Pre-check 2026-12-03: hash matches
  (1b5770f5...). Concept vs version DOI difference is recorded if found.
- **Decision**: No new direct-link search. **Rationale**: 1 direct link meets the target. **Alternatives**: search for
  a MIDI-specific timing-ambiguity study (deferred to converge if the lead asks).
