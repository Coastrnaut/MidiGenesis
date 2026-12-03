# Quickstart: validate RP-115 (C20-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][1];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('directness'),e.get('entailment','')[:12]) for e in r['links']])"`
   shows merged entries with `scout-repro` (or `rp-115-search`) and entailments starting "confound:" or "isolation:".
2. `sha256sum ../../pdf/<cache_file>` equals `cache_sha256` for each merged entry.
3. `argument_note` at most 4 sentences; `argument_note_revision` 3.
4. `grep RP-115 lit/screening-C20.csv` shows one row per candidate; if the conditional search ran, `grep -c RP-115
   lit/search-log-C20.jsonl` is at least 6 query lines over at least 2 sources.
5. Other reasons and claim-level fields equal the pre-edit snapshot.
6. `verification.md` has one row per candidate.

## Results (2026-12-03, RP-115 implement)

- C20-R2 links: the 4 existing entries plus 2 merged (scout-repro). Each merged entry has an entailment starting
  "confound:" and carries `music_domain` true, `revision` 3 and a `verification` block.
- Both PDF hashes equal `cache_sha256`. There are 2 RP-115 screening rows and 5 RP-115 search-log entries.
- The note has 4 sentences; `argument_note_revision` is 3.
- Other reasons and the claim-level fields equal `before-rp115.json`.
- Status: counted 2 + merged pending 2 (both direct, both music). The target of 3 is met once the merged links are
  re-reviewed, so the conditional search was not needed.
- MARBLE label note: see verification.md.
- Implemented, awaiting re-review.
