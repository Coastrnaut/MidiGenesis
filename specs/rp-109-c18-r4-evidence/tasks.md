# Tasks: Evidence C18-R4 (RP-109)

**Input**: specs/rp-109-c18-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c18/r4/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C18.json and save a snapshot of reason C18-R4 (links: Yin et al. 2022, SSIMuse 2025, Batlle-Roca et al. 2024; contrary: SSIMuse, Batlle-Roca et al.; argument_note) to sk-c18/r4/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Choi et al. 2025 and Sturm and Maruri-Aguilar 2021 verified and merged into C18-R4.links, or dropped with logged reasons.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via OpenAlex W4415251942 (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) for arXiv 2509.16662: title "On the De-duplication of the Lakh MIDI Dataset", authors Choi; Kim; Ryu; Nam; Jeong, 2025; resolve 10.5281/zenodo.17706328 once and record whether it is the same paper at ISMIR 2025; one line per call in lit/search-log-C18.jsonl with notes starting "RP-109"
- [X] T004 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for 10.5920/jcms.950: title "The Ai Music Generation Challenge 2020: Double Jigs in the Style of O'Neill's 1001", authors Sturm; Maruri-Aguilar, 2021, Journal of Creative Music Systems; log the call tagged "RP-109"
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/arxiv-2509.16662.pdf = 9f1a0f77a87c12d82c37f88ca649a54e8492cb600c990c929da57ac93d9b7022; docs/pdf/jcms2021-sturm-ai-challenge.pdf = 4393d20667e0a826a43e4d3b27e8d2ed16f6e2ebe68a8e99ec03d901264424af
- [X] T006 [US1] Extract text with pdftotext into sk-c18/r4/ and read the locators: Choi Abstract (p1), Sec 2 and Table 1 (p2), Sec 6 and Tables 3-4 (p5): recall at precision 0.9 (about 34% single model, 41% union), at least 38,134 of 178,561 files removed; Sturm Abstract (p2), evaluation design (p4), Table 1 notes (p6), judges' panel (pp. 7-8): seven transcriptions rejected for plagiarism, no case flagged by all judges. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of both work_keys, DOIs, arXiv IDs and titles against all C18-R4 links and contrary items
- [X] T008 [US1] Merge the verified works into C18-R4.links keeping every candidate field, with "revision": 3, "merged_from": "scout-music", "music_domain": true, "verified" {identity, hash_match, locator_read, date}; Choi "directness": "direct", "version": "preprint" unless T003 verified the Zenodo record as the same ISMIR 2025 paper (then add its DOI and venue, one entry); Sturm "directness": "indirect"; low recall and judge disagreement stay in counterevidence; no review verdict
- [X] T009 [US1] For any candidate failing T003-T007, do not merge; record the reason for T012

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P1)
Goal: C18-R4.argument_note, at most 4 sentences, detection floors kept, transfer gap narrowed not closed.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Revise C18-R4.argument_note in lit/C18.json per research.md D5: keep Yin, SSIMuse and Batlle-Roca with the floor (about 5-10% exact copying in audio); add Choi et al. (duplicate screening inside one symbolic collection, low recall at high precision) and Sturm and Maruri-Aguilar (inconsistent human screening); concede method dependence (SSIMuse baseline, FAD failure) and that within-album duplication among generated tracks remains untested
- [X] T011 [US2] Check the note names only C18-R4 links or contrary items and has <= 4 sentences

## Phase 5: Logging (P1, part of FR-005)
- [X] T012 [US1] Append one screening row per work (2) to lit/screening-C18.csv: stage=full_text, decision include|exclude, reason, claim_reason=C18-R4
- [X] T013 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C18.jsonl tagged "RP-109"

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [X] T015 Validate lit/C18.json parses; C18-R4 still has its 3 counted links, all direct; report "counted 3 + merged pending M", status "implemented, awaiting re-review", and the ledger baseline (2/2) vs counted (3/3) for the lead (no ledger edit)

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Siblings RP-106..RP-108 edit other reasons of lit/C18.json: write
sequentially, re-reading the file before each write.

## Parallel example
T003 (OpenAlex/DOI), T004 (Crossref) and T005 (hashes) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T015 Replace C18-R4.text/revised_text with the reviewer's wording (similarity screening detects copied or duplicated material, with measured detection floors and error, including transposed and mode-changed copies that exact matching misses) and set status "narrowed", with a wording_log entry, per review reason_texts C18-R4 and lead decision (d) (contradicts: "diversity screening" fails the because test)
- [X] T016 Cache the published ISMIR 2025 PDF of Choi et al. (scratchpad rr3-c18/dl/zenodo-17811316-choi2025.pdf) into C:/GIT/MidiGenesis/docs/pdf/, recompute sha256 (expect b7c4ae08...6d9f5f), set doi 10.5281/zenodo.17811316, venue ISMIR 2025 (Daejeon) pp. 44-51, locator "Abstract p. 44; Sec 6, Tables 3-4, p. 48 (proceedings)", keep work_key and arxiv; check the numbers against the published text; record the round-3 verdict per FR-003/FR-004 and review links (partial)
- [X] T017 Relabel Sturm and Maruri-Aguilar 2021 (doi:10.5920/jcms.950) direct (generated symbolic tunes) with lead_fix, add to its finding that two of the seven rejected transcriptions (1641, 98) were identified only in the third stage, cite both Sec 3.1 (judge A 4) and Sec 4.2 (judge A 5), and record the round-3 verdict per FR-004 and review links (partial)
- [X] T018 Revise C18-R4.argument_note: mark "motivates a measured threshold" as our inference, say most detections came from search tools (TunePal, interval search), add that the Brosna copies were transposed by a whole step with a mode change so exact-match screens would miss them; update C18-R4.note (drop "awaiting re-review") per FR-006 and review argument_notes C18-R4 (partial)

## Phase 8: Convergence
- [X] T019 Merge Flexer 2014 (doi:10.5281/zenodo.1416970), Daikoku et al. 2020 (doi:10.31234/osf.io/76fmq), Tevet and Berant 2021 (doi:10.18653/v1/2021.eacl-main.25, indirect text) and Flexer and Lallai 2019 (doi:10.5281/zenodo.3527852, mixed) into C18-R4.contrary after own verification, merged_from "redteam-RP-155", revision 3, awaiting re-review, source_url, cache_sha256; screening and log rows, per RP-155 R4 missed_contrary (missing)
- [X] T020 Add Yin et al.'s own limitations (cardinality score defeated by subtle timing variation, ignores distinctiveness, tuning; human baseline originality 0.699) to the Yin link; reword the Choi ("does detect substantial duplication") and Sturm ("does catch copies") entailments; relabel Batlle-Roca indirect (audio; R4 not an audio reason) per RP-155 R4 missed_contrary/overstated_links/directness_disputes (contradicts)
- [X] T021 Narrow R4 per RP-155 verdict: revised_text from the red team's wording adapted (near-verbatim copying with method-dependent floors; transformed duplicates caught only by tool-assisted expert search, inconsistently; low human agreement; a passing screen does not certify diversity), argument_note, Flexer and Grill 2016 unread, wording_log (missing)
- [X] T022 Record C18-R4.redteam_response items for every RP-155 R4 audit item, verdict, must_answer (threshold calibration: concede, our inference) and base_rate_comment (missing)

## Phase 9: Convergence
- [X] T023 Revise C18-R4.argument_note (and any redteam_response item or revised_text phrase that repeats it): seven copies were found, but of four whole-step, mode-changed copies one (3745) was caught by no judge (Sec 4.1) and one (98) only after rating (Table 2 caption), so transformed copies largely evaded tool-assisted expert screening; scope Daikoku to a cross-cultural sample of 30 traditional songs; present Flexer 2014 as a limit on reading a passing screen as diversity; drop 'pending re-review'; <= 4 sentences; wording_log, per FR-006 and review-round4-C18 links C18-R4 Sturm and argument_notes C18-R4 (contradicts)
- [X] T024 Correct the Daikoku et al. 2020 contrary: Crossref author order (Daikoku, Ding, Sanne, Benetos, Wood, Shimozono, Fujii, Savage; PDF spells Shimizono), human agreement as mean pairwise kappa .29 ('fair'), cross-cultural scope (30 traditional songs from the Cantometrics tape, two audio algorithms) in finding, bearing and context; record the round-4 review, per FR-004 and review-round4-C18 contrary_reviews Daikoku (partial)
- [X] T025 Reword the Flexer 2014 contrary bearing (general 'sounds similar' audio judgements, not copy detection: caps a diversity/redundancy reading of a screen, not duplicate detection against known versions); fix locators Flexer and Lallai 2019 (intra-rater Table 4) and Tevet and Berant 2021 (conTest Sec 6.4); record round-4 reviews, per FR-004 and review-round4-C18 contrary_reviews (partial)
- [X] T026 Set the Choi et al. link source_url to https://zenodo.org/records/17811316/files/000005.pdf (keep every counting field), per SC-003 and review-round4-C18 provenance_review (partial)

## Phase 10: Convergence
- [X] T027 Restore the inconsistent-detection reading of Sturm and Maruri-Aguilar after verifying Table 2 with pdftotext -raw (3745 marked P by judge A; 4589 judges A and D; 6951 judges A, B and C; 98 only in the third stage): reword C18-R4.revised_text, the Sturm entailment and C18-R4.argument_note with the reviewer's wording, record the Sec 4.1 text vs Table 2 / Sec 3.1 contradiction in the link, and correct the Sturm redteam_response item; wording_log, per FR-004/FR-006 and review-round5-C18 links C18-R4 Sturm and argument_notes C18-R4 (contradicts)
- [X] T028 Add source_url, cache_file, cache_sha256 and access to the revision-3 contrary arxiv:2407.14364 (same work and cache as the counted Batlle-Roca link; mark it a cross-reference), per SC-003 and review-round5-C18 provenance_review (missing)

## Phase 11: Round 6 review (review-round6-C18, 2026-12-03)
- [X] T029 Optional review-round6-C18 fix 8: add 'Table 2 rows 4589, 98, 6951, 3745' and 'Sec 4.1 (3745)' to the Sturm link locator (doi:10.5920/jcms.950) after re-reading Table 2 with pdftotext -raw; keep every counting field; wording_log, per SC-003 (partial)
- [X] T030 Append a round-6 addendum to the C18-R4 must_answer redteam_response: the album layer has no similarity screen; the core MG-270 within-batch duplicate rate (include/midigenesis/analysis/diversity.h:70-88) exists but is not wired to albums, per review-round6-C18 redteam_answer_review (partial)
