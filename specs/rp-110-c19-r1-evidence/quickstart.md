# Quickstart: validate RP-110 (C19-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']],r.get('no_direct_search'))"`
   should print C19-R1 with merged entries marked `scout-eval` and, if no merged link is measured on music, a
   one-line `no_direct_search`.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain`, `revision: 3` and a `verification` block.
5. `grep RP-110 lit/screening-C19.csv` shows one row per candidate; `grep -c RP-110 lit/search-log-C19.jsonl` is at least
   6 query lines over at least 2 sources (plus identity lookups).
6. Reasons C19-R2..R4 and claim-level fields are unchanged by RP-110 (diff their JSON dumps against the pre-edit
   snapshot in the scratch directory).
7. `specs/rp-110-c19-r1-evidence/verification.md` has one row per candidate.
8. Optional, lead only: `python -I tools/integrate.py` after the re-review.
