# Research: Evidence C19-R3

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use `docs/pdf/`. On 2026-12-03 both were present with sha256 prefixes equal to the scout records:
  `tismir258-copyright.pdf` (031ce5af..., Stober and Dornis, published TISMIR PDF) and `arxiv-2105.05241.pdf`
  (7f8c4367..., Bandy and Vincent v1). Full hashes re-checked at implementation.
- **Alternatives considered**: `out/paper-cache` only if a file disappears.

## R2. Identity keys

- **Decision**: Stober and Dornis: `doi:10.5334/tismir.258` (Crossref; arXiv 2502.15858 recorded). Bandy and Vincent:
  `arxiv:2105.05241` for the version read; OpenAlex W3191483612 and the NeurIPS Datasets and Benchmarks twin recorded;
  the key changes to the proceedings identifier only if that text is retrieved and the locator matches.
- **Rationale**: Worker brief: one study, one link; prefer published only when read.

## R3. Eligibility and directness

- **Decision**: Stober and Dornis is a peer-reviewed legal overview with cited law: eligible if Sec. 3.3.3 and the
  opening of Sec. 4 (p. 617) give a reasoned argument; finding worded "the authors argue"; `directness: "indirect"`
  (argued, not measured; relabelled from the scout's "direct", logged); `music_domain: true`; limitation: training
  data, not reference material. Bandy and Vincent is a measured documentation audit of a text corpus: indirect,
  `music_domain: false`.
- **Rationale**: Lead decision for C19 (direct = measured on music); brief's opinion-only exclusion.

## R4. Strongest counterevidence and note form

- **Decision**: 4 sentences at most: (1) Gebru et al. propose documenting collection process and licence; Stober and
  Dornis (if merged) argue that documenting data sources is what lets rightholders and developers assess rights;
  (2) audits show tracing works: Longpre et al. (text), Bandy and Vincent (if merged: duplicates and restrictive
  notices surfaced in BookCorpus), Agnew et al. (music, Lakh MIDI's inherited non-commercial licence);
  (3) concession: metadata is often missing, wrong or inherited (Longpre et al.; a third of music datasets likely
  infringing, Agnew et al.), so it documents origins only when present and verified; (4) transfer limit: the
  evidence concerns datasets and training data, not per-reference records. `argument_note_revision` → 4.
- **Rationale**: Round-2 note verdict (sound; Gebru is a proposal, not an audit); owner's outline rule.
