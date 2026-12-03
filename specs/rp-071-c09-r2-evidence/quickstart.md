# Quickstart: validate RP-071 (C09-R2)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. Sweep: `ls docs/lab/paper/lit/candidates/*/ | grep -c C09-R2` → 0, and
   `grep -l '"C09-R2"' docs/lab/paper/lit/candidates/*/*.json` → no output.
2. Note: `python -I -c "import json,re;d=json.load(open('docs/lab/paper/lit/C09.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C09-R2'][0];n=r['argument_note'];print(len(re.findall(r'[.!?](\s|$)',n)),'between sessions' in n,'restart' in n)"`
   → sentences <= 4, True, True.
3. Links unchanged: count of `links` equals the pre-feature count recorded in T001.
4. `git status --short` shows no change to `C09.json` unless the note was edited.
