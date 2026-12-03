# Quickstart: validate RP-045 (C02-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][3];print(r['id'],[(l['work_key'],l['directness'],l.get('merged_from')) for l in r['links']]);n=r.get('no_direct_search');print(len(n['queries']) if n else None,{q['source'] for q in n['queries']} if n else None)"`
   should show the merged links as indirect, at least 6 queries and at least 2 sources.
2. Each merged `cache_sha256` equals the sha256 of its `docs/pdf` file.
3. `argument_note` has 4 or fewer sentences and contains the concessions.
4. `grep C02-R4 lit/screening-C02.csv` shows 3 new rows; `grep "RP-045" lit/search-log-C02.jsonl` shows at least 3
   new queries.
