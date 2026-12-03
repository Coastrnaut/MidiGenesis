# Quickstart: validate RP-112 (C19-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][2];print(r['id'],len(r['links']),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']])"`
   should print C19-R3 with merged entries marked `scout-eval`.
2. For each merged entry, `cache_sha256` equals `sha256sum ../../pdf/<cache_file>`.
3. `argument_note` has 4 or fewer sentences and the "present and verified" concession; `argument_note_revision` is 4.
4. Every merged entry has `music_domain`, `revision: 3` and a `verification` block.
5. `grep RP-112 lit/screening-C19.csv` shows one row per candidate; `grep RP-112 lit/search-log-C19.jsonl` shows the
   identity lookups.
6. Reasons C19-R1, R2, R4 and claim-level fields are unchanged by RP-112 (diff against the pre-edit snapshot).
7. `specs/rp-112-c19-r3-evidence/verification.md` has one row per candidate.
