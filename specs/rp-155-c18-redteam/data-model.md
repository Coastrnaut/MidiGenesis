# Data model: RP-155

- **SearchCall** (JSONL line): `ts` (UTC ISO), `rp` = "RP-155", `reason` (R1..R4), `source` (crossref|datacite|openalex),
  `query`, `hits` (total count reported by source), `screened` (records returned on this call), `note` (deviation).
- **ScreenedWork** (CSV row): `work_key` (`doi:` or `arxiv:`), `title`, `year`, `reason`, `stance`
  (opposes|supports|mixed|irrelevant), `decision` (include|exclude), `exclusion_reason` (required when exclude).
  Unique on (work_key, reason).
- **EvidenceEntry**: fields per the brief schema; `cache_sha256` must equal sha256 of `pdf_path`; `quote` < 15 words;
  `direct`, `music_domain` booleans; `bearing` in {opposes, mixed, supports}.
- **ReasonResult**: `reason`, `negation`, `opposing_argument`, `evidence[]`, `audit{missed_contrary, cherry_picking,
  overstated_links, directness_disputes, base_rate_comment}`, `verdict` (stands|narrow|concede|drop),
  `proposed_wording`, `must_answer`.
- **RedTeamReport**: `claim`, `rp`, `date`, `blind_inputs`, `preregistered_queries`, `base_rate`, `reasons[]`,
  `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording`.
