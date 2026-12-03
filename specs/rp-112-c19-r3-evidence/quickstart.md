# Quickstart: validate RP-112 (C19-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][2];print(r['id'],len(r['links']),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']])"`
   should print C19-R3 with merged entries marked `scout-eval`.
2. For each merged entry, `cache_sha256` equals `sha256sum ../../pdf/<cache_file>`.
3. `argument_note` has 4 or fewer sentences and the "present and verified" concession; `argument_note_revision` is 4.
4. Every merged entry has `music_domain`, `revision: 3` and a `verification` block.
5. `grep RP-112 lit/screening-C19.csv` shows one row per candidate; `grep RP-112 lit/search-log-C19.jsonl` shows the
   identity lookups.
6. Reasons C19-R1, R2, R4 and claim-level fields are unchanged by RP-112 (diff against the pre-edit snapshot).
7. `specs/rp-112-c19-r3-evidence/verification.md` has one row per candidate.

## Results (2026-12-03)

- Merged into `links`: Stober and Dornis (doi:10.5334/tismir.258; indirect, music_domain true, worded as the authors'
  argument) and Bandy and Vincent (arxiv:2105.05241; indirect, music_domain false); both `revision: 3`,
  `merged_from: "scout-eval"`, verification block; sha256 recomputed equal.
- Argument note: 4 sentences, `argument_note_revision` 4; concedes that metadata documents origins only when present
  and verified, and states the transfer limit (dataset-level evidence, not per-reference records).
- 2 screening rows and 2 search-log lines tagged RP-112; other reasons and claim-level fields unchanged against the
  pre-edit snapshot; CSV keeps 7 columns.
- Closure: counted 3 + merged pending 2; dropped 0; counted direct 1. Implemented, awaiting re-review.

## Results (red team RP-156, 2026-12-03)

- Verdict concede accepted. Merged contrary (redteam-RP-156, indirect, awaiting re-review): Stalnaker et al. 2026, Lee et al. 2026, Liang et al. 2024. Longpre et al. contrary entry gains the measured 69-72% / 16-29% figures.
- revised_text conceded to a record of the user's declaration (MidiGenesis licence is an unverified user assertion; nothing verifies it); status "conceded"; argument_note revision 5 (4 sentences); scope notes on Gebru, Stober and Dornis, Bandy and Vincent, Longpre; Agnew directness_note (stays direct, main finding contrary); redteam_response 11 items.
- Counted links unchanged: 3 counted (Gebru, Longpre, Agnew), 1 direct (Agnew); they now support only the conceded wording.

## Results (review-round3-C19)

- R3 counts per review-round3-C19: 4 counted, 1 direct; Stober and Dornis recorded partial.
- Restated to match the code: reference and licence labels are user declarations checked only for form. ReferenceCorpus::add discards the label (src/analysis/analysis.cpp:615-619), analyzeBatchDiversity checks and does not store it (src/analysis/diversity.cpp:40-42, 101-103), and licence text is stored only for archive assets (src/workspace/archive.cpp:50-53) and SoundFonts (src/export/package.cpp:47-50). Nothing is recorded for references.
- Stalnaker, Lee and Liang contrary entries carry verified source_url; the Agnew contrary duplicate carries cache_source_url and cache_sha256.

## Results (review-round4-C19)

- revised_text: "reliably only when an audit checks it"; "licence texts attached to material (archive assets, approved SoundFonts)". Note and must_answer: SoundFont rule applies to approved entries only (package.cpp:49); extension and worker manifests (extensions.cpp:30-39, worker.cpp:92) carry code and model licences, equally unverified. Bandy URL versioned (v1). R3 stays 4 / 1.
