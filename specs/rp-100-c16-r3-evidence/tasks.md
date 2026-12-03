# Tasks: Evidence C16-R3 (RP-100)

**Input**: specs/rp-100-c16-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C16.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-100-c16-r3-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c16/ (create if missing)

## Phase 2: Foundational
- [X] T002 Re-read lit/C16.json after "proceed" and save C16-R3's links (3 counted, 2 direct), contrary keys and argument_note as the pre-merge snapshot in the scratch dir

## Phase 3: User Story 1 - Scout candidates verified and merged or dropped (P1)
Goal: Nelias (link), Datseris and Senn (contrary) verified and merged once each, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Resolve identity via Crossref (plain User-Agent) for doi:10.1038/s42005-022-00995-z, doi:10.1038/s41598-019-55981-3 and doi:10.3389/fpsyg.2016.01487 (OpenAlex where available, bearer header never printed); compare with lit/candidates/scout-theory/C16-R3.json and lit/candidates/scout-contra/C16.json; log each call to lit/search-log-C16.jsonl with notes starting "RP-100"
- [X] T004 [P] [US1] Recompute sha256: docs/pdf/nelias2022-commphys-swing.pdf vs `248a479c203ba602083960b54d5c97f8882463d27b1c5e03a51be3703fee9113`; docs/pdf/datseris2019-scirep-swing.pdf vs `21648f17718d49d255e2ebffd364a7f742d229c3e415fa757a75ab39d7298142`; docs/pdf/senn2016-fpsyg-microtiming.pdf and docs/pdf/fpsyg-2016.01487.pdf vs `905733c1cb5a9683711943cbf2b3aa311d47d13061b9b1b9f0f21345327760a4` ; on mismatch re-fetch from the candidate's recorded open-access source_url (>= 3 s between fetches, 60 s on HTTP 429), re-hash and log both hashes, else drop (spec Edge Cases)
- [X] T005 [P] [US1] Extract text of the three PDFs to the scratch dir; read Nelias Abstract and Results pp. 1-4 (456 solos, listening experiment), Datseris Abstract and Results pp. 4-5 (160 listeners; natural/quantized/expanded/inverted), Senn Abstract, Sec 3 and Fig. 3 (79 expert, 81 non-expert); correct findings if needed; decide Nelias directness per research.md R3 (direct if the delay measurements are on symbolic transcriptions)
- [X] T006 [US1] Duplicate check of the three works against C16-R3 links and contrary in lit/C16.json
- [X] T007 [US1] If checks pass, append Nelias to C16-R3.links (all fields, "revision": 3, "merged_from": "scout-theory", "music_domain": true, "verified" {...}; scout label in a note if directness changes)
- [X] T008 [US1] If checks pass, append Datseris to C16-R3.contrary ("merged_from": "scout-theory") and Senn once ("merged_from": "scout-contra", note naming scout-theory and both cache files); "revision": 3, "music_domain": true, "verified" {...}; fill empty entailment/bearing/limitations from the text read
- [X] T009 [US1] For any failure, do not merge; record the reason (T011 row decision=exclude); fill the audit trace rows in specs/rp-100-c16-r3-evidence/research.md

## Phase 4: User Story 2 - Argument note follows from counted or merged items (P1)
Goal: C16-R3.argument_note, at most 4 sentences.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Update C16-R3.argument_note in lit/C16.json per research.md R6: GrooVAE, Cancino-Chacón and Oore (counted) show velocity/timing encode and evaluate performance variation; Nelias pending re-review (systematic delays relate to a perceived property); concede Senn/Datseris (quantized rated as well or better) and small-dataset transfer limits: the reason supports control and measurement, not quality gains

## Phase 5: User Story 3 - Verification queries and decisions logged (P2)
Independent test: quickstart.md step 5.
- [X] T011 [US3] Append one screening row per work (3 rows) to lit/screening-C16.csv (stage=full_text, decision include|exclude, reason, claim_reason=C16-R3)
- [X] T012 [US3] Confirm every T003 registry call has an RP-100 line in lit/search-log-C16.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-7 and fix any failure in the three lit files only
- [X] T014 Validate lit/C16.json parses and C16-R3 still has 3 counted links (2 direct); report "counted 3 + merged pending M", status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008/T009 → T010 → T011 → T012 → T013 → T014.
RP-101 also merges Nelias (different finding) under C16-R4; run RP-100 and RP-101 writes sequentially on lit/C16.json.
MVP: US1.

## Phase 7: Convergence
- [X] T015 Add to the Nelias et al. 2022 C16-R3 link limitations: the quantized-original baseline is the soloist with microtiming removed on an optimised swing-ratio grid, and the downbeat-delayed version also moves the rhythm-section offbeats (a soloist-rhythm-section relation, not a soloist parameter alone); add lead_fix, per review-round3-C16 R3 link (partial)
- [X] T016 Add to the Datseris et al. 2019 contrary entry: naturalness of quantized versions did not differ from originals (OR 0.98), and Datseris and Nelias are one research group and paradigm; add lead_fix, per review-round3-C16 contrary_reviews Datseris (partial)
- [X] T017 Label the Senn et al. 2016 limitation "MIDI humanization is random, which is if anything less favourable" as the curator's inference; add lead_fix, per review-round3-C16 contrary_reviews Senn (partial)
- [X] T018 Relabel Oore et al. (C16-R3 link) directness "direct" with lead_fix "directness per C16 rule (round-3 review)", per lead decision 1 (missing)
- [X] T019 Revise C16-R3.argument_note: drop "pending re-review"; Nelias's gain required moving the rhythm-section offbeats too, its groove ratings moved much less than swing; Datseris and Nelias are one group; keep the closing sentence, per review-round3-C16 argument_notes C16-R3 (partial)
- [X] T020 Record round-3 counts (R3 4 counted, 4 direct after Oore relabel) in specs/rp-100-c16-r3-evidence/research.md, per review-round3-C16 reasons C16-R3 (missing)

## Phase 8: Convergence
- [X] T021 Verify Cancino-Chacon et al. 2018 Sec 4.1.3 (velocity-to-loudness mapping not standardized, non-linear, instrument-dependent) and add it as a C16-R3 contrary entry (merged_from "redteam-RP-153", revision 3, awaiting re-review); answer which renderer the MidiGenesis velocity and energy measurements assume (X3 measures MIDI velocity numbers; no renderer), per redteam-C16 R3 missed_contrary/cherry_picking/must_answer (missing)
- [X] T022 Verify Pop Music Transformer Sec 4 (finer 32nd/64th grid for swing and microtiming gave fragmented output) and add it as a C16-R3 contrary entry, per redteam-C16 R3 missed_contrary (missing)
- [X] T023 Adopt a conceded C16-R3 revised_text (velocity and onset timing are the standard measurable parameters; velocity has no standard loudness mapping across renderers; performed microtiming rated no better than quantized; supports measurement and control of the parameters, not their perceived effect) and log it citing RP-153, per redteam-C16 R3 verdict concede (missing)
- [X] T024 Relabel the Cancino-Chacon link indirect (review, descriptive) with lead_fix, and add to Nelias limitations that directness holds for the MIDI timing manipulation while the outcome is listener ratings of rendered audio, per redteam-C16 R3 directness_disputes (partial)
- [X] T025 Add to the Oore link limitations that its R3 support is design rationale (10 ms steps, 32 velocity bins), not a test of control, per redteam-C16 R3 overstated_links (partial)
- [X] T026 Record C16-R3 redteam_response (each audit item, including the paywalled Davies 2013 and Fruhauf 2013 left unread, verdict, must_answer, base rate) and rewrite the argument_note, per reconcile brief (missing)
- [X] T027 Record the red-team answers, verification and counts (R3 4 counted, 3 direct) in specs/rp-100-c16-r3-evidence/research.md, per FR trace (missing)

## Phase 9: Convergence
- [X] T028 Label Oore et al. indirect for R3 (design rationale tests no mechanism) with a directness_note, keeping all counting fields, per review-round4-C16 links C16-R3 and lead decision 2026-12-03 (contradicts)
- [X] T029 Correct the Cancino-Chacon R3 link scope to 'most probabilistic performance models reviewed' (several timing descriptors) with a directness_note (indirect, review), and the same phrase in the argument_note, per review-round4-C16 links and argument_notes C16-R3 (partial)
- [X] T030 Set the R3 verdict response to 'Partly accepted' (control and perception readings conceded; encoding reason kept, narrowed), correct the directness response to 4 counted, 2 direct, rewrite the must_answer response with X3 'energy does not control velocity (rho >= 0.8 in 0 of 6)' and the song-level energy-to-velocity scaling that X3 previews bypass, and add answer_type codes, per review-round4-C16 status_review, redteam_coverage (4) and experiment_check (contradicts)
- [X] T031 State in the R3 argument_note that MidiGenesis has no strategy parameter named velocity (deviations.md item 2): velocity is set per note or by PATCH VELOCITY in MGL and scaled by section energy at song level, per review-round4-C16 argument_notes C16-R3 (partial)
- [X] T032 Add source_url to the two R3 merges (Cancino-Chacon Sec 4.1.3, Pop Music Transformer finer grid), per review-round4-C16 provenance_review (partial)
- [X] T033 Record the round-4 changes in specs/rp-100-c16-r3-evidence/research.md, per FR trace requirement (missing)

## Phase 10: Convergence
- [X] T034 Set review_status of the two R3 red-team contrary entries (Cancino-Chacon velocity proxy, Pop Music Transformer fine grid) from 'awaiting re-review' to reviewed (review rounds 4-5), and record it in research.md, per review-round7-C16 fixes_needed 8 (partial)
