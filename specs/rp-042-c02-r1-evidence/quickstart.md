# Quickstart: validate RP-042 (C02-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C02.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']])"`
   should print C02-R1 with at least 3 links, merged entries marked `scout-music`.
2. For each merged link, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`. They must be equal.
3. Count the sentences in `argument_note`. There must be 4 or fewer.
4. Check for `any(l['directness']=='direct' for l in links)`, or for a `no_direct_search` entry with at least 6
   queries.
5. `grep C02-R1 lit/screening-C02.csv` should show one row per candidate.
6. Optional, lead only: `python -I tools/integrate.py`, then read `validation-report.md` after the re-review.
