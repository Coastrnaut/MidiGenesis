# Tasks: Evidence C18-R2 (RP-107)

**Input**: specs/rp-107-c18-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c18/r2/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C18.json and save a snapshot of reason C18-R2 (links: Meredith 2023, Krause et al. 2021, Janssen et al. 2015; contrary: Krause et al., Meredith; argument_note) to sk-c18/r2/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Savage and Atkinson 2015 and Baker and Müllensiefen 2017 verified and merged into C18-R2.links, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for 10.3389/fpsyg.2017.00662: title "Perception of Leitmotives in Richard Wagner's Der Ring des Nibelungen", authors Baker; Müllensiefen, 2017, Frontiers in Psychology 8:662; one line in lit/search-log-C18.jsonl with notes starting "RP-107"
- [X] T004 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) and DOI resolution of 10.5281/zenodo.1417134 and record 1417135: title "Automatic Tune Family Identification by Musical Sequence Alignment", authors Savage; Atkinson, ISMIR 2015 pp. 162-168; log each call in lit/search-log-C18.jsonl tagged "RP-107"
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/baker2017-fpsyg-leitmotives.pdf = e251e29217f22d4a4df1e0e7b1b1778eb3d846457856076acf99cd5bc10a24a7; docs/pdf/savage2015-ismir-tunefamily.pdf = 3b079a10ebfadebac8d947ad72f9b4af86ea1a2b75f6a3981083542a5b276288
- [X] T006 [US1] Extract text with pdftotext into sk-c18/r2/ and read the locators: Baker Abstract, Sec 2 Methods (Exp. I N=100, Exp. II N=31), Sec 3 Models I-III and Tables 3-4 (pp. 4-7): recognition predictors and about 68-70% model accuracy; Savage Abstract, Table 1 and Sec 4 (pp. 165-167): 26 tunes, four families, 22/26 correct at the best setting chosen on the same data. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of both work_keys, DOIs and titles against all C18-R2 links and contrary items (Janssen et al. ISMIR 2015 is a different paper)
- [X] T008 [US1] Merge the verified works into C18-R2.links keeping every candidate field, with "revision": 3, "merged_from": "scout-theory", "music_domain": true, "verified" {identity, hash_match, locator_read, date}; Savage "directness": "direct"; Baker "directness": "indirect" (scout value "direct" noted in verified) with its limits kept in counterevidence; Savage's finding states the in-sample selection; no review verdict
- [X] T009 [US1] For any candidate failing T003-T007, do not merge; record the reason for T012

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P2)
Goal: minimal edit to C18-R2.argument_note, at most 4 sentences, concessions kept.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Revise C18-R2.argument_note in lit/C18.json per research.md D5: add Savage and Atkinson beside Janssen et al. and Meredith (variants across separate folk pieces), Baker and Müllensiefen for listener recognition with error and expertise dependence; keep the conceded confound, pitch-shift and rare-transformation results and the conclusion (symbolic, transformation-aware, error reported)
- [X] T011 [US2] Check the note names only C18-R2 links or contrary items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [X] T012 [US1] Append one screening row per work (2) to lit/screening-C18.csv: stage=full_text, decision include|exclude, reason, claim_reason=C18-R2
- [X] T013 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C18.jsonl tagged "RP-107"

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T015 Validate lit/C18.json parses; C18-R2 still has its 3 counted links and 1 direct; report "counted 3 + merged pending M" and status "implemented, awaiting re-review" (no ledger edit)

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Siblings RP-106, RP-108, RP-109 edit other reasons of lit/C18.json: write
sequentially, re-reading the file before each write.

## Parallel example
T003 (Crossref), T004 (OpenAlex/DOI) and T005 (hashes) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T015 Rewrite the Savage and Atkinson 2015 finding (doi:10.5281/zenodo.1417134) per review-round3-C18 and lead decision (b): settings chosen on the same 26 tunes; 26/26 nearest neighbours in their own family but only 22/26 grouped into significantly similar families, with tune family 2 split in two (J = .64, false positives somewhat high); add "Sec 4.3, p. 167" and Sec 5 to the locator after re-reading them in docs/pdf/savage2015-ismir-tunefamily.pdf; record the round-3 verdict (supports, direct) per FR-004/FR-007 (partial)
- [X] T016 Mark Baker and Mullensiefen 2017 (doi:10.3389/fpsyg.2017.00662) partial, not countable for C18-R2 (fails the because test: within one work, not transformation, not computational; listener perception), keeping it as a qualifier with the review verdict recorded, per FR-004 and review links (partial)
- [X] T017 Revise C18-R2.argument_note: drop Baker and Mullensiefen from support and move it to a qualifier (listeners without work-specific expertise often miss recurring motives), replace "measurable accuracy" with the measurable-error Savage and Atkinson wording, and add that no study tests motif reuse across tracks of an album; update C18-R2.note and add a wording_log entry per FR-006 and review argument_notes C18-R2 (partial)

## Phase 8: Convergence
- [X] T018 Merge Ren et al. 2017 (doi:10.5281/zenodo.1417105) and Wang et al. 2025 (doi:10.5334/tismir.250) into C18-R2.contrary after own verification (DataCite/Crossref identity, sha256, Table 1 / Tables 4-6 read) with merged_from "redteam-RP-155", revision 3, awaiting re-review, source_url, cache_sha256; screening and search-log rows, per RP-155 R2 missed_contrary (missing)
- [X] T019 Reword the overstated entailments of Meredith 2023 (single run, no test) and Baker and Mullensiefen (within one excerpt, Wagner expertise), state Janssen's annotator ceiling (kappa 0.51) and Savage's in-sample fit and oral-transmission directness caveat in note, per RP-155 R2 cherry_picking/overstated_links/directness_disputes (contradicts)
- [X] T020 Narrow R2 per RP-155 verdict: revised_text from the red team's wording adapted (detection at about annotator level only inside known tune families; open motif discovery F1 0.28-0.40 and algorithm disagreement; listener recognition only within one work; no cross-album-track study), status narrowed, revised argument_note, wording_log; record the paywalled perception leads (Marvin and Brinkman 1999, Orosz 2026, Tillmann and Bigand 2004) as unread in gaps (missing)
- [X] T021 Record C18-R2.redteam_response items for every RP-155 R2 audit item, verdict, must_answer (checker false-positive rate unmeasured: concede) and base_rate_comment (missing)

## Phase 9: Convergence
- [X] T022 Restore in C18-R2.argument_note the conceded counterevidence (leitmotif detectors exploited confounds and broke under pitch shift; richer transformation classes did not help where transformations were rare) while keeping <= 4 sentences, per SC-004/FR-006 (partial)

## Phase 10: Convergence
- [X] T023 Correct the Ren et al. 2017 contrary (doi:10.5281/zenodo.1417105) after re-reading Table 1 (Sec 3.2) and Table 2: MIREX boundary F1 0.149-0.815 (SIACFP best, 0.815), MTC-ANN folk tune families F1 0.26-0.61, fusion PPA F1 0.360 and 0.534 not above the best single algorithm; fix locator, verified.locator_read and bearing (error large and algorithm-dependent, not uniformly low); record the round-4 review result, per FR-004 and review-round4-C18 contrary_reviews C18-R2 Ren (contradicts)
- [X] T024 Correct the Wang et al. 2025 contrary (doi:10.5334/tismir.250): 13,365.5 is SIATEC only (oracle motif-note setting); compact CSA returned 27.3 against 8.2 annotated (JKU-PDD 15.6-43.2 vs 4.6); reword finding, bearing and locator_read; single composer, within-piece; record the round-4 review result, per FR-004 and review-round4-C18 contrary_reviews C18-R2 Wang (partial)
- [X] T025 Revise C18-R2.argument_note: replace 'thousands of candidates per piece' with the SIATEC/CSA counts, add Ren's 0.15-0.82 (MIREX) and 0.26-0.61 (folk families) ranges, add that a plan-level checker compares against a known source motif (closer to the known-family setting) while its false-positive rate on independent tracks stays unmeasured, drop 'pending re-review'; <= 4 sentences; wording_log, per FR-006 and review-round4-C18 argument_notes C18-R2 (partial)
- [X] T026 Annotate the C18-R2 redteam_response items that repeat the red team's wrong numbers (Ren 'F1 0.15-0.48', Wang 'thousands') with the verified corrections, per review-round4-C18 redteam_answer_review R2 (partial)

## Phase 11: Convergence
- [X] T027 Correct the Wang et al. 2025 contrary bearing to 'about 3-9x annotated for compact algorithms' (CSA 27.3 vs 8.2 on BPS-Motif, 43.2 vs 4.6 on JKU-PDD) and add 'about 43 against 4.6 on JKU-PDD' to C18-R2.argument_note; wording_log, per FR-004/FR-006 and review-round5-C18 contrary_reviews Wang and argument_notes C18-R2 (partial)

## Phase 12: Round 6 review (review-round6-C18, 2026-12-03)
- [X] T028 Optional review-round6-C18 fix 8 (argument_notes C18-R2): name MidiGenesis's album motif-recurrence metric (exact semitone intervals in four forms at any transposition, any rhythm; src/composer/album_metrics.cpp:2, 375-376 on origin/main a3408665) in C18-R2.argument_note as a known-source checker whose false-positive rate on independent tracks is unmeasured; wording_log, per FR-006 (partial)
