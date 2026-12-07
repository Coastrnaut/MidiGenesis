# Quickstart: validate C08-R4

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C08.json',encoding='utf-8'))['reasons'][3];m=[l for l in r['links'] if l.get('merged_from')=='scout-repro'];print(r['id'],len(r['links']),len(m),sum(l['directness']=='direct' for l in r['links']))"`
   → `C08-R4 8 3 5` if all three merge (fewer if any is dropped; counted links unchanged at 3).
2. For each merged link: `revision` 3, `merged_from` "scout-repro"; `sha256sum` of its `docs/pdf/` file equals
   `cache_sha256`.
3. `argument_note` has <= 4 sentences, keeps "poorly" and the no-generator-roundtrip concession, treats the two
   Nápoles works as one line, and does not lean on MV2H or mir_eval.
4. Three screening rows with claim_reason C08-R4 exist (include or exclude); the search log has the identity queries.
