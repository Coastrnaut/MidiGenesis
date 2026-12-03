# Research decisions: RP-151

- **Decision**: Try OpenAlex `search` (`per_page=10`, pages 1-2) per query; on HTTP 429/budget error switch that query
  to Crossref `query.bibliographic` (`rows=10`, offsets 0 and 10). Source recorded per call. **Rationale**: brief caps
  per-page at 10, requires >= 15 screened and forbids adding funds. **Alternatives**: arXiv API (forbidden), Semantic
  Scholar (blocked).
- **Decision**: Screening by title (+ abstract where the source returns one), stance judged against the reason text;
  full text read only for inclusion candidates. **Rationale**: ~700 rows.
- **Decision**: Evidence restricted to open-access PDFs (arXiv/OA publisher). **Rationale**: sha256 and locator
  verification require a local copy; paywall bypass forbidden.
- **Decision**: Directness: R1 music-conflict part direct only if measured on music objectives; R2-R4 direct when the
  selection mechanism (dominance, scalarization, niching, missing-value handling) was tested in multi-objective search
  or generative/LLM systems; `music_domain` true only for music.
- **Decision**: Stance counted once per reason per work.

- Design-file refresh (2026-12-03): data-model.md and contracts/redteam-output.md refreshed to match the delivered files: SearchCall gains `page` and `note`; `source` values as used (crossref, datacite, hal), the openalex|crossref|europepmc enumeration marked outdated; evidence and report fields listed as delivered.
