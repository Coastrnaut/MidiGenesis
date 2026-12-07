# Quickstart: validate C07-R3

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C07.json',encoding='utf-8'))['reasons'][2];print(r['id'],len(r['links']),sum(l.get('directness')=='direct' for l in r['links']));print(r['note'])"`
   → `C07-R3 5 2`, and the note names the two direct music links.
2. Count sentences of `argument_note` (<= 4); confirm "p. 232" (or "more permissive profiles") and "whole" pipeline
   wording are present.
3. `grep -c '"C07-R3' docs/lab/paper/evidence/literature/search-log-C07.jsonl` >= 1 (file-check line).
