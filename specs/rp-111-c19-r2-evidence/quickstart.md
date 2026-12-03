# Quickstart: validate RP-111 (C19-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][1];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']+r['contrary']])"`
   should print C19-R2 with merged entries marked `scout-eval` or `scout-contra`.
2. For each merged entry, `cache_sha256` equals `sha256sum ../../pdf/<cache_file>`.
3. `argument_note` has 4 or fewer sentences, names the bounded-validity concession and "possible overlap";
   `argument_note_revision` is 4.
4. Every merged entry has `music_domain: true`, `revision: 3` and a `verification` block.
5. `grep RP-111 lit/screening-C19.csv` shows one row per candidate; `grep RP-111 lit/search-log-C19.jsonl` shows the
   identity lookups.
6. Reasons C19-R1, R3, R4 and claim-level fields are unchanged by RP-111 (diff against the pre-edit snapshot).
7. `specs/rp-111-c19-r2-evidence/verification.md` has one row per candidate.

## Results (2026-12-03)

- Merged: Deng et al. (arxiv:2312.06646) into `links` (direct, symbolic, `merged_from: "scout-eval"`); Flexer 2014 and
  Daikoku et al. 2020 into `contrary` (direct, audio, `merged_from: "scout-contra"`); all `revision: 3`,
  `music_domain: true`, with a verification block; sha256 recomputed equal for all three.
- Argument note: 4 sentences, `argument_note_revision` 4; names the bounded-validity findings, Deng et al.'s miss and
  the audio-to-symbolic gap, and keeps "possible overlap, never proof of copying or of originality".
- 3 screening rows and 3 search-log lines tagged RP-111; reasons C19-R1, R3, R4 and claim-level fields unchanged
  against the pre-edit snapshot.
- Closure: links counted 3 + merged pending 1; contrary merged pending 2; dropped 0. Implemented, awaiting re-review.

## Results (red team RP-156, 2026-12-03)

- Merged contrary (redteam-RP-156, awaiting re-review): Yuan et al. 2023 (direct, symbolic), Barron-Cedeno et al. 2013 (indirect, text), Batlle-Roca et al. 2024 (direct, audio; reverses the earlier inconsistent audio exclusion).
- revised_text narrowed (near-literal overlap with a stated reference set at an unmeasured error rate); argument_note revision 5 (4 sentences; Deng headline first; Malandrino beside Yuan; Velardo as context; Yin baseline 69.9%); Deng directness_note; redteam_response 10 items.
- Counted links unchanged: 3 counted (Yin, Malandrino, Velardo), all direct; merged pending: Deng et al. (link) plus Flexer, Daikoku et al. and the three RP-156 contrary works.

## Results (review-round3-C19)

- R2 counts per review-round3-C19: 2 counted, 2 direct (Yin et al., Malandrino et al.); Velardo et al. recorded partial and not counted.
- Deng et al. moved from links to contrary (similarity correlated near zero with retraining attribution); Morreale et al. received from C19-R1 as contrary.
- Wording: "an independent symbolic test" (Yuan et al.); Barron-Cedeno recall 0.66 vs 0.48 is across two PAN competitions with different corpora.
- Screen scope from code (src/analysis/analysis.cpp:598-640; src/evolution/diversity_search.cpp:219): a library function with no shipped GUI/CLI/MCP caller, comparing each pitched track's top line as 6-grams of interval and duration-ratio class; transposed copies caught, re-rhythmed or re-harmonised not.

## Results (review-round4-C19)

- "re-harmonised" removed: revised_text uses the review wording (re-rhythmed, ornamented, inner-voice or outside-reference borrowings can pass); argument_note gives the review code description and states R2 weaknesses (exactly 2 links, Malandrino self-evaluated, neither tests the MidiGenesis detector, 8 contrary vs 2 links).
- Deng finding names the TheoryTab setting of Table 2; Deng v5 and Morreale v1 URLs (sha256 equal); Deng answer code d -> c; must_answer reworded (the report stores neither threshold nor detector). R2 stays 2 / 2.
