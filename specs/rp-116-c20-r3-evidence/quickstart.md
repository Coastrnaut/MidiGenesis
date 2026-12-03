# Quickstart: validate RP-116 (C20-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][2];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('music_domain')) for e in r['links']],len(r['contrary']))"`
   shows the merged Sturm entry (if it passed) with `music_domain` true.
2. `sha256sum ../../pdf/repro-sturm-gtzan-1306.1461.pdf` equals its `cache_sha256`.
3. `argument_note` at most 4 sentences; `argument_note_revision` 2.
4. `grep RP-116 lit/search-log-C20.jsonl | grep -c "contrary search"` is at least 6, over at least 2 sources; or the
   note has no "no contrary" statement.
5. `grep RP-116 lit/screening-C20.csv` shows the candidate's row and any screened contrary hits.
6. Other reasons and claim-level fields equal the pre-edit snapshot; `verification.md` has the candidate's row.

## Results (2026-12-03, RP-116 implement)

- C20-R3 links: the 3 existing entries plus 2 merged.
  - Sturm: scout-repro, direct, music, preprint.
  - Clark et al.: rp-116-search, indirect.
- C20-R3 contrary: 0 existing plus 2 merged from rp-116-search (Serra-Garcia and Gneezy; von Hippel), both indirect.
- The contrary search ran 7 queries over Crossref and Europe PMC (OpenAlex quota exhausted; DBLP refused automated
  access). All are logged and tagged RP-116.
- There are 6 RP-116 screening rows. The note has 4 sentences; `argument_note_revision` is 2. "No contrary study" is
  removed.
- Other reasons and the claim-level fields equal `before-rp116.json`.
- Status: counted 3 + merged pending 4 (links 2, contrary 2). 1 music link (Sturm). Implemented, awaiting re-review.
