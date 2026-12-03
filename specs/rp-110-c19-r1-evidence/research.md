# Research: Evidence C19-R1

## R1. Are the candidates' cached copies present and intact?

- **Decision**: Use the cached files in `docs/pdf/`. On 2026-12-03 both were present and their sha256 prefixes equal the
  scout records: `arxiv-2010.00330.pdf` (f147a3e9..., Souza et al. v3) and `arxiv-2510.08062.pdf` (f1a7c372...,
  Morreale et al.). The workshop version `arxiv-1910.04223.pdf` is also cached (3f720e38...) but is not a separate
  link. Full hashes are re-checked at implementation.
- **Rationale**: The brief requires a cached PDF with sha256; refetching wastes requests.
- **Alternatives considered**: `out/paper-cache` (legacy fallback) only if a file disappears.

## R2. Identity keys

- **Decision**: Souza et al. keeps the published key `doi:10.1002/cpe.6544`; arXiv 2010.00330 (read text) and the 2019
  WORKS version (arXiv 1910.04223) are recorded as alternative IDs. Morreale et al. keeps `arxiv:2510.08062` unless
  OpenAlex shows a published version whose text is retrieved and matches.
- **Rationale**: Worker brief: same study counts once; prefer the published version.

## R3. Eligibility and directness

- **Decision**: Souza et al. is an evaluated system study (indirect, `music_domain: false`). Morreale et al. is read
  against the brief's opinion-only exclusion: it is merged only if Sec. 2-3 give a reasoned analysis (why post-hoc
  attribution yields only probabilistic provenance and what recording at generation time adds); then `directness:
  "indirect"` (not measured), `music_domain: true`, `verdict` support, limitation "framework paper without empirical
  evaluation; preprint". Otherwise dropped and logged. The scout label "direct" is overridden by the C19 rule
  (measured on music) and the change logged.
- **Rationale**: Lead decision for C19: direct = measured on music; the brief excludes opinion-only pieces.

## R4. No-direct search trail

- **Decision**: No counted or candidate link is measured on music (Foscarin et al. is a partial, uncounted score diff).
  Run at least 6 new queries over OpenAlex and Crossref, for example: "provenance music generation", "music editing
  history provenance version", "symbolic music version control provenance evaluation", "W3C PROV music", "digital audio
  workstation edit history provenance", "music score revision tracking user study", each logged as
  {date, source, query, filters, returned, examined, notes "RP-110: ..."}. Record the one-line
  `no_direct_search` only if none yields a lawfully readable study that measures provenance tracing on music.
- **Rationale**: Umbrella rule (at least 6 logged queries over 2 or more sources); standing decision (one-line string,
  full trail in the search log).
- **Alternatives considered**: Semantic Scholar (blocked); arXiv API (forbidden by the brief).

## R5. Strongest counterevidence and note form

- **Decision**: 4 sentences at most: (1) Miles et al. requirements and Missier et al. provenance differencing,
  plus Souza et al. (backward and forward lineage queries at under 1% overhead) if merged; (2) Morreale et al. (if
  merged): similarity cannot establish a source, so provenance must be recorded at generation time; (3) Foscarin et al.
  only as the limit (after-the-fact diff, minimal-cost edit script, failed on malformed OMR scores); (4) concession:
  all counted and merged evidence is non-music or unmeasured; answered by recording provenance at edit time.
  `argument_note_revision` is created with value 4.
- **Rationale**: Owner's outline rule (counterarguments answered); round-2 reviewer's "all countable evidence is from
  scientific workflows" wording.
