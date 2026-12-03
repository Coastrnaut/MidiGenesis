# Quickstart: validate RP-044 (C02-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][2];print(r['id'],[(l['work_key'],l.get('merged_from'),l['entailment'][:9]) for l in r['links']])"`
   shows the merged links tagged "Clause a:".
2. Each merged `cache_sha256` equals the sha256 of its `docs/pdf` file.
3. `argument_note` has 4 or fewer sentences, and clause c names only Naruse et al.
4. `grep C02-R3 lit/screening-C02.csv` shows 3 new rows.
