# Tasks: Evidence C01-R3 (RP-040)

**Input**: specs/rp-040-c01-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md,
contracts/no-direct-search.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-039 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R3's links (Atil, Ouyang, Yuan) with their directness labels to the scratch dir

## Phase 3: User Story 1 - Music-domain direct link or documented absence (P1)
Goal: Music Atelier verified and merged as direct, or dropped; 6+ trail queries logged either way.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Resolve identity of doi:10.24963/ijcai.2026/614 via Crossref and OpenAlex W7213429028 (bearer header, never printed); compare title, authors (Hu; Liu; Zhang; Fontaine; Chen), year 2026, venue IJCAI-26 with lit/candidates/scout-music/C01-R3.json; log calls to lit/search-log-C01.jsonl with notes tagged "RP-040"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/ijcai2026-music-atelier.pdf; must equal `d103542fda99d2e06c67423161dff61822b86bbd34529a9b24eae5763f28e00f`
- [X] T005 [P] [US1] Extract text and read Sec 4.3 "Stability of Realization under Fixed Reasoning" (Insight 5, PDF p.7) and Table 4 / Fig 3 (PDF p.6); confirm repeated runs from identical intent and reasoning gave different ABC output; note whether sampling settings are stated anywhere in the paper; correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Decide directness per research.md D1 ("direct if Sec 4.3 shows repeated LLM runs from identical input giving different symbolic music"); set limitations to state idea-level measurement, one worked example (11 runs) and sampling settings (stated or "not stated")
- [X] T007 [US1] Duplicate check against C01-R3.links; if T003-T006 pass, append the item to C01-R3.links in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-music", "verified" {identity, hash_match, locator_read, date}
- [X] T008 [US1] Run at least 6 new queries across OpenAlex and Crossref (publication_year 2023-2026 where useful, per-page <= 10) for music-domain LLM run-to-run variation: synonyms run-to-run variability / nondeterminism / reproducibility / repeated generations / consistency × symbolic music / ABC notation / MIDI / LLM composition, plus one forward-chaining step (OpenAlex `cites:` on Atil et al., filtered for music); log each to lit/search-log-C01.jsonl tagged "RP-040 trail"
- [X] T009 [US1] If no direct link survives T007, write C01-R3.no_direct_search in lit/C01.json per contracts/no-direct-search.md ("len(queries) >= 6", ">= 2 distinct sources", conclusion, date, prior_queries_ref) (not needed: Music Atelier survived as a direct link; the 8-query trail is in the search log)

## Phase 4: User Story 2 - Directness label matches the review (P1)
Independent test: quickstart.md step 1 (Yuan indirect).
- [X] T010 [US2] Set Yuan et al. 2025 (doi:10.52202/085713-5653) `directness` to "indirect" in C01-R3.links of lit/C01.json if not already, and add a screening note row "aligned with review-round2-C01-C02-C03-C17" to lit/screening-C01.csv

## Phase 5: User Story 3 - Honest note scope (P1)
Independent test: quickstart.md step 4.
- [X] T011 [US3] Rewrite C01-R3.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): hosted APIs vary at temperature 0 and fixed seed (Atil, Ouyang); mechanism (Yuan) and music-domain realisation variation (Music Atelier, if merged); repeatability must come from a downstream seeded stage, a design property tested in X1, not literature; concede local FP32 near-determinism and the idea-level, single-example music evidence

## Phase 6: Polish
- [X] T012 Append screening rows (Music Atelier decision; any trail hits screened) to lit/screening-C01.csv
- [X] T013 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T014 Validate lit/C01.json parses; report C01-R3 counts (4/1 or 3/0 + trail); status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 [P] → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013 → T014. Starts after RP-039.

## Parallel opportunities
T003-T005 independent; T008 queries may run while T005 reading proceeds (respect OpenAlex limits).

## Implementation strategy
MVP = US1 (merge decision plus trail). Then US2 label, US3 note, polish. Writes only to the three lit files; no git writes.

## Phase 7: Convergence
Source: lit/review-round3-C01.json (independent re-review, round 3) and the lead's round-3 decisions (2026-12-03).
- [X] T015 Narrow Music Atelier's `entailment` in C01-R3.links of lit/C01.json to "LLM outputs vary across runs in practice, with the reasoning (plan) held fixed"; state that settings are unstated so it does not support "even at temperature 0 and fixed seed"; stop leaning on Table 4 (plan-to-artifact fidelity) per review links C01-R3 (contradicts)
- [X] T016 Fix Music Atelier's locator: Sec 4.1 setup is on PDF p.4 per review links C01-R3 locator_checked (contradicts)
- [X] T017 Replace C01-R3.revised_text with the reviewer's proposed_r3_revised_text per review claim_wording (partial)
- [X] T018 Add `music_domain` to every C01-R3 link (Atil false, Ouyang false, Yuan false, Music Atelier true) per lead decision (missing)
- [X] T019 Rewrite C01-R3.argument_note: Music Atelier supports variation in practice with the plan held fixed, settings unknown (not temperature 0); drop "awaiting re-review"; mark Music Atelier's `change` as reviewed in round 3 per review argument_notes C01-R3 (partial)
- [X] T020 Log the round-3 fixes (no new queries) as one search-log line tagged "RP-040 round3"; validate C01.json; R3 stays 4 links / 1 direct per FR-007 (partial)

## Phase 8: Convergence

- [X] T021 Check the red team's "R3 does not bear on adherence" finding against the "because" test; if it holds, move the repeatability reason (text, links, notes) intact into a new claim-level `displaced_reasons` entry of lit/C01.json with target "C20 (proposal)" so C01 keeps four reasons per lead rule 1 and redteam R3 verdict (contradicts)
- [X] T022 Replace C01-R3 with an adherence-bearing reason: plan-level checking against the brief (explicit typed targets let a verifier detect, reject or repair violations), backed by verified music-direct evidence (twelve-tone harness 2607.11334: 13.3% to 48.1%; MusicConstraintBench 2609.23665: deterministic verifiers on explicit constraints), with contrary entries (51.9% abstention; legal-but-degenerate output; verifier-trained direct generation needs no plan) per lead rule 1 and FR-003 (missing)
- [X] T023 In the displaced repeatability block, replace "repeatability has to come from a downstream seeded stage" with "a seeded compiler is one route" (storing the plan or FP32 greedy serving are others) per redteam R3 overstated_links and lead rule 3 (contradicts)
- [X] T024 Restrict Music Atelier's directness in the displaced block to "LLM output varies across runs" in music, not the temperature-0 clause per redteam R3 directness_disputes (partial)
- [X] T025 Merge Picard (2109.08203, W3199892937) and Bouthillier et al. (2103.03098, W3135261467) as contrary entries of the displaced repeatability block (one seed is one draw; X1 shows repeatability, not robustness), revision 3, merged_from "redteam-RP-138", after identity/sha256/locator checks per redteam R3 missed_contrary (missing)
- [X] T026 Record the red team's reproducibility wording ("is one route"; report X1 across several seeds) as the proposed C20 wording in the displaced block per redteam R3 proposed_wording (missing)
- [X] T027 Add `redteam_response` to the new C01-R3 and to the displaced block mapping each R3 finding to answer a/b/c/d per lead rule 1 (missing)
- [X] T028 Log identity lookups as search-log lines tagged "RP-040 redteam", add screening rows, validate C01.json and recount the new R3 links/direct per FR-007 (missing)

## Phase 9: Convergence

- [X] T029 Reword C01-R3 to review option (a): verification against explicit targets at inference time; re-point MusicConstraintBench to Table 3 (best-of-8 verifier rerank 0.160 -> 0.393; Single 0.225 -> 0.685) and PICARD to execution accuracy 74.4 -> 79.3% (exact match 71.5 -> 75.5%, Table 1) per lead decision 1 and review-round4 reasons C01-R3 (contradicts)
- [X] T030 Mark the twelve-tone harness and the MusicConstraintBench training figure (0.797) partial for R3 (mechanism not isolated; training effect), keep 0.797 as contrary only, and move the harness's comparative use to R1 per lead decisions 1 and 3 (contradicts)
- [X] T031 Rewrite C01-R3 argument_note and redteam_response: concede plan independence (the same verification is available to a direct generator whose brief is explicit), drop "tested only in X2" (X2 has no LLM and ties at ceiling) per review-round4 argument_notes C01-R3 (partial)
- [X] T032 Run and log a contrary/no-direct search of at least 6 queries for the new R3 (OpenAlex if budget allows, else Crossref/DataCite, never keyless), screen results, and write the C01-R3 `no_direct_search` string per review-round4 no_direct_search_review and FR-002 (missing)
- [X] T033 Fix Bouthillier's preferred citation (MLSys 2021, no Crossref DOI) in the displaced block and record that the new R3 had no blind red team of its own per review-round4 contrary_reviews and redteam_response_review (partial)

## Phase 10: Convergence

- [X] T034 Rescope C01-R3 (owner rule: keep four reasons) to the prose-to-targets step: a typed plan is where a prose brief becomes explicit, checkable targets; rewrite revised_text, status ("narrowed"), argument_note and note; record the "C01 enables C06" relation as an edge (verification gains belong to C06) per review-round5 reason_tests C01-R3 option (b) and claim_wording proposals (contradicts)
- [X] T035 Merge MuseCoco's text-to-attribute result (99.96% template text vs 75.88-78.11% on 17 musician-written texts; Sec 4.3.1, Tables 5-6, PDF pp.8-9; App. A/B.3 Table 12) as a C01-R3 link (trained BERT: indirect for an LLM plan writer), revision 3 with source_url and cache_sha256 per review-round5 missed_support C01-R3 (missing)
- [X] T036 Search (arXiv API; OpenAlex if budget allows; Crossref/DataCite for identity) for verified evidence on LLM or model extraction of structured targets from free-text music (or analogous) briefs; verify identity, sha256 and locators, merge supporting works as revision-3 links and opposing findings as contrary, log every query and screen results, so R3 reaches at least two proposed links, else record the honest count and gap per review-round5 claims C01 and FR-002/FR-007 (missing)
- [X] T037 Mark PICARD verdict_proposed "partial" for C01-R3 (grammar/schema validity during decoding, not the brief's targets; same finding as R2) and update the MusicConstraintBench R3 link's stale limitations ("no plan layer; reranking needs 8-64 samples per item; training beats reranking (0.797 vs 0.393)") and its bearing for the rescoped reason per review-round5 links C01-R3 (contradicts)
- [X] T038 Add source_url and cache_sha256 (with identity fields) to the two revision-3 R3 contrary entries (MusicConstraintBench 2609.23665; twelve-tone 2607.11334) per review-round5 contrary_reviews C01-R3 (partial)
- [X] T039 Add round-5 redteam_response items for R3 (because test, PICARD, restates C06/C02-R4, missed MuseCoco support), rewrite the no_direct_search string with the arXiv trail, keep the "needs a blind red team" open item and log "RP-040 round5" per review-round5 no_direct_search_review and redteam_needed (partial)

## Phase 11: Convergence

- [X] T040 Normalise `merged_from` of the round-5 C01-R3 links and contrary entries to the "scout-<name>" form ("scout-RP-040-round5"), keeping their origin in `scout` per FR-004 (partial)

## Phase 12: Convergence

- [X] T041 Reframe C01-R3 (red-team verdict concede; keep four reasons) around a typed plan exposing the prose-to-targets translation as an artefact that can be inspected and corrected before notes exist; replace "governs/bounds" with "tracks", add ComposerX "as well or better on key and tempo, on its valid half" and the brief-to-plan fidelity must_answer; update revised_text, status, note, argument_note, open_items per redteam-C01-R3R4 and review-round6 fixes_needed (contradicts)
- [X] T042 Merge the verified red-team works for R3 (Hallucination Snowball 2608.14588, Underspecification 2607.01953, BEAVER 2409.02038, Stechly 2402.08115, Mustango, Wang 2608.11899 as contrary; SCAP 2611.00685 as indirect support) with revision 3, merged_from "redteam-RP-138", source_url, cache_sha256, review_status "awaiting re-review" per FR-003/FR-004 (partial)
- [X] T043 Apply round-6 link fixes: Text2Score (p.7 ablation, ComposerX significance and valid-half, tempo-unit error, non-monotone ablation, W7161119968, inconsistent plans), MuseCoco (Table 12 p.16, in-distribution template set, 17 texts, label source, major/minor only), nl2spec (published CC BY Table 1 p.391, 33.3/47.2/58.3%, 86.1% interactive, hard set, baseline wording, W4384521943), NL2TL (Sec 1 p.2, 62/87/84%, consumer UI, decomposition, W4389519952), MusicConstraintBench verdict_proposed partial, ComposerX contrary entry per FR-003 (partial)
- [X] T044 Fix the R3 no_direct_search trail (62 examined, not 83), log the 5 failed HTTP attempts, the 3 OpenAlex reruns (429) and their Crossref fallback, and screen 2604.07321 and 2608.06287 per FR-007/FR-011 (partial)
- [X] T045 Rename `answer` to `answer_type` in the R3 redteam_response and add a/b/c/d answers for every redteam-C01-R3R4 R3 audit item, verdict and must_answer per FR-009 (partial)
- [X] T046 Weaken the R3 C06 edge to "C01 supplies one source of targets for C06 (non-inferential)" per review-round6 fixes_needed (partial)

## Phase 13: Convergence

- [X] T047 Apply review-round7 R3 wording: 86.1% is human correction of exposed sub-translations in nl2spec only (1.4 loops; at least 9 of 36 items ambiguous); scope "lossy" with Mustango (explicit control sentences read at 94.5%, audio) in revised_text and argument_note per FR-006 (partial)
- [X] T048 Replace "at the plan/format step"/"plan step introduced a tempo-unit error" with the authors' "formatting translation gap during generation" (vs Midi-LLM; 75 BPM per eighth written as 150 BPM per quarter, p.6) in the R3 Text2Score link, R3 contrary entry, R3-R6-03 and R3-R6-05 per FR-003 (contradicts)
- [X] T049 Fix the Stechly contrary (graph colouring sound verifier 34-38%; Blocksworld self-critique 40 to 55%) and log that the RP-138 R3R4 red team used keyless OpenAlex after a 429, so its OpenAlex IDs are unverified; retry them with the bearer key, else keep identities on DataCite/Crossref per FR-003/FR-007 (partial)

## Phase 14: Convergence

- [X] T050 Add "relative to Midi-LLM" to the R3 Text2Score contrary finding; reword the R3 argument_note and R3-R7-01 to "found at least 9 of 36 items ambiguous and shows exposed sub-translations resolving such cases" (printed p.392); write ComposerX "key and time signature" and Mustango's "trained chord and beat predictors" in R3 revised_text and argument_note per review-round8-C01 and FR-006 (contradicts)
- [X] T051 Clear review_status "awaiting re-review" on the R3 revision-3 entries reviewed in review-round7/round8-C01 and add R3-R8-* redteam_response items per FR-009 (partial)

## Phase 15: Convergence

- [X] T052 Write "key, time signature and tempo" in the bearing of the R3 ComposerX/Text2Score contrary entry (arxiv:2605.13431) per review-round8-C01 claim_wording and FR-006 (partial)
