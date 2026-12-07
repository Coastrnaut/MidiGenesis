# Quickstart: validate C07-R4

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C07.json',encoding='utf-8'))['reasons'][3];print(r['id'],len(r['links']),len(r['contrary']));k=[(c['work_key'],c.get('locator')) for c in r['contrary']];print(len(k)==len(set(k)))"`
   → `C07-R4 6 4` and `True`.
2. `grep -E "C07,C07-R4" docs/lab/paper/claim-evidence-matrix.csv | grep -c ",True$"` → 4.
3. Count sentences of `argument_note` (<= 4); confirm "R1/R2", "34/110" and "pre-mutation" (or equivalent) appear.
