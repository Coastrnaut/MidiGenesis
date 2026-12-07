# Quickstart: validate RP-099 (C16-R2)

Run from `C:/GIT/MidiGenesis` with `SPECIFY_FEATURE_DIRECTORY=specs/rp-099-c16-r2-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

1. Hash check: `sha256sum docs/pdf/arxiv-2202.04464.pdf` equals the merged link's `cache_sha256`.
2. JSON check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/C16.json',encoding='utf-8'))"` succeeds.
3. Merge check: C16-R2 `links` contains `doi:10.1007/978-3-031-03789-4_12` once with `revision == 3`,
   `merged_from == "scout-music"`, `music_domain == true` and a verdict of supports or partial (or a screening row
   records the exclusion).
4. Closure check: if no direct supporting link was merged, `no_direct_search` is one line and
   `grep -c RP-099 docs/lab/paper/evidence/literature/search-log-C16.jsonl` is >= 6 with >= 2 distinct `source` values.
5. Note check: `argument_note` has <= 4 sentences; Lattner and Grachten appear only as partial; every work named is
   counted, partial or merged.
6. Text check: C16-R2 `revised_text` and the claim's "no symbolic evidence" clause are unchanged.
7. Counts: the report says "counted 2 + merged pending 1" (or 0).
8. Scope: changes only in the three lit files and this directory; `ctest --preset windows-msvc-release -R
   "^(governance|docs)\."` passes.
