# Quickstart: validate RP-098 (C16-R1)

Run from `C:/GIT/MidiGenesis` with `SPECIFY_FEATURE_DIRECTORY=specs/rp-098-c16-r1-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

1. Hash check: `sha256sum docs/pdf/pmlr2026-beat-tokenization.pdf` equals the merged link's `cache_sha256`.
2. JSON check: `python -I -c "import json;json.load(open('docs/lab/paper/evidence/literature/C16.json',encoding='utf-8'))"` succeeds.
3. Merge check: C16-R1 `links` contains `arxiv:2604.19532` once, with `revision == 3`,
   `merged_from == "scout-music"`, `music_domain == true` (or a screening row records the exclusion).
4. Note check: C16-R1 `argument_note` has <= 4 sentences; every work it names is a counted link or the merged item.
5. Logs: `grep RP-098 docs/lab/paper/evidence/literature/search-log-C16.jsonl` returns >= 1 line; `screening-C16.csv` has a BEAT row
   for C16-R1.
6. Counts: the matrix still shows 3 counted C16-R1 links; the report says "counted 3 + merged pending 1" (or 0).
7. Scope: `git status --short` shows changes only in the three lit files and this directory (plus other agents' work).
8. Governance: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
