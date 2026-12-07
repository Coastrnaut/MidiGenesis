# Quickstart: validate C08-R1

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C08.json',encoding='utf-8'))['reasons'][0];print(r['id'],len([l for l in r['links'] if l['access']=='full_text']),sum(l['directness']=='direct' for l in r['links']))"`
   → `C08-R1 4 3` if merged (`3 3` if dropped).
2. Merged link: `revision` 3, `merged_from` "scout-repro"; `sha256sum docs/pdf/repro-timetorewire-os2006.pdf` equals
   `cache_sha256`.
3. `argument_note` has <= 4 sentences, keeps the metadata concession, and does not cite Polfreman et al. for toolkits
   writing MIDI.
4. `grep -c S1355771806001543 docs/lab/paper/evidence/literature/screening-C08.csv` >= 1; the search log has the identity queries.
