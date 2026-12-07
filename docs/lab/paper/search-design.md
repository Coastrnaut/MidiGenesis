# RP-004 Search design (registered 2026-12-03, before screening)

## Sources and access
Access was probed in [access-probes.jsonl](access-probes.jsonl):
- **Discovery:** OpenAlex Works (owner key, bearer header), Crossref (DOI identity), arXiv API, ACL Anthology,
  ISMIR proceedings pages, publisher OA pages, web search.
- **Semantic Scholar:** unavailable (429, no key).
- **Citation chaining:** OpenAlex `cites:` and `referenced_works` instead.

## Cutoff and coverage
- Search date 2026-12-03, no lower year bound.
- Foundational work is deliberately included, as is recent work from 2023-2026.
- Coverage is **not** claimed to be exhaustive. It is bounded by the sources above, query budgets (at most 60 OpenAlex
  searches per worker) and lawful full-text access.

## Unit of search
- One query family per reason (C##-R#): the reason's key terms, plus synonyms, plus a domain term (music / symbolic /
  MIDI / LLM / software).
- Each query family is followed by a contrary query ("fails", "does not improve", "limitations", "negative result").
- Backward and forward chaining from each included work, at most one hop per reason unless coverage is thin.

## Inclusion
- Scholarly, peer-reviewed articles, conference papers and book chapters, or clearly marked preprints.
- The work reports a finding that supports or contradicts the specific reason.
- The text that was read is accessible, and the locator is recorded.

## Exclusion
- Duplicate versions (preprint and published count once; the published version is preferred).
- Irrelevant topic, opinion-only pieces, marketing, documentation pages, generated citations.
- This repository's own documents or experiments; these go to experiments.md only.
- Retracted works, checked via Crossref `update-to` / relation fields when the work is a candidate.

## Screening schema
Per worker: `evidence/literature/screening-C##.csv`, with columns
`work_key, title, year, stage (title|abstract|full_text), decision (include|exclude), reason, claim_reason`.
Queries go to `evidence/literature/search-log-C##.jsonl` as `{date, source, query, filters, returned, examined, notes}`. The lead
merges both into `screening.csv` and `search-log.jsonl`.

## Deduplication
- Key order: DOI, then arXiv ID, then ACL ID, then a normalized title plus first author plus year.
- Preprint and published versions are linked under one `work_key`; the published DOI wins.

## Counting rules
- A link counts only if `access = full_text`, the locator and finding are recorded, and an independent reviewer
  verdict is `supports`.
- Abstract-only and indirect links are reported separately.
- Standards (MIDI 1.0, MusicXML, W3C PROV) are recorded as `standard` and never fill a scholarly slot.
- The same study counts once per reason.
- Unique works are reported separately from link counts.
