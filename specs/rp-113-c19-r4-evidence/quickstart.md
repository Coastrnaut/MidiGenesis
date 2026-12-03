# Quickstart: validate RP-113 (C19-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][3];print(r['id'],len(r['links']),len(r.get('contrary',[])),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']])"`
   should print C19-R4 with merged entries marked `scout-eval`.
2. For each merged entry, `cache_sha256` equals `sha256sum ../../pdf/<cache_file>`.
3. `argument_note` has 4 or fewer sentences, contains the non-monotonic concession and no "No counterevidence" sentence;
   `argument_note_revision` is 4.
4. Every merged entry has `music_domain: true`, `revision: 3` and a `verification` block.
5. `grep RP-113 lit/screening-C19.csv` shows one row per candidate; `grep RP-113 lit/search-log-C19.jsonl` shows the
   identity lookups.
6. Reasons C19-R1..R3 and claim-level fields are unchanged by RP-113 (diff against the pre-edit snapshot).
7. `specs/rp-113-c19-r4-evidence/verification.md` has one row per candidate with the statistic checked.
