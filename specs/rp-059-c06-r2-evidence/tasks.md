# Tasks: Evidence C06-R2 (RP-059)

**Input**: Design documents from `specs/rp-059-c06-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-058 finished writing `docs/lab/paper/evidence/literature/C06.json`
(single writer, order RP-058 → RP-059 → RP-060 → RP-061).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-059-c06-r2-evidence`,
`SPECIFY_FEATURE_NO_PERSIST=1`; Python `-I`; scratch `.../scratchpad/sk-c06/`.

## Phase 1: Setup

- [X] T001 Back up `docs/lab/paper/evidence/literature/C06.json`, `lit/search-log-C06.jsonl`, `lit/screening-C06.csv` to `sk-c06/backup-rp059/` with sha256
- [X] T002 List existing C06-R2 `work_key`s from `docs/lab/paper/evidence/literature/C06.json` into `sk-c06/rp059-existing.txt`

## Phase 2: Foundational

- [X] T003 Collect the seven candidate records for C06-R2 from `lit/candidates/scout-hci/C06-R2.json`, `lit/candidates/scout-llm/C06-R2.json` and the `target_reason` C06-R2 item of `lit/candidates/scout-contra/C06.json`; dedupe to six works (Snell et al. twice) in `sk-c06/rp059-candidates.json`; skip and log any already present

## Phase 3: User Story 1 - Scout candidates verified and merged (P1)

**Goal**: each of six works merged once, or excluded (failed or redundant) with a logged reason.
**Independent test**: quickstart steps 2-4.

- [X] T004 [P] [US1] Identity for arxiv:2607.24873 (MusiChat) and arxiv:2604.17338 (PDB) via OpenAlex; for MusiChat also record authors, affiliations and code links and exclude it if it is MidiGenesis or derived from this repository; write `sk-c06/rp059-verify.json`
- [X] T005 [P] [US1] Identity for doi:10.1145/3313831.3376739 (Louie et al.), doi:10.18653/v1/2023.acl-long.910 (RARR) and arxiv:2408.03314 (Snell et al.) via Crossref/OpenAlex into `sk-c06/rp059-verify.json`
- [X] T006 [P] [US1] Resolve doi:10.18653/2026.emnlp-main.2092 via Crossref; on failure search the title in OpenAlex and the ACL Anthology, record the resolving identifier (scout's kept as `scout_work_key`) or drop, in `sk-c06/rp059-verify.json`
- [X] T007 [US1] For each of the six works, find the PDF in `docs/pdf/`, recompute sha256 against `cache_sha256`; if missing, fetch lawfully once (arXiv direct with >= 3 s spacing; ACM or ACL open-access copy only) into `docs/pdf/`; record in `sk-c06/rp059-verify.json`
- [X] T008 [US1] Read each locator yourself (MusiChat Sec 3.3, Fig 6, Table 1; Louie p7 "Building Up, Bit-by-Bit"; minimal edits Sec 3, Table 2; PDB Sec 5.2-5.3, Fig 6-7, Table 1; RARR Sec 2.2, 5.3, Table 1; Snell Sec 6.1, Fig 6) and confirm or correct findings (<= 2 sentences, quotes < 15 words); decide directness by the umbrella rule (music + measured or coded result for direct) in `sk-c06/rp059-verify.json`
- [X] T009 [US1] Decide merge vs "excluded: redundant" per research D5 (direct, or a method not already present) and record in `sk-c06/rp059-verify.json`
- [X] T010 [US1] Merge passing works into C06-R2 `links` in `docs/lab/paper/evidence/literature/C06.json`: all scout fields kept, `"revision": 3`, `"merged_from"` (Snell: `["scout-llm","scout-contra"]`, contrary bearing copied into `counterevidence`), verified `directness` with `scout_directness` if different, `halves` (`"damage"`, `"confined"` or `"both"`), `verification`, `"review_status": "awaiting re-review"`
- [X] T011 [US1] Append one decision row per work to `docs/lab/paper/evidence/literature/screening-C06.csv` with `claim_reason` C06-R2

## Phase 4: User Story 2 - Argument note (P1)

**Independent test**: quickstart step 5.

- [X] T012 [US2] Rewrite C06-R2 `argument_note` in `docs/lab/paper/evidence/literature/C06.json` in at most 4 sentences per research D8: damage from unrestricted revision, fewer losses with confined edits, concession (confinement needs a correct location; iterative regeneration can still raise pass rates), MidiGenesis locations come from deterministic checks; mark merged support "pending re-review"

## Phase 5: User Story 3 - Directness settled (P1)

**Independent test**: quickstart step 1.

- [X] T013 [US3] If no merged link is direct: run >= 6 queries over >= 2 sources per research D7, append to `docs/lab/paper/evidence/literature/search-log-C06.jsonl` (tag `RP-059 no-direct`), screen hits into `lit/screening-C06.csv`, and add `no_direct_search` to C06-R2 in `lit/C06.json`; if a direct link was merged, log the decision to skip the trail in `lit/search-log-C06.jsonl` notes instead

## Phase 6: Polish

- [X] T014 Validate `docs/lab/paper/evidence/literature/C06.json` parses and run `specs/rp-059-c06-r2-evidence/quickstart.md` checks
- [X] T015 Record status "implemented, awaiting re-review" and any flags for the lead (relabelled scout directness; identifier corrections) during converge in `specs/rp-059-c06-r2-evidence/tasks.md`

## Dependencies

Setup → Foundational → US1 (T004-T006 parallel; T007-T011 sequential) → US2 → US3 → Polish. US3's decision depends on
US1's directness result.

## Parallel example

T004, T005, T006 identity lookups together (separate registry calls, one scratch file written at the end).

## Implementation strategy

MVP = US1 with at least one verified new method; then the note; then directness closure. A failed check is a drop, not
a guess.

## Phase 7: Convergence

- [ ] T016 Lead re-review: confirm or reject the non-scout Ding 2026 link (doi:10.31224/7995, `found_by` the RP-058 search) under C06-R2, and check the relabelled directness (minimal edits, PDB: scout direct, verified indirect) and the removed RARR "10-20% of text" clause; status "implemented, awaiting re-review" per FR-001, FR-010 (unrequested)
- [ ] T017 Note for the record that the `sk-c06/backup-rp059/` copy was taken after the merge; the pre-merge state is `sk-c06/backup-rp058/` plus the RP-058 edits, per T001 (partial)

## Phase 8: Convergence (round-3 review, `lit/review-round3-C06.json`)

- [X] T018 Relabel C06-R2 directness with lead_fix "directness per C04-C06 rule (round-3 review)": Huang, Tyen, Snell, minimal edits (Zhu), PDB, RARR to `direct`; Liu ICST (doi:10.1109/icst.2019.00020) to `indirect`; add `music_domain` to every C06-R2 link, per lead directness rule (contradicts)
- [X] T019 Reinstate the C06-R2 directness trail: no counted music link remains (MusiChat, Cococo, Ding partial); run >= 6 queries over >= 2 sources (read BeatEdit first if open access), log with tag `RP-059 no-direct`, screen hits, and add a one-line `no_direct_search` per review no_direct_search_review C06-R2 (missing)
- [X] T020 Correct partial records: MusiChat limitations (Fig 6B reports a Wilcoxon test, p = 6.1e-05; feature edits, not error repair; preservation by design); Cococo finding (users "sculpted" full output with the Infill Mask; no claim of changing one part without disturbing the rest); Ding R2 counterevidence (regression totals confounded by trajectory length; feedback content, not edit scope, manipulated) per review links C06-R2 (partial)
- [X] T021 Correct countable records: restore the RARR Sec 5.3 clause (up to 13% absolute attribution gain while changing only 10-20% of the text); PDB finding scope (>76% unit tests and <45% precision are GPT-5.1-Codex and DeepSeek-V3.2-Thinking; Claude Sonnet 4.5 and Gemini 2.5 Pro exceed 71% precision); Snell finding ("naive approach", train/test distribution shift) per review links C06-R2 (partial)
- [X] T022 Adopt the reviewer's C06-R2 `revised_text` ("changes or damages ... correctly identified location ...") and log it in `wording_log` per review claim_wording r2_revised_text (partial)
- [X] T023 Rewrite C06-R2 `argument_note` (<= 4 sentences): add Liu; Snell's distribution shift; PDB "unnecessary edits"; no counted music study supports R2; "when the check localizes the fault" per review argument_notes C06-R2 (partial)

## Phase 9: Convergence (red team RP-143, `lit/redteam-C06.json` C06-R2)

- [X] T024 Verify (DataCite identity, sha256, Sec 5.3 p. 9 read) and merge The Patchwork Problem (arxiv:2607.08981) into C06-R2 `contrary` with `merged_from` "redteam-RP-143", `revision` 3, "awaiting re-review" per redteam R2 missed_contrary/must_answer (missing)
- [X] T025 Verify (DataCite, sha256, Abstract and p. 8 read) and merge Fernandes et al. 2026 (arxiv:2609.34994, prompted scoped ABC edits admitted 29.37%) into C06-R2 `contrary` (music_domain true, direct) and correct the R2 `note`/`no_direct_search` that no music study exists per redteam R2 missed_contrary/directness_disputes (missing)
- [X] T026 Qualify Tyen et al. and Liu et al. links as oracle-location arms (Tyen locates at best 52.87%) per redteam R2 cherry_picking (partial)
- [X] T027 Mark MusiChat preservation as by design and Snell's 38% flips as distribution-shift-attributed in their R2 entries per redteam R2 overstated_links (partial)
- [X] T028 Record ControlScope (W7214774476) as screened, not verified (OpenAlex budget exhausted, no Crossref/DataCite identity found) in `screening-C06.csv` and the redteam_response per redteam R2 missed_contrary (partial) [implemented: identity found via Crossref/DataCite as arXiv 2609.34313, so verified and merged instead]
- [X] T029 Narrow C06-R2 `revised_text` (wording_log), rewrite the argument_note (<= 4 sentences) and add `redteam_response` answering every R2 audit item, verdict, must_answer and base rate (10:1) per redteam R2 verdict/proposed_wording (missing)
- [X] T030 Keep BeatEdit (doi:10.1145/3767308.3835589) marked "awaiting re-review" and log the merges in `search-log-C06.jsonl` per FR-010 (partial)

## Phase 10: Convergence

- [X] T031 Set `halves` on the three red-team contrary merges under C06-R2 (Patchwork "confined", Fernandes "confined", ControlScope "both") per data-model `halves` / quickstart step 3 (partial)

## Phase 11: Convergence (round-4 review, `lit/review-round4-C06.json` C06-R2)

- [X] T032 Correct the Fernandes et al. (arxiv:2609.34994) C06-R2 contrary finding, entailment, bearing, directness_note and limitations: 29.37% is checker admission (514 of 1,750 base-model attempts reached an operation checker; 1,234 had extractable ABC); conditional compliance among admitted turns was 0.7205, so about 21% passed; most base-model failures were malformed output, not preservation failures; add the fine-tuned diagnostics (melody bars preserved 4,639/4,644; non-target bars 8,886/9,043), per review contrary_reviews C06-R2 Fernandes (contradicts)
- [X] T033 Replace the Fernandes clause in C06-R2 `revised_text` with the review's r2_revised_text_fix wording (wording_log entry citing review round 4), and state that the re-check clause holds by design for checked properties only and that no counted study tests it, per review claim_wording r2_revised_text_fix and argument_notes C06-R2 (contradicts)
- [X] T034 Fix the Fernandes wording in C06-R2 `note`, `argument_note`, `no_direct_search` and `redteam_response` (admission, not pass; "passed the checker" was an inherited error), and mark Patchwork and ControlScope indirect for R2 in the note, per review redteam_response_review C06-R2 and no_direct_search_review C06-R2 (contradicts)
- [X] T035 Set Patchwork (arxiv:2607.08981) and ControlScope (arxiv:2609.34313) C06-R2 contrary `directness` to indirect with directness_notes (Patchwork: single generations of new code, tests neither locality nor re-check, 97% relative to the authors' own detector, 42 of 336 generations failed, 20/20 manual checks cover four categories; ControlScope: outcome is task completion with nested permissions, bears on general success not preservation), per review contrary_reviews C06-R2 (contradicts)
- [X] T036 Mark Snell (arxiv:2408.03314) C06-R2 link verdict partial (not counted) and correct the redteam_response that said it was already downgraded while the round-3 review still counted it, per review links C06-R2 arxiv:2408.03314 and redteam_response_review C06-R2 (partial)
- [X] T037 Correct the BeatEdit (doi:10.1145/3767308.3835589) C06-R2 finding: .394 is AR-Detect (LLaMA 162M with SeqTag's detector supplying positions), prompt-only AR at most 0.15; mark partial, indirect, not counted, per review links C06-R2 BeatEdit (contradicts)
- [X] T038 Log the DataCite identity lookups for Fernandes (10.48550/arxiv.2609.34994) and BeatEdit (10.48550/arxiv.2607.11124, IsVersionOf 10.1145/3767308.3835589) in `search-log-C06.jsonl`, per review no_direct_search_review C06-R2 (missing)

## Phase 12: Convergence (round-5 review, `lit/review-round5-C06.json` C06-R2)

- [X] T039 Reword the BeatEdit (doi:10.1145/3767308.3835589) C06-R2 `finding` and the BeatEdit `redteam_response` item: 'prompt-only AR at most .15' -> 'AR-Prompt and AR-Teacher (no positional guidance) at most .152' (wording_log), per review W12 (partial)
- [X] T040 Add to C06-R2 `argument_note`, within its 4 sentences, that the shipped reviser keeps notes outside its window and rejects candidates regressing a guarded metric beyond tolerance (revision_specialist.cpp:175-189, 252-269 at origin/main ef73eb90), a design property over the critic's metrics, not evidence, per review argument_notes C06-R2 and code_alignment, FR-006 (partial)
- [X] T041 Add `id` (RT2-NN) and `answer_type` to every C06-R2 `redteam_response` item and add round-5 items for BeatEdit and the code-alignment addition, per review W11, fixes_needed 5 (missing)
