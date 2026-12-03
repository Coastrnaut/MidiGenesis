# Tasks: Evidence C11-R1 (RP-078)

**Input**: specs/rp-078-c11-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C11.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c11/
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Ensure the scratch dir sk-c11/ exists for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C11.json after "proceed" and save C11-R1's current links (HELM, Biderman, Kapoor uncounted, OLMES), contrary keys and argument_note as a pre-merge snapshot sk-c11/rp-078-before.json (guards against concurrent edits)

## Phase 3: User Story 1 - Candidates verified and merged or dropped (P1)
Goal: HAL and Zhu et al. merged into C11-R1.links, Cai et al. into C11-R1.contrary, or each dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of HAL (arxiv:2510.11977, OpenAlex W4415257516): title, authors, year, venue; check the "ICLR 2026" venue claim against OpenAlex locations or the PDF header, else set `version: "preprint"` and correct `venue`; log each call to lit/search-log-C11.jsonl with `"rp":"RP-078"`
- [X] T004 [P] [US1] Resolve identity of Zhu et al. via Crossref works/10.52202/085713-5547 (User-Agent `MidiGenesis-research/0.1`); if unresolved, via OpenAlex W7197047848 and arXiv 2507.02825; log calls with RP-078
- [X] T005 [P] [US1] Resolve identity of Cai et al. (arXiv 2504.04715) via OpenAlex (bearer header from openalex_key, never printed); fill `openalex`; log calls with RP-078
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2510.11977.pdf, docs/pdf/arxiv-2507.02825.pdf, docs/pdf/arxiv-2504.04715.pdf and compare with the recorded `cache_sha256` (f224b5ef..., 6bee0717..., 0397bc30...)
- [X] T007 [US1] Extract the three PDFs' text to sk-c11/ and read the locators: HAL Sec 1 and Sec 4 findings 5-6, Fig. 2-3; Zhu Abstract, Sec 1, Sec 5.1-5.3; Cai Sec 4.1, Table 2, Fig. 3; correct any finding that does not match (paraphrase; quotes < 15 words)
- [X] T008 [US1] Duplicate check: work_key, DOI and arXiv ID of each candidate against all C11 reasons' links and contrary lists in lit/C11.json
- [X] T009 [US1] Assess directness of HAL and Zhu under the C10-C12 definition (mechanism tested in LLM agents or applications); where it differs from the scout's "indirect", write the new value to `directness` and the scout's to `directness_scout`
- [X] T010 [US1] Re-read lit/C11.json, then append passing HAL and Zhu to C11-R1.links keeping every candidate field, with "revision": 3, "merged_from": "scout-llm", "music_domain": false, "verified": {identity, hash_match, locator_read, date, by: "RP-078"}; put HAL's own caveat (exposes, does not remove, scaffold effects) in `limitations`
- [X] T011 [US1] Append passing Cai et al. to C11-R1.contrary keeping every candidate field, with "revision": 3, "merged_from": "scout-contra", "music_domain": false, "verified"
- [X] T012 [US1] For any candidate failing T003-T008: do not merge; record the failing check for T015

## Phase 4: User Story 2 - Argument note follows from counted or merged evidence (P1)
Goal: C11-R1.argument_note, at most 4 sentences, names only counted links or merged items. Independent test: quickstart.md step 3.
- [X] T013 [US2] Rewrite C11-R1.argument_note in lit/C11.json per research.md D5: HELM, Biderman, OLMES (counted) plus merged HAL and Zhu entail that implementation choices outside the model change scores and relative standing, so a common contract removes this confound; concede that a fixed format is itself a treatment (Sclar, Mizrahi, Tam, OLMES) and that the contract controls only the client side (Cai, if merged); set "argument_note_revision": 4
- [X] T014 [US2] Count the note's sentences (<= 4) and check every named work against C11-R1.links and C11-R1.contrary

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T015 [US3] Append one row per candidate to lit/screening-C11.csv (stage=full_text, decision include|exclude, reason starting "RP-078:", claim_reason=C11-R1); Cai's row notes that it also bears on C11-R2
- [X] T016 [US3] Confirm every T003-T005 registry call has a line in lit/search-log-C11.jsonl tagged RP-078

## Phase 6: Polish
- [X] T017 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T018 Validate lit/C11.json parses and C11-R1 still has 3 counted links and 3 direct; status for the lead: "implemented, awaiting re-review" (merged links uncounted until re-review)

## Dependencies
T001 → T002 → T003..T006 [P] → T007 → T008 → T009 → T010/T011/T012 → T013 → T014 → T015 → T016 → T017 → T018.
US2 depends on US1's merge decisions; US3 records US1's calls. Across features, RP-078 runs before RP-079, RP-080 and
RP-081, which serialise their writes to lit/C11.json in that order.

## Parallel opportunities
- T003, T004, T005 (registry) and T006 (hashes) touch different resources.

## Implementation strategy
MVP = US1 (merge decisions). Then US2 note, US3 logs, polish. Writes limited to lit/C11.json,
lit/search-log-C11.jsonl, lit/screening-C11.csv; no git writes; `.specify/feature.json` untouched.

## Phase 7: Convergence
- [X] T019 Set Zhu et al. (C11-R1) to verdict partial (validated, not common, evaluation code) and remove "reward code ... changes relative standing" from the C11-R1 argument_note, per lit/review-round3-C11.json links Zhu (partial)
- [X] T020 Mark Kapoor et al. in C11-R1 as partial with directness direct and add the App. E Table A7 locator and its confounds (run variance, API drift) to its limitations; leave its C11-R3 use unchanged, per review-round3 Kapoor (partial)
- [X] T021 Correct HAL in C11-R1: cite Sec 4.1 finding 7 (same-model scaffold effect, 9/12 and 11/12) instead of finding 6, and set the provider-lessons locator to "App. A3 hurdles 8-9 (pp. 20-21)", per review-round3 HAL (partial)
- [X] T022 Rewrite the C11-R1 argument_note to "hold fixed and report" instead of "remove this confound" and drop stale "pending re-review" markers (HAL counted), per review-round3 argument_notes C11-R1 (contradicts)
- [X] T023 Apply review directness labels in C11-R1 (Biderman et al. and OLMES indirect; keep the old value in directness_worker) with lead_fix "directness per C11 rule (round-3 review)", per review-round3 totals.directness_changed (contradicts)
- [X] T024 Log the round-3 fixes for C11-R1 in lit/search-log-C11.jsonl tagged RP-078 (sources used for identity: none new; OpenAlex not called), per lead message 2026-12-03 (missing)

## Phase 8: Convergence
- [X] T025 Delete "so they are not confounded with the provider" from the C11-R1 argument_note; concede that the fixed contract interacts with each model and that differences below the contract (serving stack, weight precision, nondeterminism: Reddy 2026, Atil et al., Gao et al.) remain; narrow revised_text to configurations compared under a stated contract, per lit/redteam-C11.json C11-R1 must_answer and verdict concede (contradicts)
- [X] T026 Verify Reddy 2026 (identity, sha256 of docs/pdf/rs-9776212-v1.pdf, Sec 4.2-4.4 read) and add it to C11-R1.contrary (revision 3, merged_from "redteam-RP-148", review_status "awaiting re-review"); move Cai et al. from C11-R1.contrary to C11-R2.contrary, per redteam C11-R1/R2 missed_contrary (missing)
- [X] T027 Apply round-4 record fixes to C11-R1: HAL verified.locator_read (findings 4-7, hurdles 8-9) and hurdles 8-9 on p. 21; HAL finding 7 cost-accuracy note; OLMES music_domain false; write "Kapoor et al. 2024" where arXiv 2407.01502 is meant, per lit/review-round4-C11.json links and argument_notes (partial)
- [X] T028 Record redteam_response on C11-R1 (every audit item, verdict, must_answer, base rate), a wording_log entry citing RP-148, and search-log and screening rows tagged RP-078, per reconcile-brief "How to answer findings" (missing)

## Phase 9: Convergence
- [X] T029 Correct the Reddy 2026 C11-R1 contrary entry: state the Abstract (semantic) versus Sec 4.2 (exact-match) inconsistency for code 30-70%, add Sec 4.1 task correctness (every cell passed at least 92% of code tests, at least 75% of factual prompts), the author's "not a model-quality finding", semantic repeatability above 95% in most cells (Sec 4.3) and the OpenRouter dependency; narrow the bearing to surface form, per lit/review-round5-C11.json contrary_reviews C11-R1 (contradicts)
- [X] T030 Rewrite the C11-R1 note concession to lead with Gao et al. and Cai et al. Fig. 3, Reddy third as a preprint, "mostly in surface form", and name repeated runs, per review-round5 argument_notes C11-R1 and reddy_overweighting (partial)
- [X] T031 Try the open-access journal version of Yang 2026 (Finance Research Letters doi:10.1016/j.frl.2026.110909); if only HTML or a bot challenge is returned, record it as an unread lead (no bypass) in search-log and screening, per review-round5 missed_contrary (missing)
- [X] T032 Add answer_type codes (a-d) to every C11-R1 redteam_response item, per reconcile-brief answer-code legend (missing)

## Phase 10: Convergence
- [X] T033 R1 note: "the same weights diverge across serving stacks (Gao et al.; Cai et al., preprint), mostly in surface form where measured, except one empty-output case (Reddy, preprint), and repeated runs vary in accuracy by up to 15% (Atil et al.)"; mention Cai's "largely consistent" local cross-framework finding, per lit/review-round6-C11.json argument_notes (contradicts)
- [X] T034 Reddy R1 finding: add "except arithmetic, where 4 of 22 cells fell below 75% (the Sec 4.4 empty-output case)"; Yang response notes the journal version also returned a bot page; set Zhu et al. verdict_proposed partial, per review-round6 claim_wording and verdict_proposed_check (partial)

## Phase 11: Convergence
- [X] T035 Reddy 2026 C11-R1 finding: report the Sec 4.1 correctness counts as the author's (all 22 cells at least 75% factual, 18 of 22 arithmetic, every cell at least 92% code) and state that they do not reconcile with Sec 4.4 (two GPT-OSS-20B cells returned empty content on factual and arithmetic prompts); add a wording_log entry with the previous wording, per lit/review-round7-C11.json issue 1 (contradicts)
