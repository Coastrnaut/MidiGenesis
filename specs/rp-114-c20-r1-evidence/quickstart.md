# Quickstart: validate RP-114 (C20-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']],[(e['work_key'],e.get('merged_from')) for e in r['contrary']])"`
   prints C20-R1 with merged entries marked `scout-repro` or `scout-contra`.
2. For each merged entry, `sha256sum ../../pdf/<cache_file>` equals `cache_sha256`.
3. `argument_note` has at most 4 sentences; `argument_note_revision` is 2.
4. Every merged entry has `music_domain`, `revision: 3` and a `verification` block.
5. `grep RP-114 lit/screening-C20.csv` shows one row per candidate (6).
6. Reasons C20-R2..R4 and claim-level fields equal the pre-edit snapshot in the scratch directory.
7. `specs/rp-114-c20-r1-evidence/verification.md` has 6 rows.
8. Lead only, after re-review: `python -I tools/integrate.py`.

## Results (2026-12-03, RP-114 implement)

1. C20-R1 links: the 5 existing entries plus 2 merged (scout-repro). Contrary: the 2 existing entries plus 2 merged
   (mirdata from scout-repro, Chen et al. from scout-contra).
2. All 5 cached PDFs have sha256 equal to `cache_sha256`.
3. The note has 4 sentences; `argument_note_revision` is 2.
4. All 4 merged entries carry `music_domain`, `revision: 3` and a `verification` block.
5. There are 6 RP-114 screening rows (4 include, 1 excluded off-reason, 1 skipped duplicate).
6. C20-R2..R4 and the claim-level fields equal `before-rp114.json`.
7. verification.md has 6 rows.

Status: counted 3 + merged pending 4 (links 2 indirect, not music; contrary 2: mirdata direct and music, Chen
indirect). Excluded: Six et al. (off-reason). Skipped: Trisovic (duplicate). Implemented, awaiting re-review.
