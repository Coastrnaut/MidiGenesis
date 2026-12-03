# Quickstart: validate RP-117 (C20-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][3];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('directness'),e.get('music_domain')) for e in r['links']])"`
   shows merged entries with `scout-repro`; only Six et al. may be direct.
2. `sha256sum ../../pdf/<cache_file>` equals `cache_sha256` for each merged entry.
3. `argument_note` at most 4 sentences; `argument_note_revision` 3; mentions the code-release concession.
4. `grep RP-117 lit/screening-C20.csv` shows 4 rows.
5. Other reasons and claim-level fields equal the pre-edit snapshot; `verification.md` has 4 rows.

## Results (2026-12-03, RP-117 implement)

- C20-R4 links: the 4 existing entries plus 4 merged from scout-repro.
  - Six et al.: direct.
  - Urbano et al., Hentschel et al. and Boutard and Guastavino: indirect.
  - All four are music.
- No candidate was dropped. The corpus paper was relabelled direct → indirect.
- All 4 hashes equal `cache_sha256`. There are 4 RP-117 screening rows and 9 RP-117 search-log entries.
- The note has 4 sentences and keeps the code-release concession (Raff); `argument_note_revision` is 3.
- Other reasons and the claim-level fields equal `before-rp117.json`.
- Status: counted 3 + merged pending 4, with 4 music-domain links. The ledger baseline value of 2 is stale; the matrix
  shows 3.
- Implemented, awaiting re-review.

### Results - red team RP-157 (Phase 7, 2026-12-03)

- Counted links unchanged: Pineau, Raji, Raff (3; Raji indirect). Simmhan partial. Provisional merges unchanged (Six,
  Urbano, Hentschel, Boutard). Gundersen and Kjensmo 2018 placed here from C20-R1 (moved by RP-114; not counted).
- Merged contrary, awaiting re-review (redteam-RP-157, revision 3): Liang 2024 (direct), Kapoor and Narayanan 2023
  (direct, mixed), Raff and Farris 2023 (indirect, weak position paper; not on the lead's list, may be dropped).
  Excluded: Stodden 2018, Gabelica 2022 (no OA copy).
- Status narrowed -> conceded; revised_text adopted verbatim; argument_note revision 4 (4 sentences, 225 words).
- redteam_response: 14 items (c 12, b 2). Must-answer: regeneration coverage not measured; manifest covers X1-X7 only
  (X4 command pending); no independent check; outsider regeneration check proposed.
- Validation: C20.json parses; C20-R1..R3 and claim fields unchanged by this feature; CSV 7 columns.

### Results - round-3 re-review fixes (Phase 8, 2026-12-03)

- Expected after review: C20-R4 6 counted / 2 direct (Pineau, Six direct; Raji, Raff 2019, Urbano, Boutard and
  Guastavino indirect). Hentschel not counted (partial).
- Gundersen and Kjensmo 2018 moved from links to contrary; source_url = cache_source_url =
  https://ojs.aaai.org/index.php/AAAI/article/download/11503/11362 (downloaded copy sha256 equals gundersen2018.pdf),
  cache_file gundersen2018.pdf.
- Raff and Farris 2023 dropped (position paper); screening row now exclude; search-log entry added.
- Raff 2019 contrary: provenance copied from the link. Kapoor scoped to the civil-war reproductions. Urbano locator p. 19.
  Liang 6(7):744-753. redteam_response: Raff-Farris item now d (dropped); manifest item says six commands.
- argument_note revision 5 (4 sentences): Raff caveat restored, Raff and Farris removed, provisional markers removed.
- Validation: C20.json parses; R1-R3 equal fix-c20b/C20.before-r4.json; all revision-3 R4 links have source_url,
  full_text, cache_sha256; screening-C20.csv 68 rows x 7 columns; search log parses.
- Checklist gate: evidence.md 18 unchecked reviewer items; continued under the lead's standing proceed.

### Results - round-4 wording fixes (Phase 9, 2026-12-03)

- argument_note revision 6 (4 sentences): "(indirect; Simmhan partial, not counted)"; the 329 papers "were found only
  later, mostly from the papers themselves (a lower bound)"; model info sheets detected the civil-war leakage in each case.
- Kapoor and Narayanan bearing/entailment: model info sheets (Sec 4, App. C) and the Sec 2 lower bound (most reviews
  read paper content only) added; Sec 2 text read in arxiv-2207.07048.pdf.
- music_domain false on Raff 2019 (link and contrary) and Gundersen and Kjensmo; its finding says 325 of 400 surveyed.
- round4_review_response (4 items). C20.json parses; R1-R3 unchanged by this feature; R4 counting fields intact.

## Results (2026-12-03, RP-117 round 5, review-round5-C20)

- W1: Kapoor and Narayanan contrary entailment and bearing now say the authors argue model info sheets would enable
  detection (Sec 4; App. C maps leakage types to sheet questions, an argument, not a test) and that sheet claims cannot
  be verified without computational reproducibility (Sec 3.4); all four passages re-read in arxiv-2207.07048.pdf
  (sha256 c433bced... matches). W2: C20-R4 argument_note revision 7. W3: locator extended.
- round5_review_response (3 items, answer_type c); wording_log entries carry previous wording.
- Validation: C20.json parses; no "detected the leakage" wording left in C20-R4; counting fields unchanged;
  integrate.py on a scratch copy: R4 6 counted (unchanged).
