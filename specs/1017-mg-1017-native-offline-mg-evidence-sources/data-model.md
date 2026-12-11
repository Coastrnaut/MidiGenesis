# Data model: MG-1017

## rule-v1.json (schema mg.r8.sources_rule/1)
`{schema, version: 1, countable: {identity_prefix: "ok", locator_checked_prefix: "yes", finding_accurate_prefix:
"yes", verdict: "supports", link_access: "full_text"}, norm_key: "trim-lower", review_order: "round-numeric",
verdict_map: {reject: rejected, partial: partial, weak: partial, supports: not_counted}, provenance_revision_gate: 3}`

## Result (schema mg.r8.sources_check/1)
- `rule`: {version, source: embedded|file}
- `keys`: {status pass|fail, counts{status:n}, identifiers[{kind doi|arxiv|key, id, lines[], status, reason?}]}
- `recount`: {status, recomputed{links_total, contrary_entries, counted_links, verdicts{}}, recorded{...},
  differences[{field, recorded, recomputed}], per_reason{}, provenance_gated{counted, evidence_register_verified_links,
  match}, orphan_reviews[]}
- `cache`: {status pass|fail|absent, counts{}, records[{work_key, cache_file, recorded[], recomputed?, status}]}
- `claims`: [{claim, reason, work_key, status ok|missing-source|provenance-ungated}], `limitations`: [{claim,
  text|no-limitation-stated}]
- `privacy`: {public bool, redactions n}
- `outcome`: pass when keys, recount and cache are not fail and no claim row is missing-source; else fail.

## dispositions.tsv
Header `script purpose callers disposition owner notes`; callers = `file:line` items separated by `, `;
disposition one of port, retire, research-decides; owner engineering or research.
