# Tasks: Evidence C06-R4 (RP-061)

**Input**: Design documents from `specs/rp-061-c06-r4-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-060 finished writing `docs/lab/paper/evidence/literature/C06.json`.

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-061-c06-r4-evidence`,
`SPECIFY_FEATURE_NO_PERSIST=1`; Python `-I`; scratch `.../scratchpad/sk-c06/`.

## Phase 1: Setup

- [X] T001 Back up the three C06 lit files to `sk-c06/backup-rp061/` with sha256
- [X] T002 List existing C06-R4 `work_key`s (links and contrary) from `docs/lab/paper/evidence/literature/C06.json` into `sk-c06/rp061-existing.txt`

## Phase 2: Foundational

- [X] T003 Load the three records from `docs/lab/paper/evidence/literature/candidates/scout-hci/C06-R4.json` into `sk-c06/rp061-candidates.json` (links: arxiv:2407.00215, doi:10.1145/3613904.3642495; contrary: doi:10.1145/3654777.3676450); skip and log any already present

## Phase 3: User Story 1 - Candidates verified and merged (P1)

**Goal**: three candidates decided.
**Independent test**: quickstart steps 1-3.

- [X] T004 [P] [US1] Identity for arxiv:2407.00215 via OpenAlex into `sk-c06/rp061-verify.json`
- [X] T005 [P] [US1] Identity for doi:10.1145/3613904.3642495 and doi:10.1145/3654777.3676450 via Crossref (fill the missing year from the registry) into `sk-c06/rp061-verify.json`
- [X] T006 [US1] PDF in `docs/pdf/` with sha256 compare for all three; re-fetch once only from arXiv or an open-access ACM/author copy if missing; drop if no lawful copy; record in `sk-c06/rp061-verify.json`
- [X] T007 [US1] Read each locator yourself (McAleese Fig 1 p2, Sec 3 p8; Ferdowsi Sec 5.1 p4; Shankar Sec 1, 5.2.2, 7) and confirm findings; write each link's `entailment` naming the kind of check (separate trained critic; executed runtime values) and who judged, and Shankar's `bearing` scoped to LLM graders, in `sk-c06/rp061-verify.json`
- [X] T008 [US1] Merge verified links into C06-R4 `links` and Shankar et al. into `contrary` in `docs/lab/paper/evidence/literature/C06.json` (all scout fields, `"revision": 3`, `"merged_from": "scout-hci"`, `"directness": "indirect"`, `verification`, `"review_status": "awaiting re-review"`)
- [X] T009 [US1] Append one decision row per candidate to `docs/lab/paper/evidence/literature/screening-C06.csv` with `claim_reason` C06-R4

## Phase 4: User Story 2 - Argument note (P1)

**Independent test**: quickstart step 5.

- [X] T010 [US2] Rewrite C06-R4 `argument_note` in `docs/lab/paper/evidence/literature/C06.json` in at most 4 sentences per research D6, conceding Kamoi et al. (unrealistic oracles) and Shankar et al. (LLM graders need validation), noting MidiGenesis checks are deterministic yet need validity evidence (C13); merged support marked "pending re-review"

## Phase 5: User Story 3 - Directness settled (P2)

**Independent test**: quickstart step 4.

- [X] T011 [US3] Run >= 6 queries over >= 2 sources per research D5; append to `docs/lab/paper/evidence/literature/search-log-C06.jsonl` (tag `RP-061 no-direct`); screen hits into `lit/screening-C06.csv`. Superseded: direct music links merged (Ding 2026, Dai et al. 2026, both found by the RP-058 trail); the skip is logged with tag `RP-061 no-direct`
- [X] T012 [US3] Add `no_direct_search` to C06-R4 in `docs/lab/paper/evidence/literature/C06.json`. Superseded: not added because direct links exist (FR-007 applies only without one)

## Phase 6: Polish

- [X] T013 Validate `docs/lab/paper/evidence/literature/C06.json` parses; run `specs/rp-061-c06-r4-evidence/quickstart.md` checks
- [X] T014 During converge, record in `specs/rp-061-c06-r4-evidence/tasks.md` the Huang et al. round-1 "direct" flag and status "implemented, awaiting re-review"

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish (same file for T008, T010, T012).

## Parallel example

T004 and T005 together; T011 queries during T007 reading.

## Implementation strategy

MVP = US1; then note; then trail.

## Phase 7: Convergence

- [ ] T015 Lead re-review: confirm or reject the two non-scout direct links added under C06-R4 with `found_by` (Ding 2026 doi:10.31224/7995; Dai et al. 2026 arXiv 2607.11334, whose Self-Refine comparison is confounded with call count) and the three scout merges; status "implemented, awaiting re-review" per FR-007, FR-009 (unrequested)

## Phase 8: Convergence (round-3 review, `lit/review-round3-C06.json`)

- [X] T016 Relabel Stechly et al. (arxiv:2402.08115) and McAleese et al. to `direct` with lead_fix "directness per C04-C06 rule (round-3 review)"; add `music_domain` to every C06-R4 link per lead directness rule (contradicts)
- [X] T017 Add Valmeekam et al. (arxiv:2310.08118, Table 2: the LLM verifier was 61% accurate and accepted 38 of 45 invalid plans; the sound-verifier loop reached 88%) to C06-R4 `links` as a revision-3 candidate awaiting re-review (verify hash and Table 2 again) per review contrary_reviews C06-R1 and argument_notes C06-R4 (missing)
- [X] T018 Correct partial records: McAleese finding (teams more comprehensive than humans alone; similar bug counts to LLM critics with fewer hallucinations; untuned ChatGPT also beats contractors); Dai R4 limitations (CI touches 0; authors attribute it to 11.2 fewer events; about 128x calls; deterministic operator); Shankar contrary finding reworded as a motivating premise (Sec 1), with measured parts EvalGen alignment (Sec 5.2.2) and criteria drift among nine practitioners (Sec 7), per review links and contrary_reviews C06-R4 (partial)
- [X] T019 Rewrite C06-R4 `argument_note` (<= 4 sentences): support Huang, Stechly, Kamoi, Ding (narrow clause) and Valmeekam (pending); McAleese, Ferdowsi and Dai only as qualifiers; keep the C13 caveat, per review argument_notes C06-R4 (partial)

## Phase 9: Convergence (red team RP-143, `lit/redteam-C06.json` C06-R4)

- [X] T020 Verify (DataCite/Crossref identity, sha256, locator read) and merge EvalPlus (doi:10.52202/075280-0943), Stroebl et al. (arxiv:2411.17501), Patchwork (arxiv:2607.08981), ImpossibleBench (arxiv:2510.20270) and Pan et al. (arxiv:2407.04549) into C06-R4 `contrary` with `merged_from` "redteam-RP-143", revision 3, awaiting re-review per redteam R4 missed_contrary (missing)
- [X] T021 Remove "or a stronger model" from C06-R4 `revised_text` (Valmeekam: LLM verifier accepted 38 of 45 invalid plans; Pan) and narrow to sound checks the reviser cannot see or edit, with a wording_log entry per redteam R4 overstated_links/proposed_wording (contradicts)
- [X] T022 Scope McAleese et al. to inserted bugs, not regressions, and record that Ding's 639 of 3,241 also shows any check misses what it does not specify per redteam R4 overstated_links (partial)
- [X] T023 Rewrite the C06-R4 argument_note (<= 4 sentences, names Kamoi or Shankar) and add `redteam_response` answering every R4 audit item, verdict, must_answer (coverage and false-positive rate of MidiGenesis checks) and base rate (8:3 vs 29 opposes) per redteam R4 verdict/must_answer (missing)
- [X] T024 Keep Valmeekam Table 2 (arxiv:2310.08118 under C06-R4) marked "awaiting re-review"; log merges in `screening-C06.csv` and `search-log-C06.jsonl` per FR-010 (partial)

## Phase 10: Convergence (round-4 review, `lit/review-round4-C06.json` C06-R4)

- [X] T025 Mark Valmeekam (arxiv:2310.08118) under C06-R4 partial, not separately counted (earlier preprint of Stechly's Blocksworld arm: same group, same GPT-4 loop), and qualify "38 of 45" with Stechly Table 2 (64 of 345 invalid plans accepted, 18.55%) in its finding, entailment and redteam_note, per review links C06-R4 arxiv:2310.08118 (contradicts)
- [X] T026 Add ImpossibleBench Sec 5.2 (hiding tests cut cheating success to near zero at some cost in benchmark performance; read-only access a middle ground) as a direct C06-R4 link supporting "cannot see or edit", with source_url https://arxiv.org/pdf/2510.20270 (downloaded bytes match sha256 93803f18...), merged_from "review-round4", revision 3, review_status "awaiting re-review"; reword the contrary entry (76% is Oneoff-SWEbench, 2.9% Oneoff-LiveCodeBench; newer Claude models the stated exception), per review contrary_reviews C06-R4 ImpossibleBench and argument_notes C06-R4 (missing)
- [X] T027 Correct ImpossibleBench and Stroebl year/venue under C06-R4 per DataCite (2025 arXiv preprint, cached v1 "Preprint. Under review."; Stroebl 2024 arXiv, v3 2026) instead of "ICLR 2026", add Stroebl source_url and note its EvalPlus ground truth (not independent of EvalPlus), per review consistency_notes (contradicts)
- [X] T028 Reword the Pan (arxiv:2407.04549) bearing: "an in-loop LLM judge sharing the author's model was reward-hacked"; no stronger-judge arm; drop "even a stronger one"; and reword R4 revised_text/note so "LLM judges are not sound checks" rests on soundness by construction plus Pan, not on Valmeekam 38/45 (wording_log), per review contrary_reviews C06-R4 Pan and redteam_response_review C06-R4 (contradicts)
- [X] T029 Replace "regressions" with "structural defects" in the Patchwork (arxiv:2607.08981) C06-R4 bearing and add the denominators (65 of 67 findings invisible to the baselines; 42 of 336 generations), per review contrary_reviews C06-R4 Patchwork (partial)
- [X] T030 Rewrite C06-R4 `argument_note` and `note` (Valmeekam counted once with Stechly and qualified; ImpossibleBench Sec 5.2 supports the inaccessibility condition; Pan same-model judge; no pending tags on reviewed items) and add round-4 `redteam_response` entries, including the weak premise of the "stronger model" removal, per review argument_notes C06-R4 and redteam_response_review C06-R4 (partial)
- [X] T031 Log the round-4 decision and the ImpossibleBench source URL check in `search-log-C06.jsonl` and `screening-C06.csv` (ImpossibleBench Sec 5.2 as an R4 link), per FR-005 (missing)

## Phase 11: Convergence (round-5 review, `lit/review-round5-C06.json` C06-R4)

- [X] T032 Drop '(pending re-review)' after ImpossibleBench in C06-R4 `argument_note`, set `note` to '(re-reviewed in round 5, counted)' and the ImpossibleBench (arxiv:2510.20270) link `review_status` to 're-reviewed (round 5)', keeping source_url, access, cache_sha256 and verdict, per review W7, fixes_needed 3 (contradicts)
- [X] T033 Reword the X6 statement in the C06-R4 must_answer `redteam_response` (5 of 6 pitch metrics fell under shuffle; interval entropy rose; accent alignment not velocity-invariant, 11 of 24 within 0.05; interval.gap_fill not measurable) per experiments.md X6 and review W10 (contradicts)
- [X] T034 Add `id` (RT4-NN) and `answer_type` to every C06-R4 `redteam_response` item and add round-5 items for ImpossibleBench and X6, per review W11, fixes_needed 5 (missing)
