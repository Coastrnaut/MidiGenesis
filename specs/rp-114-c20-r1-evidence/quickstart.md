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

### Results - red team RP-157 (Phase 7, 2026-12-03)

- Counted links unchanged: Trisovic, Pimentel, Samuel (3, direct). Gundersen and Kjensmo 2018 moved to C20-R4 (was
  partial here); Boettiger marked not counted (perspective).
- Merged contrary, awaiting re-review (merged_from redteam-RP-157, revision 3): Gundersen et al. 2022 (direct),
  Rahman 2026 (direct, single-author preprint, illustrative), Ouyang et al. 2025 (indirect), Chen, Zaharia and Zou 2024
  (indirect). Directness for Ouyang and Chen-Zaharia-Zou differs from the red team's label (direct); the lead decides.
- Excluded: Pham et al. 2020 (no open-access copy; covered through Gundersen et al. 2022).
- revised_text adopted from the red-team wording; cross-machine and cross-compiler hashes stated as a proposal; X1
  (72 of 72, 60 of 60, one machine, one build) is the only measurement. argument_note revision 3 (4 sentences).
- redteam_response: 13 items (answer types c 9, d 2, b 2).
- Validation: C20.json parses, LF; C20-R2, C20-R3 and claim-level fields equal fix-c20/C20.before.json; C20-R4
  differs only by the appended Gundersen-Kjensmo link; screening-C20.csv 7 columns on every row; search log parses.
- Checklist gate: checklists/evidence.md has 20 unchecked reviewer items; continued under the lead's standing
  "proceed" (Phase B), recorded here.

### Results - round-3 re-review fixes (Phase 8, 2026-12-03)

- Source: lit/review-round3-C20.json (C20-R1 expected 4 counted / 3 direct: Trisovic, Pimentel, Samuel direct; Malka indirect).
- Lamb and Zacchiroli: entailment reworded as the qualifying limit half; count_status not counted (partial).
- Contrary directness: Gundersen et al. 2022 direct -> indirect (review); Chen et al. ICSE 2022 indirect -> direct
  (consistent with Rahman; pages 2202-2214 added); Ouyang and Chen-Zaharia-Zou stay indirect with a directness_note
  (direct for the claim-level LLM clause).
- Bouthillier R1 contrary re-keyed to doi:10.48550/arxiv.2103.03098. Malka cache_file_note (study is nixpkgs).
- argument_note revision 4: stale "provisional" markers replaced. `round3_review_response` (8 items) added.
- Validation: C20.json parses; C20-R2..R4 equal the pre-fix copy (fix-c20b/C20.before.json); all R1 links keep
  access full_text and cache_sha256; revision-3 links keep source_url. Revision<3 links (Trisovic, Boettiger,
  Pimentel, Samuel) have no source_url field (pre-existing; integrate.py does not require it below revision 3).
- Checklist gate: checklists/evidence.md has 20 unchecked reviewer items; continued under the lead's standing proceed.
- Phase 9 (T036): mirdata R1 contrary 'five' loading variants corrected to 'several'.
- Phase 10 (T037, review-round4-C20): Rahman change field records the directness_note.
