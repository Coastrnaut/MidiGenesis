# Tasks: Evidence C08-R4 (RP-069)

**Input**: Design documents from `specs/rp-069-c08-r4-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: last of the four C08 evidence features (after RP-068 T009); all edit `docs/lab/paper/evidence/literature/C08.json`
sequentially. Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C08.json` to the scratchpad `sk-c08/C08.before-rp069.json` (read-only reference) and confirm the JSON parses
- [X] T002 [P] Recompute sha256 of `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf`, `docs/pdf/repro-napoles-translation-mec2019.pdf` and `docs/pdf/repro-annotated-corpus-scidata2025.pdf`; compare each with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R4.json`

## Phase 2: Foundational

- [X] T003 [P] Resolve identities: reuse RP-068's Crossref/OpenAlex result for DOI 10.1145/3273024.3273027 (log a pointer line); Crossref and OpenAlex for Hentschel et al. 2025 (DOI 10.1038/s41597-025-04976-z, Scientific Data 12); for the DOI-less Nápoles López et al. 2019 abstract, the Music Encoding Conference 2019 abstracts page and an OpenAlex title search; append all queries to `docs/lab/paper/evidence/literature/search-log-C08.jsonl`

## Phase 3: User Story 1 - Measurement evidence added (P1)

**Goal**: counted links unchanged; the 2018 measurement study merged. **Independent test**: quickstart step 1.

- [X] T004 [US1] In `docs/lab/paper/evidence/literature/C08.json` reason C08-R4, confirm the three counted direct links (Foscarin et al. 2019; Hajič jr. et al. 2016; Mayer et al. 2024), the two partial links (MV2H, mir_eval) and the two contrary entries are unchanged; change nothing
- [X] T005 [US1] Extract text of `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` to the scratchpad and read Sec. 4 and Table 1 (p. 72); confirm the measured losses (about 5% of attributes changed on one path; 45-76% of onsets desynchronized on the other)
- [X] T006 [US1] If T002, T003 and T005 pass for the 2018 paper: append it to C08-R4 `links` in `docs/lab/paper/evidence/literature/C08.json` with all fields kept, `"revision": 3`, `"merged_from": "scout-repro"`, `directness` "direct"; skip if already present under C08-R4

## Phase 4: User Story 2 - Remaining candidates verified (P1)

**Goal**: the abstract and the corpus paper verified and merged or dropped. **Independent test**: quickstart steps 2 and 4.

- [X] T007 [US2] Extract and read `docs/pdf/repro-napoles-translation-mec2019.pdf` (Sec. 3 Survey pp. 1-2; Sec. 5 Results pp. 2-3); if identity and hash pass, append to C08-R4 `links` with all fields kept, `"revision": 3`, `"merged_from": "scout-repro"`, `directness` "direct", limitation "extended abstract; peer-review level uncertain" kept; otherwise drop
- [X] T008 [US2] Extract and read `docs/pdf/repro-annotated-corpus-scidata2025.pdf` (Methods, p. 3); if identity and hash pass, append to C08-R4 `links` with all fields kept, `"revision": 3`, `"merged_from": "scout-repro"`, `directness` "indirect", limitation "experience statement, not a measurement" kept; otherwise drop
- [X] T009 [US2] Write one row per candidate (three rows) to `docs/lab/paper/evidence/literature/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R4)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged works. **Independent test**: quickstart step 3.

- [X] T010 [US3] Rewrite C08-R4 `argument_note` in `docs/lab/paper/evidence/literature/C08.json`: at most 4 sentences; Foscarin et al., Hajič jr. et al. and Mayer et al. (one line for the last two) make score differences countable after canonicalisation; Nápoles et al. 2018 and 2019 (unreviewed; one line) measured format-translation losses on symbolic music; keep "c14n counts agreed poorly with human judgements", the well-formed-input limit and "no generator roundtrip study, so X5 measures it"; do not lean on MV2H or mir_eval

## Phase 6: Polish

- [X] T011 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-069-c08-r4-evidence/contracts/reason-evidence.md`; confirm reasons C08-R1..R3 are byte-identical to the T001 snapshot
- [X] T012 Record the outcome per candidate for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-068 T009 → T001-T003 → US1 (T004-T006) → US2 (T007-T009) → US3 (T010) → T011-T012 → RP-125.
Parallel: T002 and T003 [different resources]; T005, T007 and T008 text reads can run in parallel, but all writes to
`lit/C08.json` are sequential.

## Implementation strategy

MVP = US1 (the direct measurement study merged). US2 and US3 complete the reason in the same pass.

## Phase 7: Convergence

- [X] T013 Lead: independently re-review the three revision-3 links in C08-R4 (Encoding Matters 2018, direct; MEC 2019 extended abstract, direct, identity confirmed via the official MEC 2019 program and PDF hash, url corrected from the 404 folder URL to the linked PDF; Hentschel et al. 2025, indirect, cites the 2019 abstract) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdicts per FR-010 (partial) — open: re-reviews done (lit/review-round3-C08.json: Encoding Matters supports, MEC 2019 and Hentschel partial; MEC 2019 re-reviewed under the corrected URL key in review-round5-C08.json, partial); the committed claim-evidence-matrix.csv MEC 2019 row still has no reviewer, so the lead must rerun integrate.py (a scratch rerun shows independent-review-round5-C08 partial, counted False) — done: review-round4-C08 and independent-review-round5-C08 re-reviewed all three; regenerated matrix (3dc20cd6) lists the MEC 2019 row with reviewer independent-review-round5-C08 (partial, not counted)

## Phase 8: Convergence

- [X] T014 Encoding Matters R4 link: add limits (one movement, one-way translations, anonymised target formats, onset matching propagates one overrun measure to every later onset) per review R4 (partial)
- [X] T015 Add the event-matching method to C08-R4 revised_text ("or note events matched by onset") per review claim_wording r4_revised_text (partial)
- [X] T016 MEC 2019 abstract: replace the synthetic work_key with a resolvable URL-based key (official abstract PDF path), drop the survey assertion "usually asymmetric" from the finding, mark it partial / corroboration only; update its screening row key per review R4 (contradicts)
- [X] T017 Hentschel et al.: venue "Scientific Data 12, article 685"; finding says "some errors" are invisible, slur-for-tie is an encoder error; mark partial, not support per review R4 (partial)
- [X] T018 Rewrite the C08-R4 argument_note: Encoding Matters (reviewed, direct) with the propagation caveat; MEC 2019 not cited as support; no "unreviewed" per FR-007, review argument_notes R4 (contradicts)

## Phase 9: Convergence

- [X] T019 Verify (DataCite/OpenAlex identity, sha256 of docs/pdf copy, Table 1 read) and merge Wang and Jacquemard 2026 TSM diff into C08-R4 `contrary` (TSM-diff vs MusicDiff counts 2.2-4.4x apart; MusicDiff >15 min on one pair) with `merged_from: "redteam-RP-145"`, `revision: 3`, `review_status: "awaiting re-review"` per RP-145 redteam C08-R4 missed_contrary (missing)
- [X] T020 Verify and merge the Sheet Music Benchmark (Martinez-Sevilla et al. 2025; Table 2 OMR-NED vs SER) into C08-R4 `contrary`, checking the red team's "ranked encodings oppositely" against Table 2 per RP-145 redteam C08-R4 missed_contrary/cherry_picking (missing)
- [X] T021 Verify and merge Wang et al. 2026 (Sec 2.1: choice of MUSTER sub-score changes the conclusion) and Torras et al. 2024 (Sec 3: single metrics do not support definite conclusions) into C08-R4 `contrary`; update the `gaps` sentence that they were screened but not used per RP-145 redteam C08-R4 missed_contrary/cherry_picking (missing)
- [X] T022 Correct the overstated Foscarin entailment ("exactly what makes ... measurable") with its own limits (value "not useful per se"; stems, clefs, slurs, expression, ornaments, lyrics ignored; malformed XML fails) per RP-145 redteam C08-R4 overstated_links (contradicts)
- [X] T023 Correct the overstated Mayer et al. entailment (one metric TEDn through one canonicalizer, MuseScore 3.6.2) per RP-145 redteam C08-R4 overstated_links/cherry_picking (contradicts)
- [X] T024 Answer the directness findings: MEC 2019 abstract stays partial (not countable); replace the mir_eval reliance in the claim-level `counterargument` with direct symbolic evidence (TSM diff, SMB, Wang 2026) per RP-145 redteam C08-R4 directness_disputes (partial)
- [X] T025 Apply verdict "concede": reword C08-R4 to "loss counts are enumerable for a named comparison tool and metric", test it against the why/because tests and record the result (keep, or replace the reason); add `wording_log` per RP-145 redteam C08-R4 verdict (contradicts)
- [X] T026 Record the base-rate answer and must_answer (which tool and metric; whether conclusions survive a second tool or metric: not yet tested, X5 compares MGL text and compiled output byte-wise) in `redteam_response`; rewrite argument_note (4 sentences or fewer); log searches and screening rows; validate JSON per RP-145 base_rate_comment/must_answer / FR-007 / FR-008 (missing)

## Phase 10: Convergence

- [X] T027 Correct the TSM diff contrary: add the DCML1 min pair (1 vs 1) to the finding and state "2.1-4.4x on five of six listed pairs; agreed on one" in bearing, argument_note, revised_text and the response per review-round4-C08.json contrary_reviews C08-R4 TSM (contradicts)
- [X] T028 Correct the Sheet Music Benchmark contrary: "OMR-NED was 1.1-2.3 times SER; the kern-ekern gap was 1 point under one metric and 43 under the other; same order" in finding, bearing, argument_note, revised_text and the response (keep the order rebuttal; note the red team's ">2x" also overstated) per review-round4 contrary_reviews C08-R4 SMB (contradicts)
- [X] T029 Relabel Torras et al. 2024 indirect (position statement) and write "Torras et al. argue" in finding and argument_note per review-round4 contrary_reviews C08-R4 Torras (contradicts)
- [X] T030 Adopt the reviewer's because-version in `revised_text` (canonical music-aware forms give a comparison tool fixed units to match), drop "reproducibly", use one severity term ("only moderately", matching Hajic jr. et al.) in revised_text and argument_note, and re-run `why_because_test` against the current revised_claim per review-round4 why_because_review / argument_notes C08-R4 (partial)
- [X] T031 Add `answer_type` codes to all C08-R4 `redteam_response` items, correct the TSM and SMB responses, add a `wording_log` entry and validate C08.json per review-round4 redteam_coverage (3) / FR-007 / FR-008 (partial)

## Phase 11: Convergence (review round 5)

- [X] T032 Correct the TSM diff count "five of six listed pairs" to "six of seven pairs" (seven Table 1 pairs with results from both tools; six differ 2.1-4.4x, DCML1 min agrees) in the contrary finding and bearing, R4 revised_text, R4 argument_note and R4 redteam_response[0] per review-round5-C08.json contrary_reviews C08-R4 TSM / redteam_coverage (contradicts)
- [X] T033 Qualify the Sheet Music Benchmark kern-ekern gap (1 vs 43 points) as the quartet texture in the contrary bearing, R4 revised_text and R4 argument_note after re-checking Table 2 per review-round5-C08.json contrary_reviews C08-R4 SMB (partial)
- [X] T034 Record a C08-R4 `review_response` with `answer_type` for both findings, add `wording_log` entries with the previous wording, add `round5_fix` notes on both contrary entries and validate C08.json (links keep source_url, access, sha256) per FR-007 / FR-008 (partial)
