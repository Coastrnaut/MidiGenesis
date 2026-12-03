# Quickstart: validate RP-043 (C02-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][1];print(r['id'],[(l['work_key'],l.get('merged_from')) for l in r['links']],[(c['work_key'],c.get('merged_from')) for c in r['contrary']])"`
   should show arXiv 2611.01047 in links and doi:10.1017/s0890060414000687 in contrary (or each absent, with a
   screening row explaining why).
2. Compare each merged `cache_sha256` with the sha256 of the `docs/pdf` file. They must be equal.
3. `argument_note` has 4 or fewer sentences and mentions looping inflation and the Collins null result.
4. `grep C02-R2 lit/screening-C02.csv` shows 2 new rows.

## Results (2026-12-03)

- C02-R2: counted 3 (Theme Transformer, MorpheuS, Yin-Yang; 2 direct per matrix), merged links 1 (arXiv 2611.01047, direct, provisional), merged contrary 1 (Collins et al. 2016), dropped 0; MeloForm stays partial.
- Note: 3 sentences, names three contrary findings. JSON parses; CSV 7 columns.
- Status: implemented, awaiting re-review.

## Results after round-3 fixes (2026-12-03)

- Theme Transformer relabelled direct (lead_fix, music-claim rule). The similarity-label preprint is context only (partial, not counted; the note says so). The Collins bearing is marked tangential to R2.
- C02-R2: 3 counted links (Theme Transformer, MorpheuS, Yin-Yang), all direct; MeloForm and the similarity preprint partial. Status: implemented, re-reviewed, fixes applied.
