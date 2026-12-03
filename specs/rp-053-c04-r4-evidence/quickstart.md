# Quickstart: validate RP-053 (C04-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C04.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C04-R4'][0];L=[l['work_key'] for l in r['links']];C=[c['work_key'] for c in r['contrary']];print(L);print(C);print(set(L)&set(C));print(len(r.get('no_direct_search',{}).get('queries',[])))"`
   → links contain NP-Bench, Brun and the verified scout links, not Cassandra or TeamWATCH; the intersection is only `arxiv:2610.07261` (NP-Bench, whose contrary entry cites a different section, Sec 6.1);
   the trail has >= 6 queries over >= 2 sources.
2. `removed_links` holds Cassandra and TeamWATCH with reasons.
3. Recomputed PDF hashes equal `cache_sha256` for every `revision` 3 item.
4. Note <= 4 sentences; it says "single-author preprint", mentions the sequential tie, and does not say Cassandra
   exposed conflicts or that TeamWATCH tests scheduling.
5. `git status --short` shows changes only in the 3 lit files and this spec directory.
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
