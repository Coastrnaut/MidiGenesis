# Quickstart: validate RP-044 (C02-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][2];print(r['id'],[(l['work_key'],l.get('merged_from'),l['entailment'][:9]) for l in r['links']])"`
   shows the merged links tagged "Clause a:".
2. Each merged `cache_sha256` equals the sha256 of its `docs/pdf` file.
3. `argument_note` has 4 or fewer sentences, and clause c names only Naruse et al.
4. `grep C02-R3 lit/screening-C02.csv` shows 3 new rows.

## Results (2026-12-03)

- C02-R3: counted 3 (Dai 2020 direct, Naruse 2022, Dai 2022), merged 3 (van Kranenburg 2020 direct-a, Sears 2017 direct-a, Sears 2014 indirect), dropped 0.
- Clauses (b) and (c) gain nothing new; (c) still rests on Naruse et al. alone.
- Status: implemented, awaiting re-review.
