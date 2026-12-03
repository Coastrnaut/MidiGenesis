# Quickstart: validate RP-115 (C20-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][1];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('directness'),e.get('entailment','')[:12]) for e in r['links']])"`
   shows merged entries with `scout-repro` (or `rp-115-search`) and entailments starting "confound:" or "isolation:".
2. `sha256sum ../../pdf/<cache_file>` equals `cache_sha256` for each merged entry.
3. `argument_note` at most 4 sentences; `argument_note_revision` 3.
4. `grep RP-115 lit/screening-C20.csv` shows one row per candidate; if the conditional search ran, `grep -c RP-115
   lit/search-log-C20.jsonl` is at least 6 query lines over at least 2 sources.
5. Other reasons and claim-level fields equal the pre-edit snapshot.
6. `verification.md` has one row per candidate.

## Results (2026-12-03, RP-115 implement)

- C20-R2 links: the 4 existing entries plus 2 merged (scout-repro). Each merged entry has an entailment starting
  "confound:" and carries `music_domain` true, `revision` 3 and a `verification` block.
- Both PDF hashes equal `cache_sha256`. There are 2 RP-115 screening rows and 5 RP-115 search-log entries.
- The note has 4 sentences; `argument_note_revision` is 3.
- Other reasons and the claim-level fields equal `before-rp115.json`.
- Status: counted 2 + merged pending 2 (both direct, both music). The target of 3 is met once the merged links are
  re-reviewed, so the conditional search was not needed.
- MARBLE label note: see verification.md.
- Implemented, awaiting re-review.

### Results - red team RP-157 (Phase 7, 2026-12-03)

- Counted links unchanged: mir_eval, Musgrave (2). Provisional music merges unchanged (mirdata, Six). MusPy and MARBLE
  partial, not counted.
- Merged contrary, awaiting re-review (redteam-RP-157, revision 3, all direct): Biderman 2024 (mixed), Engstrom 2020
  (mixed), Dehghani 2021, Henderson 2018 (mixed; also R3), Bouthillier 2021 (also R1). Excluded: Sturm 2014 "horse"
  (no OA copy).
- revised_text adopted verbatim from the red-team wording; argument_note revision 4 (4 sentences, 212 words);
  mir_eval "removes" reworded; Musgrave convention stated.
- redteam_response: 14 items (c 9, b 5). Must-answer answered partly (X2 seeds within brief; X3 against between-seed
  SD); component swaps over seeds and data and interaction untested; factorial swap proposed.
- Validation: C20.json parses; C20-R1, R3, R4 and claim-level fields unchanged by this feature; CSV 7 columns.
- Checklist gate: checklists/evidence.md has 18 unchecked reviewer items; continued under the lead's standing
  "proceed", recorded here.

### Results - round-3 re-review fixes (Phase 8, 2026-12-03)

- Expected after review: C20-R2 4 counted / 4 direct (mir_eval, Musgrave, mirdata, Six).
- MARBLE: directness indirect, doi 10.48550/arxiv.2306.10548 added (DataCite: Yuan et al., 25 creators, 2023); verdict
  partial unchanged. Review round 3 supersedes FR-012 "unchanged" for these two fields only.
- Dehghani et al. 2021 contrary: directness indirect.
- argument_note revision 5: four counted links; removal half on mir_eval and Musgrave; confound half on mirdata and Six;
  provisional markers removed. `round3_review_response` (6 items).
- Validation: C20.json parses; R1, R3, R4 equal fix-c20b/C20.before-r2.json; R2 links keep access/cache_sha256;
  revision-3 links keep source_url (revision<3 mir_eval, Musgrave, MusPy have no source_url field, pre-existing).
- Checklist gate: evidence.md 18 unchecked reviewer items; continued under the lead's standing proceed.
- Phase 9 (T029, review-round4-C20): MARBLE music_domain true.

## Results (2026-12-03, RP-115 round 5, review-round5-C20)

- W8 (optional): MARBLE link gains proceedings_doi 10.52202/075280-1722, pages 39626-39647 (Crossref NeurIPS 36 per
  the review) and cache_file arxiv-2306.10548.pdf (sha256 b89593b9... matches docs/pdf copy); partial and indirect
  unchanged, not counted. reasons[C20-R2].round5_review_response (1 item, answer_type c). R2 counts 4/4 unchanged.
