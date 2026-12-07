# Quickstart: validate RP-104 (C17-R3)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses: `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C17.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C17-R3'][0];print(len(r['links']),len(r['contrary']))"`
   Expected: links 3 + merged supports (up to 9), contrary 0 + 1 if de Clercq merged.
2. arxiv:2108.05064 (Chang et al.) has `directness` `indirect`.
3. Merged items carry `revision` 3, `merged_from`, `music_domain`, `verification`, `review_status` "awaiting re-review".
4. sha256 of each merged item's `docs/pdf/` file equals `cache_sha256`.
5. Argument note: <= 4 sentences; concedes the null listener result and boundary ambiguity; Dannenberg-lab
   non-independence stated.
6. `lit/screening-C17.csv`: 7 rows with `claim_reason` C17-R3.
7. `trace.md` lists the Chang alignment, the Temperley override and the Dai 2021 key decision.
8. `git status --short` shows only the C17 lit files and the C17 spec dirs.
