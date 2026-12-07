# Quickstart: validate RP-072 (C09-R3)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. Sweep: `grep -l '"C09-R3"' docs/lab/paper/evidence/literature/candidates/*/*.json` → no output; no `C09-R3.json` file.
2. Note: `python -I -c "import json,re;d=json.load(open('docs/lab/paper/evidence/literature/C09.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C09-R3'][0];n=r['argument_note'];print(len(re.findall(r'[.!?](\s|$)',n)),'independent' in n,'local-first' in n.lower())"`
   → sentences <= 4, True, True. The keyword tests are a quick screen only; the decisive check is reading the note
   against the reviewer point.
3. Links unchanged versus the T001 record.
4. `git status --short` shows no change to `C09.json` from this feature unless the note was edited.
