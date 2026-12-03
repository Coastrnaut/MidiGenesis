# Research: Evidence C15-R1 (RP-094)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate roles
- **Decision**: MPB Corpus (doi:10.5334/tismir.357) and Classical NCT (doi:10.2197/ipsjjip.34.998) go to `links`;
  Reed (doi:10.30535/mto.28.2.6) goes to `contrary`.
- **Rationale**: MPB classifies each structural melody note by its function relative to the chord and summarises an
  anchoring index that differs between repertoires; Classical NCT shows expert-annotated chord/non-chord status with
  distinct durational and metric profiles. Both answer "why believe chord context defines measurable pitch
  relations?". Reed shows melody and chords can be deliberately stratified, so chord fit is genre-relative; that
  limits the reason (a target, not a maximum) rather than supporting it.
- **Alternatives**: Reed as support (rejected: it shows a case where the measure misreads the music).

## D2 Directness
- **Decision**: MPB and Classical NCT proposed indirect (scout: direct); Reed contrary (no directness count).
- **Rationale**: Reviewer precedent on this reason labels Dai et al. (corpus analysis of chord-relative pitch,
  no generation) indirect; the round-2 review labels win over worker fields. Both labels are recorded so the
  re-reviewer can decide.
- **Alternatives**: Keep the scout's "direct" (rejected: inconsistent with the reviewed Dai label on the same reason).

## D3 Identity route
- **Decision**: Crossref `works/<doi>` for each DOI (title, authors, year, venue, volume/pages); OpenAlex by DOI for
  the OpenAlex ID. Registry values win over candidate fields (both 2026 items: check issue and pages).
- **Alternatives**: Publisher pages only (fallback if Crossref lacks a field).

## D4 Full-text check
- **Decision**: Recompute sha256 of the three cached PDFs (pre-check 2026-12-03: all match the recorded hashes) and
  read the locators: MPB Sec 4 (pp. 572-573) and Sec 5.4, Figs 11-12, Table 6 (pp. 577-579); Classical NCT abstract,
  Sec 2.2-3, Figs 6-7; Reed paras [1.1.1]-[1.2.4].
- **Rationale**: The brief requires the implementer to read each locator; the source URLs are OA publisher copies.

## D5 Reed limitations field
- **Decision**: Add a `limitations` field (the candidate has none) with a limitation read from the text (analytic, example-based argument
  on one rock idiom; the 2,266 count is cited from other work, not computed by the author).

## D6 Argument note
- **Decision**: Entailment from Yeh, Choi (direct: chord-relative measures defined and computed on generated
  melodies) and Dai (corpus structure); merged items named only "(pending re-review)". Strongest counterevidence:
  maximal chord fit is not better (Yeh: conservative; MuseGAN overshoot), loss-lowering conditioning did not
  necessarily match data statistics (Genchel, reviewer wording), and Reed's divorce idiom if merged; concession:
  supports checkability with human-referenced target ranges, not maxima.

## D7 Duplicate check and Genchel wording
- **Decision**: Compare work_key, DOI and arXiv ID against all C15-R1 links and contrary items before merging.
  Confirm the Genchel bearing already carries the reviewer wording (lead pass 2026-12-03); edit only if it differs.
