# Data model: RP-151

Refreshed 2026-12-03 to match the delivered files (`docs/lab/paper/evidence/literature/redteam-C14.json`,
`search-log-redteam-C14.jsonl`, `screening-redteam-C14.csv`). OpenAlex returned HTTP 429 (daily_budget) all session
and was not called keyless (owner rule), so the searches ran on Crossref, the DataCite arXiv client and, for one
post-hoc lookup, HAL.

- **SearchCall** (JSONL line): `ts` (UTC ISO), `rp` = "RP-151", `reason` (R1..R4), `source`, `query`, `page`, `hits`
  (total count reported by source), `screened` (records returned on this call), `note`.
  - `source`: the values actually used are `crossref` (72 calls: 36 preregistered queries x pages 1-2),
    `datacite` (36 preregistered calls, page 1, plus 3 post-hoc known-item lookups) and `hal` (1 post-hoc lookup).
    The planned enumeration `openalex|crossref|europepmc` is outdated: no OpenAlex or Europe PMC call was made.
  - `page`: 1-based result page of a preregistered query run (Crossref rows=10, offset (page-1)x10; DataCite 1 page
    of 10). Absent on the 4 post-hoc known-item lookups, which are not counted in the base rate.
  - `note`: free text on every line: the fallback reason and request parameters (for example
    "OpenAlex HTTP 429 daily_budget; Crossref query.bibliographic rows=10 offset=0"), or for post-hoc lookups what was
    sought and that it is not counted.
- **ScreenedWork** (CSV row): `work_key` (OpenAlex W-id or `doi:`), `title`, `year`, `reason`, `stance`
  (opposes|supports|mixed|irrelevant), `decision` (include|exclude), `exclusion_reason` (required when exclude).
  Unique on (work_key, reason).
- **EvidenceEntry**: `work_key`, `title`, `authors[]`, `year`, `venue`, `doi`, `arxiv`, `url`, `pdf_path`,
  `cache_sha256` (must equal sha256 of `pdf_path`), `locator`, `method`, `finding`, `quote` (< 15 words), `direct`,
  `music_domain` (booleans), `bearing` (opposes | mixed | supports, followed by a short reason-specific explanation),
  `limitations`, `openalex` (W-id or null) and `openalex_note` (why it is null: HTTP 429).
- **ReasonResult**: `reason`, `negation`, `opposing_argument`, `evidence[]`, `audit{missed_contrary[{work_key,
  locator, why}], missed_support[{work_key, locator, why}] (optional), cherry_picking[], overstated_links[],
  directness_disputes[], base_rate_comment}`, `verdict` (stands|narrow|concede|drop), `proposed_wording`,
  `must_answer`, and optionally `sc003_statement`.
- **RedTeamReport**: `claim`, `rp`, `date`, `blind_inputs[]`, `blind_note`, `search_sources` (text: which sources ran
  and why OpenAlex did not), `preregistered_queries{R1..R4: [9 queries]}`, `base_rate{R1..R4: screened, opposes,
  supports, mixed}`, `base_rate_detail{R1..R4: also irrelevant, included}`, `reasons[]`, `evidence_not_verified[{work_key,
  title, stance, why_unverified}]`, `screened_out_in_full_text[{work_key, pdf_path, reason}]`, `claim_verdict`,
  `strongest_counterargument`, `proposed_claim_wording`.
