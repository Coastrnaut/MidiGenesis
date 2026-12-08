# Quickstart: validate C03-R3

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C03.json',encoding='utf-8'))['reasons'][2];print(r['id'],[(l['work_key'],l['directness'],l.get('merged_from')) for l in r['links']])"`
   → >= 3 entries, Brown 2004 direct with merged_from scout-music, reviews indirect.
2. For each merged link: `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. `grep -cE "1355771804000275|0890060414000687|2309.08027" docs/lab/paper/evidence/literature/screening-C03.csv` >= 3.
4. `argument_note` <= 4 sentences with a concession.
