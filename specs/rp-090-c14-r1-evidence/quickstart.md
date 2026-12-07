# Quickstart: validate C14-R1

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C14.json',encoding='utf-8'))['reasons'][0];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']])"`
   → `C14-R1 6` with three `scout-eval` entries (or fewer, matching dropped rows in the screening file).
2. For each merged link: `revision` 3, `music_domain` set; `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. Count sentences of `argument_note` (<= 4); confirm it names X7's near-zero correlations (median |rho| <= 0.22, neither conflict nor agreement) and concedes joint optima.
4. `grep -c "C14-R1" docs/lab/paper/evidence/literature/screening-C14.csv` rises by the number of screened candidates;
   `grep -c RP-090 docs/lab/paper/evidence/literature/search-log-C14.jsonl` >= 1.
5. `grep -c "^C14,C14-R1" docs/lab/paper/claim-evidence-matrix.csv` is unchanged (the lead updates the matrix after
   re-review).
