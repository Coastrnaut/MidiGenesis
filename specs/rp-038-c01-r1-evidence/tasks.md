# Tasks: Evidence C01-R1 (RP-038)

**Input**: specs/rp-038-c01-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Create scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json after "proceed" and record C01-R1's current links (3, 1 direct) and contrary keys as the pre-merge snapshot in the scratch dir (guards against concurrent edits)

## Phase 3: User Story 1 - Counterevidence complete and answered (P1)
Goal: NotaGen verified and merged as contrary, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [US1] Resolve identity of doi:10.24963/ijcai.2025/1134 via Crossref (plain User-Agent `MidiGenesis-research/0.1`) and arXiv 2502.18008 via OpenAlex (bearer header from openalex_key, never printed); compare title, authors, year, venue with the candidate in lit/candidates/scout-contra/C01.json; log each call to lit/search-log-C01.jsonl with notes tagged "RP-038"
- [X] T004 [US1] Recompute sha256 of docs/pdf/arxiv-2502.18008.pdf and compare with `b10f17fd4e0a5914f50a491b5c7a473d8cf6c755691521e8573197f4e6bf1431`
- [X] T005 [US1] Extract text of docs/pdf/arxiv-2502.18008.pdf to the scratch dir and read Sec 4.2/Table 2 and Sec 4.3/Fig 4; correct the paraphrased finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key, DOI and arXiv ID against all C01-R1 links and contrary items in lit/C01.json
- [X] T007 [US1] If T003-T006 pass, append NotaGen to C01-R1.contrary in lit/C01.json keeping every candidate field, setting "revision": 3, adding "merged_from": "scout-contra" and "verified" {identity, hash_match, locator_read, date}; fill `openalex` from T003
- [X] T008 [US1] If any check fails, do not merge; record the reason (T010 row decision=exclude) (not needed: all checks passed)

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C01-R1.argument_note, at most 4 sentences, names only counted links and contrary items.
Independent test: quickstart.md step 3.
- [X] T009 [US2] Rewrite C01-R1.argument_note in lit/C01.json per research.md D4: MuseCoco + FIGARO + Dai 2021 entail "followed, checkable targets"; strongest counterevidence = end-to-end models (Text2midi, NotaGen if merged) reaching attribute adherence without an explicit layer; answer by scope (general-purpose LLMs, fine-grained attributes); concede the 21-prompt preprint comparison

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row for 2502.18008 to lit/screening-C01.csv (stage=full_text, decision include|exclude, reason, claim_reason=C01-R1)
- [X] T011 [US3] Confirm every T003 registry call has a search-log line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-5 and fix any failure in the three lit files only
- [X] T013 Validate lit/C01.json parses and C01-R1 still has 3 counted links and 1 direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 → T011 → T012 → T013.
US2 depends on US1's merge decision; US3 records US1's calls.

## Parallel opportunities
- T003 [registry], T004 [hash], T005 [read] touch different resources and can run together.
- Across features: none on lit/C01.json; RP-038..RP-041 serialize their writes to lit/C01.json.

## Implementation strategy
MVP = US1 (merge decision). Then US2 note, then US3 logs, then polish. Writes limited to lit/C01.json,
lit/search-log-C01.jsonl, lit/screening-C01.csv; no git writes.

## Phase 7: Convergence
Source: lit/review-round3-C01.json (independent re-review, round 3) and the lead's round-3 decisions (2026-12-03).
- [X] T014 Rewrite NotaGen's `bearing` and `entailment` in C01-R1.contrary of lit/C01.json: attribute-conditioned (explicit period-composer-instrumentation prompt), domain-trained single-stage model; 93.0/94.6% label accuracy against a 96.1/95.5% classifier ceiling on real scores (not corpus adherence); human scores still preferred (50.0 vs 41.7%, about 36 responses, no significance test); contrary only to the "versus direct generation" comparison, not to "explicit attributes are followed targets" per review contrary_reviews C01-R1 (contradicts)
- [X] T015 Set NotaGen `directness` to "direct" and add a lead_fix per the music-claim rule per review totals.directness_changed (contradicts)
- [X] T016 Relabel FIGARO and Dai et al. 2021 `directness` "direct" with lead_fix "directness per music-claim rule (lead, round 3)" per lead decision and review reasons C01-R1 (contradicts)
- [X] T017 Add `music_domain` to every C01-R1 link and contrary entry (MuseCoco, FIGARO, Dai, Text2midi, NotaGen true) per lead decision (missing)
- [X] T018 Add NotaGen beside Text2midi in the claim-level `counterargument` of lit/C01.json (domain training versus planning), described as attribute-conditioned per review claim_wording (missing)
- [X] T019 Rewrite C01-R1.argument_note with the reviewer's NotaGen sentence and drop "awaiting re-review"; mark the merged item's `change` as reviewed in round 3 per review argument_notes C01-R1 (partial)
- [X] T020 Log the round-3 fixes (no new queries) as one search-log line tagged "RP-038 round3" and validate C01.json parses; R1 counts become 3 links / 3 direct per FR-007 (partial)

## Phase 8: Convergence

- [X] T021 Merge MusicConstraintBench/MusicRLVR (arXiv 2609.23665, W7214058364) into C01-R1 `contrary` (verifier-trained direct generation 0.160 to 0.797, no plan layer) and note it as premise support (Llama-3.1-70B 0.630 single, 0.044 four constraints), revision 3, merged_from "redteam-RP-138", after identity/sha256/locator checks per FR-003, FR-011 and redteam R1 missed_contrary (missing)
- [X] T022 Merge MuseBarControl (arXiv 2407.04331, W4400434698) into C01-R1 `contrary` (bar-level chords followed 65-78%) with revision 3 and merged_from "redteam-RP-138" per FR-003 and redteam R1 missed_contrary (missing)
- [X] T023 Verify LilyBench (arXiv 2606.08722, W7163990266) and hand it to C01-R2 (validity by demos, RP-039) rather than R1; log the placement decision in screening-C01.csv per FR-005 and redteam R1 missed_contrary (missing)
- [X] T024 Answer MusicRLVR head-on in C01-R1.argument_note and revised_text: concede adherence can come from checking plus training; state what the typed plan adds only where evidenced (explicit checkable targets) per redteam R1 must_answer and lead rule 2 (missing)
- [X] T025 Narrow C01-R1.revised_text from "general-purpose LLMs" to general-purpose LLMs used without music training per redteam R1 overstated_links (contradicts)
- [X] T026 Cite MuseCoco's unfavourable arm (own Key accuracy 57.42%, Table 13 p.16; GPT-4 on 21 prompts x 5 clips vs MuseCoco on the full test set x 10, App. B.2) in the MuseCoco limitations and argument_note per redteam R1 cherry_picking and lead rule 3 (partial)
- [X] T027 State that FIGARO and Dai are in-distribution trained generators: direct for "explicit attributes are followed", not for "plan layer beats direct LLM writing"; record in their `directness` per redteam R1 cherry_picking and directness_disputes (partial)
- [X] T028 Cite both Text2midi figures (exact key CK 33.60 vs 13.70; key with duplicates CKD 35.60 vs 14.59) in its contrary entry per redteam R1 cherry_picking (partial)
- [X] T029 Add `redteam_response` to C01-R1 mapping each R1 finding to answer a/b/c/d per lead rule 1 (missing)
- [X] T030 Log identity lookups (OpenAlex, DataCite) as search-log lines tagged "RP-038 redteam", add screening rows for the three works, validate C01.json and recount R1 links/direct per FR-007 and FR-005 (missing)

## Phase 9: Convergence

- [X] T031 Add MusicConstraintBench (2609.23665) as a C01-R1 link for the premise finding (Llama-3.1-70B 0.630 -> 0.044; parseable 0.970 yet all-satisfied about 0.38, Sec 5.2), keeping the 0.797 training result as contrary, so R1's headline number comes from a counted link per review-round4 argument_notes C01-R1 and missed_support (missing)
- [X] T032 Remove the false 57.42 vs 57.64 equivalence from the MuseCoco R1 entry and redteam_response; state the comparable end-to-end figures 77.59 vs 57.64 (Table 4) with unmatched prompt sets per review-round4 redteam_response_review R1 #4 (contradicts)
- [X] T033 Restate FIGARO and Dai as direct under the C01 rule with lead_fix "directness per C01 rule (round-4 review)" per lead decision 4 and review-round4 reasons C01-R1 (partial)
- [X] T034 Re-anchor the twelve-tone harness (2607.11334) as a C01-R1 comparative link (closest published test: compiled brief, blueprint, symbolic realisation and verification beat raw LLM writing on 40 briefs x 4 models, 13.3 -> 48.1%; experts preferred it for adherence, CI .75-.95) with confounds stated (mechanism not isolated, ~157x tokens, temperature 0.2, serialism, 51.9% abstention) per lead decision 3 and review-round4 missed_support (missing)
- [X] T035 Rewrite C01-R1 revised_text and argument_note: two preprints (MuseCoco; twelve-tone harness), main number from a counted link, MusicRLVR answer weakened by Table 3 (0.393 by inference-time reranking) per review-round4 argument_notes C01-R1 (partial)
- [X] T036 Fix LilyBench author string (Antonio Rodà) and log the round-4 work as search-log lines tagged "RP-038 round4" per FR-007 and review-round4 displaced_reasons_review (partial)

## Phase 10: Convergence

- [X] T037 Correct the Text2midi R1 contrary entry: CK 33.60 vs 13.70% and CKD 35.60 vs 14.59% (p < 0.0001); TB 39.70 vs 21.71% (p = 0.1102, not significant); Table 2, PDF p.7; add source_url and the recomputed cache_sha256 of docs/pdf/doi_10.1609_aaai.v39i22.34516.pdf per review-round5 contrary_reviews C01-R1 (contradicts)
- [X] T038 Reword C01-R1 revised_text: MusicRLVR was never compared with a two-stage system; a music-trained single-stage model (Text2midi) agrees with the reference key more often than MuseCoco, and verifier training without a plan (MusicRLVR) reaches 0.797 per review-round5 claim_wording proposals and reasons C01-R1 (contradicts)
- [X] T039 Add the expert-study limits (5 raters, 8 tasks, 40 judgements, Fleiss' kappa -.13 to .03, App. I p.15) to the twelve-tone R1 finding/limitations and argument_note, and restrict the argument_note's Text2midi clause to key agreement per review-round5 links C01-R1 and argument_notes C01-R1 (partial)
- [X] T040 Replace the stale "relabelled indirect" change fields of FIGARO and Dai et al. with the round-5 restatement (direct under the C01 rule for "explicit attributes are followed" only) per review-round5 links C01-R1 (partial)
- [X] T041 Log the round-5 R1 checks as search-log lines tagged "RP-038 round5", add a wording_log entry, validate C01.json and confirm every R1 link keeps source_url/access/sha256 per FR-007 and review-round5 fixes_needed (partial)

## Phase 11: Convergence

- [X] T042 Fix the MuseBarControl author string in the C01-R1 contrary entry ("Xu, Haiming" -> "Haiming Xu") to match the R4 fix per review-round5 links C01-R4 (partial)

## Phase 12: Convergence

- [X] T043 State MuseBarControl in the C01-R1 argument_note from the untrained base (40.63%, rising to 65.27-78.33% after targeted training) and add Text2midi TBT 65.80 vs 54.63% (p=0.2051) beside TB per review-round6-C01 fixes_needed and FR-006 (partial)
- [X] T044 Rename `answer` to `answer_type` in the C01-R1 redteam_response items (codes a/b/c/d) per review-round6-C01 and FR-009 (partial)

## Phase 13: Convergence

- [X] T045 Correct the C01-R1 argument_note and R1-R6-01: MuseCoco cannot take bar-level chord controls (40.63% is its musicality score); bar-level fine-tuning reaches 65.27% and MuseBarControl 78.33% (Table 1, p.7) per review-round7-C01 argument_notes and FR-006 (contradicts)
