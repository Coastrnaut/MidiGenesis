# Quickstart: validate RP-101 (C16-R4)

Run from `C:/GIT/MidiGenesis` with `SPECIFY_FEATURE_DIRECTORY=specs/rp-101-c16-r4-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

1. Hash check: `sha256sum` of the three cached PDFs equals each merged link's `cache_sha256`.
2. JSON check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/C16.json',encoding='utf-8'))"` succeeds.
3. Merge check: C16-R4 `links` contains each verified candidate once with `revision == 3`,
   `merged_from == "scout-theory"`, `music_domain == true`; Nelias's entailment mentions the within-style limit (or a
   screening row records an exclusion).
4. Note check: `argument_note` has <= 4 sentences, keeps "one line of evidence" for the ballroom pair and the 79%
   caveat, and names only counted or merged works.
5. Logs: `grep -c RP-101 docs/lab/paper/evidence/literature/search-log-C16.jsonl` >= 3; `screening-C16.csv` has 3 C16-R4 rows.
6. Counts: report "counted 3 + merged pending M".
7. Scope: changes only in the three lit files and this directory; `ctest --preset windows-msvc-release -R
   "^(governance|docs)\."` passes.
