# Tasks: Evidence C13-R2 (RP-087)

**Input**: specs/rp-087-c13-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C13.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c13/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c13/r2/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C13.json (state at or after commit f274dff4) and save a snapshot of C13-R2 (links: Yang and Lerch, MusPy, McKay and Fujinaga; contrary: empty; removed_links: Pop Music Transformer; argument_note) to sk-c13/r2/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Kumar and Sarmento verified and merged, Pop Music Transformer screened out, McKay directness aligned with the review.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) for arXiv 2304.08953 / W4366459490 (Kumar and Sarmento 2023); record any published version; log in lit/search-log-C13.jsonl with notes starting "RP-087"
- [X] T004 [P] [US1] Identity via Crossref for doi:10.1145/3394171.3413671 (Pop Music Transformer) to document the screening decision; log the call
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/arxiv-2304.08953.pdf = 7ed46d941ac0a58d7a7cde597f92404a0fdaee9fd55d70006fd16662da0ebd31; docs/pdf/ax-2002.00212.pdf = fc12c62131a7e2663e29ed620719702aa0f92a5b7f79c63e87ee3c4bcd19fc95
- [X] T006 [US1] Extract text with pdftotext into sk-c13/r2/ and read Kumar and Sarmento Sec. 3.1-3.3, Sec. 4.1, Sec. 5.2 Tables 2-4 (real-data reference values by corpus, e.g. SI-short Folk vs MAESTRO vs DadaGP); read Pop Music Transformer Sec. 5.2-5.3 Table 3 only to confirm the model-mediated effect; correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of both work_keys against C13-R2 links, contrary and removed_links in lit/C13.json
- [X] T008 [US1] Merge verified Kumar and Sarmento into C13-R2.links: keep every candidate field, set "revision": 3, "merged_from": "scout-eval", "music_domain": true, add "verified" {identity, hash_match, locator_read, date}; entailment rests on corpus-specific reference values; limitations state the tokenization effect is model-mediated, 20 songs, no significance tests, preprint
- [X] T009 [US1] Do not re-merge Pop Music Transformer: removed_links stays unchanged; record "reviewer removal (revision 2) stands; scout entry repeats the model-mediated finding" for T012
- [X] T010 [US1] Set C13-R2 McKay and Fujinaga (ismir:2004-000240) "directness": "indirect" and append to its lead_fix "directness aligned with review-round2-C04-C05-C06-C13.json (indirect)"

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C13-R2.argument_note, at most 4 sentences, joint-feature narrowing and encoding concession kept.
Independent test: quickstart.md step 3.
- [X] T011 [US2] Rewrite C13-R2.argument_note in lit/C13.json per research.md D5: Yang and Lerch and MusPy (per-metric genre and corpus differences); Kumar and Sarmento (merged, awaiting re-review: corpus-specific reference values); McKay and Fujinaga (joint, not per-metric); no contrary found; concede encoding alone not shown; then check <= 4 sentences and only C13-R2 items named

## Phase 5: Logging (P1, part of FR-006)
- [X] T012 [US1] Append 2 screening rows to lit/screening-C13.csv: Kumar and Sarmento include; Pop Music Transformer exclude with the T009 reason; claim_reason=C13-R2, stage=full_text
- [X] T013 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C13.jsonl tagged RP-087

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-5 and fix any failure in the three lit files only; note that checklists/evidence.md stays open for the independent reviewer
- [X] T015 Validate lit/C13.json parses, C13-R2 still has its 3 counted links and 2 counted direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009/T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Sibling features RP-086, RP-088, RP-089 edit other reasons of lit/C13.json:
run write steps sequentially, re-reading the file before each write.

## Parallel example
T003, T004 and T005 touch different sources and can run together.

## Implementation strategy
MVP = US1 (verified merge, directness fix); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T016 Add to the Kumar and Sarmento C13-R2 link limitations and music_domain: the three corpora differ in texture and instrumentation (monophonic folk, solo piano, multi-track rock) as much as in genre, so it shows corpus dependence, not genre dependence as such; one per-corpus mean of one structure-metric family, no spread; countable for the reference-value clause only per review-round3-C13 Kumar link (partial)
- [X] T017 Rewrite C13-R2.argument_note: drop "awaiting re-review"; state the texture/instrumentation confound and per-corpus-means limit for Kumar and Sarmento; keep the no-counterevidence statement and encoding concession per review-round3-C13 argument_notes C13-R2 (partial)
- [X] T018 Add the round-3 count state (4 countable, 3 direct) and the C13 directness rule to C13-R2 note/directness_rule per review-round3-C13 reasons C13-R2 (partial)

## Phase 8: Convergence (red team RP-150)
- [X] T019 Verify and merge Retkowski et al. 2024 (FMD, arXiv 2412.07948) into C13-R2.links, direct symbolic: genre-subset FMD 33.05-159.63 (Table 2) and MIDI vs ABC changing values and flipping POP909/MAESTRO order (Table 1); merged_from redteam-RP-150, revision 3, awaiting re-review per redteam-C13 R2 missed_contrary 2 (missing)
- [X] T020 Verify and merge Gui et al. 2024 (reference-set and genre-balance dependence of FAD, audio) and Zhang et al. 2026 (genre shortcut in a learned aesthetic scorer, audio) into C13-R2.links per redteam-C13 R2 missed_contrary 3 and RP-086 T023 (missing)
- [X] T021 Replace the encoding hedge in C13-R2.revised_text: for embedding-based metrics the input encoding changes values and orderings (FMD, MIDI vs ABC); for hand-crafted features (all MidiGenesis metrics, src/analysis/metric_registry.cpp: none embedding-based) an encoding-only effect is not shown; wording_log entry per redteam-C13 R2 overstated_links and must_answer (contradicts)
- [X] T022 Update C13-R2 argument_note and note (FMD genre range and encoding result; no counterevidence, base rate 0 of 17 opposes) and add C13-R2.redteam_response answering verdict, every audit item, base_rate_comment and must_answer; screening rows per reconcile-brief (missing)

## Phase 9: Convergence (review-round4-C13)
- [X] T023 Reword the Gui et al. C13-R2 link finding (agreement with listener ratings varied with reference set and embedding, Fig. 5; inspection of the five lowest per-song FAD excerpts suggested a genre-imbalanced reference may bias scores, Sec. 4.3, qualitative) and add Sec. 4.3 to the locator per review-round4-C13 links arxiv:2311.01616 R2 (partial)
- [X] T024 Set Zhang et al. 2026 directness indirect (real recordings, learned scorer bias) and venue ISMIR 2026 proceedings (version published) per review-round4-C13 links arxiv:2607.13903 (contradicts)
- [X] T025 Update C13-R2 note and argument_note (counts 7/5 after the Gui fix; Gui qualitative; Zhang learned-scorer bias on real recordings) per review-round4-C13 argument_notes C13-R2 (partial)

## Phase 10: Convergence (review-round5-C13)

- [X] T026 Annotate RT2-05 ('merged as a direct (audio) link') as superseded by review-round4-C13 (see RT2-09; Zhang now indirect) with a wording_log entry per review-round5-C13 issue 10 (partial)

## Phase 11: Convergence (RP-150 T014 OpenAlex rerun)

- [X] T027 Record the OpenAlex single-work identity (2026-12-04) for the R2 red-team merges checked on DataCite only (FMD W4405300913, Zhang et al. W7168773872, Gui et al. W4392902957), add the Yang and Lerch OpenAlex ID, record cache_file/source_url for the Yang and Lerch, MusPy and McKay links (hash recomputed) per FR-005 identity rule and redteam-C13 openalex_rerun_t014 (partial)
