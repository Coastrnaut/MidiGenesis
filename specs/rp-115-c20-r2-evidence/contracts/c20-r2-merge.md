# Contract: C20-R2 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Both candidates in `scout-repro/C20-R2.json` are merged into `links` (revision 3, `merged_from`, `music_domain`,
   verification block) or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus DataCite or Crossref), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words, entailment starting
   "confound:" or "isolation:".
3. If fewer than 3 supporting links remain after screening, `search-log-C20.jsonl` holds at least 6 RP-115 queries over
   at least 2 sources, and any hit merged has `merged_from: "rp-115-search"`.
4. `argument_note`: at most 4 sentences; names which links carry isolation and which only the confound; MARBLE only as
   illustration; concedes interface design choices and dataset biases; `argument_note_revision` 3.
5. No other reason, claim field or file outside the three lit files and this directory changed; JSON parses; CSV keeps
   7 columns.
6. Report: "counted 2 + merged pending M", whether the target of 3 is met, and the MARBLE label inconsistency.
