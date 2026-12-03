# Tasks: Evidence C18-R1 (RP-106)

**Input**: specs/rp-106-c18-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c18/r1/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C18.json (review-fix pass f274dff4 and any later edits) and save a snapshot of reason C18-R1 (links: Kell and Tzanetakis, Flexer 2007, Mandel and Ellis, Nasrullah and Zhao; contrary: Kim et al. 2006; argument_note) to sk-c18/r1/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Flexer and Schnitzer 2009 verified and merged into C18-R1.links, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via OpenAlex W2170096380 (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) and DOI resolution of 10.5281/zenodo.849592 and record 849593; compare title "Album and Artist Effects for Audio Similarity at the Scale of the Web", authors Flexer; Schnitzer, year 2009, venue SMC 2009 Porto with lit/candidates/scout-music/C18-R1.json; one line per call in lit/search-log-C18.jsonl with notes starting "RP-106"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/smc2009-flexer-album-artist-effects.pdf and compare with 3fb51fc5790cce02411a85c43336f8126418fba7fcd1c8590ae8492367294e22
- [X] T005 [US1] Extract text with pdftotext into sk-c18/r1/ and read the locators Sec 1 (p1), Sec 3 (p2), Sec 4.1 Table 4 and Fig. 1 (p3): confirm 254,398 songs, 18,386 albums, same-album 27.9% and same-artist-other-album 35.8% nearest-neighbour figures, and the near-absent rhythm (fluctuation pattern) album effect; correct the finding if needed (<= 2 sentences, quotes < 15 words)
- [X] T006 [US1] Duplicate check of the work_key, DOI and title against all C18-R1 links and contrary items in lit/C18.json (Flexer 2007 ismir:2007-341 is a different study, not a duplicate)
- [X] T007 [US1] If T003-T006 pass, merge into C18-R1.links: keep every candidate field, set "revision": 3, "merged_from": "scout-music", "music_domain": true, "directness": "direct" (audio noted in limitations), add "verified" {identity, hash_match, locator_read, date}; no review verdict
- [X] T008 [US1] If any of T003-T006 fails, do not merge; record the reason for T011

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P1)
Goal: C18-R1.argument_note, at most 4 sentences, reviewed wording kept, production imprint and timbre-only scope conceded.
Independent test: quickstart.md step 4.
- [X] T009 [US2] Compare the current C18-R1.argument_note with the round-2 comment in lit/review-round2-C15-C16-C18-C19.json (album-effect framing; training-composition caveat; Kim et al. hypothesis with one example); record the result in specs/rp-106-c18-r1-evidence/audit.md
- [X] T010 [US2] Revise C18-R1.argument_note in lit/C18.json per research.md D5: keep the reviewed sentences, add Flexer and Schnitzer (album precision above artist precision at web scale, timbre only, same first author as Flexer 2007), keep "measurable, not caused by a shared palette" and the untested MIDI analogue; <= 4 sentences, names only C18-R1 items

## Phase 5: Logging (P1, part of FR-005)
- [X] T011 [US1] Append one screening row to lit/screening-C18.csv: work_key doi:10.5281/zenodo.849592, stage=full_text, decision include|exclude, reason, claim_reason=C18-R1
- [X] T012 [US1] Confirm every T003 registry call has a line in lit/search-log-C18.jsonl tagged "RP-106"

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T014 Validate lit/C18.json parses; C18-R1 still has its 4 counted links and 2 direct; report "counted 4 + merged pending M", status "implemented, awaiting re-review", and the ledger baseline (2/0) vs counted (4/2) discrepancy for the lead (no ledger edit)

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 depends on US1's merge decision. Sibling features RP-107..RP-109 edit other reasons of lit/C18.json: run their
write steps sequentially, re-reading the file before each write.

## Parallel example
T003 (registry identity) and T004 (hash) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merge); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T015 Record the round-3 review verdict on Flexer and Schnitzer 2009 (doi:10.5281/zenodo.849592: supports, direct, identity and locators confirmed) in C18-R1.links of lit/C18.json, and write the C18 directness rule into C18-R1.note per lead decision (a): R1 is worded about audio timbre, so audio album/artist studies count as direct for R1 only, with no direct evidence for a MIDI palette; keep Kell and Tzanetakis as counted (not needed to trim for clarity) and record that decision per FR-004/FR-007 and review-round3-C18 links (partial)
- [X] T016 Revise C18-R1.argument_note to name Flexer 2007 and Flexer and Schnitzer 2009 explicitly (separating artist-level 2007 from album-level 2009) and drop "awaiting re-review" from C18-R1.note; add a wording_log entry citing review-round3-C18 per FR-006 and review argument_notes C18-R1 (partial)

## Phase 8: Convergence
- [X] T017 Merge Siedenburg and Mullensiefen 2017 (doi:10.3389/fpsyg.2017.00639) into C18-R1.contrary after own verification (Crossref identity, sha256 of docs/pdf/siedenburg2017-fpsyg-timbre-similarity.pdf, Table 2 / Sec 4 read) with merged_from "redteam-RP-155", revision 3, review_status "awaiting re-review", source_url and cache_sha256, plus screening and search-log rows, per RP-155 R1 missed_contrary (missing)
- [X] T018 Reword the overstated entailments of Flexer 2007 (no causal "produces") and Flexer and Schnitzer 2009 (production-sensitive spectral similarity, not a "palette"), and add music_domain to R1 links lacking it, per RP-155 R1 cherry_picking/overstated_links (contradicts)
- [X] T019 Concede R1 per RP-155 verdict: replace revised_text with the red team's wording adapted (within-album spectral similarity attributed to production; no study links a symbolic palette to it or to perceived shared sound; MIDI palette is a stated design setting), set status "conceded", state that for the MIDI-plan claim R1 has 0 direct links (labels stay direct only for the audio wording), revise argument_note, add a wording_log entry, per RP-155 R1 verdict/directness_disputes (missing)
- [X] T020 Record C18-R1.redteam_response items (finding, response, action, answer_type a-d) for every RP-155 R1 audit item, verdict, must_answer and base_rate_comment per the brief (missing)

## Phase 9: Convergence
- [X] T021 Answer review-round4-C18 reasons C18-R1 (why-test fails as written; owner rule: keep 4 reasons, replace or rewrite, never demote): search for a symbolic counterpart (instrument/program consistency within albums or artists in symbolic corpora) via OpenAlex/Crossref/DataCite, log the queries in lit/search-log-C18.jsonl and a no_direct_search trail on C18-R1; then either replace R1 with a reason its own verified links support or rewrite revised_text to the measurable property only, moving the MIDI-palette concession into argument_note; set status to the schema value "narrowed"; wording_log and redteam_response (verdict item) updated, per FR-001/FR-006 and review-round4 redteam_answer_review R1 (contradicts)
- [X] T022 Correct the Siedenburg and Mullensiefen 2017 contrary in C18-R1.contrary: locators Sec 4.1-4.3 (Tables 1-2, genre/date) and Sec 5 discussion; clips jazz, rock, pop and hip-hop (not "16 short pop clips"); "about 14-16% of the variance in similarity sortings"; bearing indirect and bounded to 0.4-0.8 s clips; record the round-4 review result, per FR-004 and review-round4 contrary_reviews C18-R1 (partial)
- [X] T023 Revise C18-R1.argument_note: "about 14-16% of the variance in similarity sortings of sub-second clips", drop "pending re-review" for Siedenburg, keep at most 4 sentences, per FR-006 and review-round4 argument_notes C18-R1 (partial)
- [X] T024 Add source_url and cache_sha256 (and cache_file) to the Kim et al. 2006 contrary zenodo:1415721, recording that the cached file is the Zenodo 1415722 version of the work, per SC-003 and review-round4 provenance_review (missing)

## Phase 10: Convergence
- [X] T025 Record Flexer 2007 (ismir:2007-341) as partial for the rewritten R1 (artist effect only, no album analysis; review-round5-C18): remove it as support from C18-R1.note and argument_note (keep it only as background for the artist baseline), keep every counting field unchanged (integrate.py reads the review verdict), report R1 counted 4 / direct 3, per FR-001/FR-006 and review-round5-C18 links C18-R1 (contradicts)
- [X] T026 Revise C18-R1.argument_note: 'relatively larger than the artist effect per song' (album precision 13.86% vs artist 8.14%; raw nearest neighbours 35.76% other albums vs 27.87% same album, Flexer and Schnitzer), <= 4 sentences, wording_log, per FR-006 and review-round5-C18 argument_notes C18-R1 (partial)
- [X] T027 Correct the PeerJ record key to doi:10.7717/peerj-cs.1410 (Angioni et al. 2023, PeerJ Computer Science, read via PMC10319258: four-artist rock MIDI classification, no album or within-artist instrumentation measure; exclusion stands) in screening-C18.csv (append a corrected row; mark the old row superseded) and C18-R1.no_direct_search, per FR-005 and review-round5-C18 no_direct_search_review (contradicts)
- [X] T028 Tidy stale 'awaiting re-review' fragments in C18-R1.note and redteam_response action fields where the item is now reviewed, per review-round5-C18 redteam_answer_review (partial)
