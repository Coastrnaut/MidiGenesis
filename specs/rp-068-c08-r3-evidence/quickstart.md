# Quickstart: validate C08-R3

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C08.json',encoding='utf-8'))['reasons'][2];print(r['id'],len([l for l in r['links'] if l['access']=='full_text']),sum(l['directness']=='direct' for l in r['links']),len(r['contrary']))"`
   → `C08-R3 3 2 2` if merged (`3 2 1` if dropped).
2. Merged contrary entry: `revision` 3, `merged_from` "scout-repro", a `bearing`; `sha256sum
   docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` equals `cache_sha256`.
3. `argument_note` has <= 4 sentences, names exporter dependence and attributes the playback clause to no work.
4. A screening row with DOI 3273024.3273027 and claim_reason C08-R3 exists; the search log has the identity queries.
