# Quickstart: validate RP-075 (C10-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][1];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R2 with merged entries marked `scout-sys`.
   LLM-Redactor's `cache_sha256` is the same in C10-R1 and C10-R2.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R2 lit/screening-C10.csv` shows one row per candidate; `grep RP-075 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R1, R3, R4 are unchanged by RP-075 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.
