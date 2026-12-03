# Research: Evidence C19-R4

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 all three were present with sha256 prefixes equal to the scout records:
  `epjds2023-novelty.pdf` (f2bdd22d...), `scirep2024-liking-creativity.pdf` (1e3934d5...),
  `fpsyg2023-liking-predictability.pdf` (cb20ba6c...). Full hashes re-checked at implementation.
- **Alternatives considered**: `out/paper-cache` only if a file disappears.

## R2. Identity keys

- **Decision**: All three keep their published DOIs (Crossref): O'Toole and Horvat `doi:10.1140/epjds/s13688-023-00377-7`
  (arXiv 2206.07754 recorded), Zioga et al. `doi:10.1038/s41598-024-70027-z`, Albury et al.
  `doi:10.3389/fpsyg.2023.1175682`. Authors, year and venue are taken as Crossref resolves them.

## R3. Placement and directness

- **Decision**: `links` (supports) for each verified candidate whose finding is non-monotonic or context-dependent;
  `contrary` (with bearing) only if the read finding is a monotonic positive novelty-value relation. Directness by the
  C19 rule: O'Toole and Horvat direct (audio features and lyrics, observational), Zioga et al. direct (symbolic note
  probabilities from IDyOM, listener ratings), Albury et al. direct (melodies, listener ratings). Each `counterevidence`
  field states the inverted-U relation (novelty related to value within a range).
- **Rationale**: Spec clarification; the round-2 reviewer asked that an inverted-U statement cite a work.

## R4. Statistics to check at the locator

- **Decision**: Zioga et al.: quadratic effect F(1,39)=21.97 (Results, p. 7), 40 non-musicians. O'Toole and Horvat:
  Billboard Hot 100 1974-2013, rise-then-decline of success probability with novelty (Sec. 6, Figs. 5-6). Albury et
  al.: quadratic better than linear fit of liking on rated predictability; context changes both (Results, Fig. 4).
  Any mismatch is corrected in the merged finding and logged in the verification table.

## R5. Note form

- **Decision**: 4 sentences at most: (1) Ritchie separates novelty from value as distinct criteria; Peeperkorn et al.:
  higher temperature weakly raises novelty and lowers coherence; (2) music measurements: Madison and Schiolde (liking
  rose with familiarity), and, if merged, O'Toole and Horvat, Zioga et al., Albury et al. (liking and success peak at
  intermediate novelty or predictability and shift with context); (3) concession: novelty is related to judged value,
  but non-monotonically, so it cannot rank merit; (4) limits: liking and chart success are proxies for merit, and only
  O'Toole and Horvat measure novelty against a reference set. `argument_note_revision` → 4.
- **Rationale**: Round-2 verdict "sound with edit"; owner's outline rule (concede, do not deny).
