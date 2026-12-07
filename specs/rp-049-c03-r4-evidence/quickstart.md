# Quickstart: validate C03-R4

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C03.json',encoding='utf-8'))['reasons'][3];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']],len(r.get('no_direct_search',{}).get('queries',[])))"`
   → `C03-R4 >=5 [..., 'scout-music', 'scout-music'] >=6`.
2. `sha256sum docs/pdf/arxiv-2311.01616.pdf docs/pdf/arxiv-2412.07948.pdf` equal the recorded hashes.
3. The Yuan et al. contrary bearing mentions task dependence; contrary work_keys are unique.
4. `argument_note` <= 4 sentences.
