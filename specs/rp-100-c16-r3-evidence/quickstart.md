# Quickstart: validate RP-100 (C16-R3)

Run from `C:/GIT/MidiGenesis` with `SPECIFY_FEATURE_DIRECTORY=specs/rp-100-c16-r3-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

1. Hash check: `sha256sum` of the three cached PDFs (and `fpsyg-2016.01487.pdf`) equals each merged item's
   `cache_sha256`.
2. JSON check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/C16.json',encoding='utf-8'))"` succeeds.
3. Merge check: C16-R3 `links` contains Nelias once; `contrary` contains Datseris once and Senn once; each has
   `revision == 3`, a `merged_from`, `music_domain == true` and non-empty `limitations` (or a screening row records
   an exclusion).
4. Note check: `argument_note` has <= 4 sentences, names only counted or merged works, and concedes that quantized
   timing was rated as well or better.
5. Logs: `grep -c RP-100 docs/lab/paper/evidence/literature/search-log-C16.jsonl` >= 3; `screening-C16.csv` has 3 C16-R3 rows.
6. Counts: report "counted 3 + merged pending M".
7. Scope: changes only in the three lit files and this directory; `ctest --preset windows-msvc-release -R
   "^(governance|docs)\."` passes.
