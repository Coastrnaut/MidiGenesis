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
