# Tasks: Evidence C01-R2 (RP-039)

**Input**: specs/rp-039-c01-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-038 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ (create if missing) for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R2's links (3, 1 direct) and contrary keys (ChatMusician, MuPT, Tam et al.) to the scratch dir

## Phase 3: User Story 1 - Cost of typed constraints on the record (P1)
Goal: Grammar-Aligned Decoding verified and merged as contrary, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Resolve identity of doi:10.52202/079017-0774 via Crossref and arXiv 2405.21047 via OpenAlex (bearer header, never printed); compare title, authors (Park; Wang; Berg-Kirkpatrick; Polikarpova; D'Antoni), year 2024, venue NeurIPS with lit/candidates/scout-contra/C01.json; log each call to lit/search-log-C01.jsonl with notes tagged "RP-039"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2405.21047.pdf; must equal the candidate's `cache_sha256` in lit/candidates/scout-contra/C01.json
- [X] T005 [P] [US1] Extract text to the scratch dir and read Abstract, Sec 1 and Sec 4 (Figs 5-7); confirm tasks are SyGuS and constituency parsing, `directness` "indirect", and correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check against C01-R2.contrary only (ChatMusician may stay in both lists)
- [X] T007 [US1] If T003-T006 pass, append the item to C01-R2.contrary in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-contra", "verified" {identity, hash_match, locator_read, date}, and the OpenAlex ID from T003
- [X] T008 [US1] If any check fails, do not merge; the reason goes to the T010 screening row (decision=exclude) (not needed: all checks passed)

## Phase 4: User Story 2 - Note follows only from counted evidence (P1)
Independent test: quickstart.md step 3.
- [X] T009 [US2] Rewrite C01-R2.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): ChatMusician malformed output; Synchromesh/PICARD prevention in code/SQL; strongest counterevidence ChatMusician fine-tuned 99.6% parseable (and MuPT representation fix); cost side Tam et al. + Grammar-Aligned Decoding, with MidiGenesis's post-generation validation labelled "design property of this system" and the retry cost conceded; no claim that typed output improves musical quality (drop the design clause first if 4 sentences cannot hold it)

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T010 [US3] Append one screening row for 2405.21047 to lit/screening-C01.csv (stage=full_text, decision, reason, claim_reason=C01-R2)
- [X] T011 [US3] Ensure every T003 call has a line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T012 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T013 Validate lit/C01.json parses; C01-R2 still 3 counted / 1 direct; status for the lead "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 [P] → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013. Starts after RP-038 T013.

## Parallel opportunities
T003-T005 (registry, hash, reading) are independent.

## Implementation strategy
MVP = US1 merge decision; then US2 note; then US3 logs; polish. Writes only to the three lit files; no git writes.

## Phase 7: Convergence
Source: lit/review-round3-C01.json (independent re-review, round 3) and the lead's round-3 decisions (2026-12-03).
- [X] T014 Narrow the design rebuttal in Grammar-Aligned Decoding's `bearing`/`entailment` and in C01-R2.argument_note: validating after generation avoids token-masking distortion; only blind reject-and-resample keeps the model's distribution (at the cost of retries), while repair or error-feedback re-prompting also shifts it per review contrary_reviews C01-R2 and argument_notes C01-R2 (contradicts)
- [X] T015 Add `music_domain` to every C01-R2 link and contrary entry (ChatMusician true, Synchromesh false, PICARD false, MuPT true, Tam et al. false, GAD false) per lead decision (missing)
- [X] T016 Drop "awaiting re-review" from C01-R2.argument_note and mark GAD's `change` as reviewed in round 3 per review argument_notes C01-R2 (partial)
- [X] T017 Log the round-3 fixes (no new queries) as one search-log line tagged "RP-039 round3"; validate C01.json; R2 stays 3/1 per FR-007 (partial)

## Phase 8: Convergence

- [X] T018 Merge the twelve-tone harness (arXiv 2607.11334, W7168327706) into C01-R2 `contrary` (checks raise validity 13.3% to 48.1%, 51.9% abstain, legal output can be degenerate), revision 3, merged_from "redteam-RP-138", after identity/sha256/locator checks per FR-003 and redteam R2 missed_contrary (missing)
- [X] T019 Merge DCCD (arXiv 2603.03305, W7133891395) into C01-R2 `contrary` (cost of hard structural constraints; drafting first +24 points) with revision 3 and merged_from "redteam-RP-138" per redteam R2 missed_contrary (missing)
- [X] T020 Merge arXiv 2609.34994 (W7214754139) into C01-R2 `links` as music-direct premise support (base general LLM ABC admissible in 29.37% of states) and LilyBench (2606.08722, handed over by RP-038 T023) into `contrary` (validity 97-100% by demos without a typed layer), both revision 3, merged_from "redteam-RP-138" per redteam R2 missed_contrary (missing)
- [X] T021 Replace "removes whole classes of such errors" with "detects" in C01-R2.revised_text and argument_note; state post-hoc validation vs decoding-time constraints in the reason text per redteam R2 overstated_links, must_answer and lead rule 3 (contradicts)
- [X] T022 Make GPT-4's 94.6% parseable (about 5% malformed) the operative baseline in revised_text and argument_note, GPT-3.5 65.4% secondary per redteam R2 cherry_picking and lead rule 3 (partial)
- [X] T023 Mark Synchromesh and PICARD `directness` indirect, as decoding-time constraint methods on code/SQL, in their entries per redteam R2 directness_disputes and lead rule 3 (partial)
- [X] T024 Answer the twelve-tone finding (rule-valid output can be musically degenerate) in C01-R2.argument_note per redteam R2 must_answer (missing)
- [X] T025 Add `redteam_response` to C01-R2 mapping each R2 finding to answer a/b/c/d per lead rule 1 (missing)
- [X] T026 Log identity lookups as search-log lines tagged "RP-039 redteam", add screening rows, validate C01.json and recount R2 links/direct per FR-007 (missing)

## Phase 9: Convergence

- [X] T027 Add to the 2609.34994 R2 link that 516 of 1,750 base attempts had no extractable ABC and 720 more were extracted but not admitted, and that the task is multi-turn editing; add the fine-tuned 99.37% beside ChatMusician 99.6% in the concession per review-round4 links C01-R2 (partial)
- [X] T028 Add to the R2 argument_note that Llama-3.1-70B writes parseable ABC on 0.970 of MusicConstraintBench Mixed items yet satisfies all constraints on about 0.38 (validity is not adherence) per review-round4 argument_notes C01-R2 (partial)
- [X] T029 Update contrary bearings: twelve-tone harness is itself a planned pipeline (cuts in C01's favour); DCCD's remedy decouples planning from enforcement; LilyBench is validity without a typed plan, not without a checker (FMD worsens) per review-round4 contrary_reviews C01-R2 (partial)
- [X] T030 Fix the 2609.34994 author strings from DataCite (André Ricardo Ducca Fernandes; Hélio Côrtes Vieira Lopes) and log "RP-039 round4" per review-round4 displaced_reasons_review and FR-007 (partial)

## Phase 10: Convergence

- [X] T031 Replace "admissible in only 29.37% of states" with "of attempts" (seven states, 1,750 attempts) wherever it appears in lit/C01.json (displaced_reasons) per review-round5 links C01-R2 (contradicts)
- [X] T032 State in C01-R2 revised_text that the 8B model's output fails to reach the checker in about 70% of attempts (516 of 1,750 had no extractable ABC; 720 more malformed) per review-round5 claim_wording proposals R2 (partial)
- [X] T033 Remove the "resembles plan-then-compile" clause from the DCCD contrary entailment/bearing (DCCD drafts free text, then enforces the format) and record the round-5 R2 response and log line "RP-039 round5" per review-round5 contrary_reviews C01-R2 and FR-007 (partial)

## Phase 11: Convergence

- [X] T034 Rename `answer` to `answer_type` in the C01-R2 redteam_response items (codes a/b/c/d) per review-round6-C01 and FR-009 (partial)
