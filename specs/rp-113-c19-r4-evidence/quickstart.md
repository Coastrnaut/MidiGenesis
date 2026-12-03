# Quickstart: validate RP-113 (C19-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][3];print(r['id'],len(r['links']),len(r.get('contrary',[])),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']])"`
   should print C19-R4 with merged entries marked `scout-eval`.
2. For each merged entry, `cache_sha256` equals `sha256sum ../../pdf/<cache_file>`.
3. `argument_note` has 4 or fewer sentences, contains the non-monotonic concession and no "No counterevidence" sentence;
   `argument_note_revision` is 4.
4. Every merged entry has `music_domain: true`, `revision: 3` and a `verification` block.
5. `grep RP-113 lit/screening-C19.csv` shows one row per candidate; `grep RP-113 lit/search-log-C19.jsonl` shows the
   identity lookups.
6. Reasons C19-R1..R3 and claim-level fields are unchanged by RP-113 (diff against the pre-edit snapshot).
7. `specs/rp-113-c19-r4-evidence/verification.md` has one row per candidate with the statistic checked.

## Results (2026-12-03)

- Merged into `links`: O'Toole and Horvát 2023, Zioga et al. 2024 and Albury et al. 2023, all direct,
  `music_domain: true`, `revision: 3`, `merged_from: "scout-eval"`, with a verification block; sha256 recomputed equal;
  statistic F(1,39)=21.967 matches the text.
- Argument note: 4 sentences, `argument_note_revision` 4; the "No counterevidence ... was found" sentence is gone,
  replaced by the concession that novelty relates to liking and success non-monotonically; proxy and novelty-meaning
  limits stated; liking and success never called merit.
- Claim-level `gaps` sentence corrected under lead decision 2 and logged in `wording_log`; no other claim-level field
  or reason changed against the pre-edit snapshot.
- 3 screening rows and 2 search-log lines tagged RP-113; CSV keeps 7 columns.
- Closure: counted 3 + merged pending 3; dropped 0. Implemented, awaiting re-review.

## Results (red team RP-156, 2026-12-03)

- Verdict stands; R4 scoped to "not merit" ("not originality" rests on R2 and reference-set relativity).
- Ritchie relabelled indirect (conceptual; the C19 rule overrides FR-008's freeze on round-2 labels). Madison and Schiolde and O'Toole and Horvat stay direct under the C19 rule (audio, measured on music): red-team dispute rebutted, modality recorded.
- Merged (redteam-RP-156, awaiting re-review): Miles et al. 2017 (contrary, direct), Song et al. 2021 (contrary, indirect), Pichot et al. 2022 (link, indirect, not counted). Peeperkorn scope_note; argument_note revision 5 (4 sentences); redteam_response 10 items.
- Counted links: 3 counted (Ritchie, Peeperkorn, Madison and Schiolde); direct now 1 (Madison and Schiolde); merged pending: O'Toole and Horvat, Zioga, Albury, Pichot (links), Miles, Song (contrary).

## Results (review-round3-C19)

- R4 counts per review-round3-C19: 6 counted, 4 direct. Pichot et al. now has cache_source_url (OSF download, sha256 equal to the cached docx) and version "accepted manuscript (PsyArXiv)", so it can count as indirect once a review file sets its verdict.
- Miles et al. corrected: overall effect small (Cohen's d = 0.289); d = 0.96 is only the chorus-to-chorus surprise difference. Miles and Song contrary entries carry verified source_url.
- argument_note: stale markers removed; Madison and Schiolde's novelty is unfamiliarity through repetition.

## Results (review-round4-C19)

- Pichot et al. counted (indirect): R4 7 / 4. Venue now carries 34(1):2-13; R4 redteam action updated.
