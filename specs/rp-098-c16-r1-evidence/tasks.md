# Tasks: Evidence C16-R1 (RP-098)

**Input**: specs/rp-098-c16-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C16.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Every shell command sets `SPECIFY_FEATURE_DIRECTORY=specs/rp-098-c16-r1-evidence SPECIFY_FEATURE_NO_PERSIST=1`.

## Phase 1: Setup
- [X] T001 Create scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c16/ for extracted text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C16.json after "proceed" (review-fix commit f274dff4 or later) and save C16-R1's links (3 counted, 3 direct), contrary keys and argument_note as the pre-merge snapshot in the scratch dir

## Phase 3: User Story 1 - Scout candidate verified and merged or dropped (P1)
Goal: BEAT verified and merged into C16-R1.links, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Resolve identity of arxiv:2604.19532 via OpenAlex W7155158103 (bearer header from openalex_key, never printed) and the PMLR v306 record (qian26a); compare title, authors, year, venue with lit/candidates/scout-music/C16-R1.json; log each call to lit/search-log-C16.jsonl with notes starting "RP-098"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/pmlr2026-beat-tokenization.pdf and compare with `40f8d4d9eac45a3ea62278f4041b394c77ce23ba3fc1b4e6dde9e0c2c4689b7f` ; on mismatch re-fetch from the candidate's recorded open-access source_url (>= 3 s between fetches, 60 s on HTTP 429), re-hash and log both hashes, else drop (spec Edge Cases)
- [X] T005 [P] [US1] Extract text of docs/pdf/pmlr2026-beat-tokenization.pdf to the scratch dir and read Sec 4.3/Table 2 (pp. 5, 8), Table 4c (p. 9) and Table 5 (p. 30); check the JS-divergence figures (0.039 vs 0.55-0.68) and the REMI half-bar shift result; correct the finding if needed (quotes < 15 words)
- [X] T006 [US1] Duplicate check: work_key and arXiv ID against all C16-R1 links and contrary items in lit/C16.json
- [X] T007 [US1] If T003-T006 pass, append BEAT to C16-R1.links in lit/C16.json keeping every candidate field, setting "revision": 3, adding "merged_from": "scout-music", "music_domain": true and "verified" {identity, hash_match, locator_read, date}; directness "direct" (research.md R3)
- [X] T008 [US1] If any check fails, do not merge; record the reason (T011 row decision=exclude)
- [X] T009 [US1] Fill the audit trace row in specs/rp-098-c16-r1-evidence/research.md

## Phase 4: User Story 2 - Argument note follows from counted or merged links (P1)
Goal: C16-R1.argument_note, at most 4 sentences, names only counted links or the merged item.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Update C16-R1.argument_note in lit/C16.json per research.md R4: keep the reviewer's FIGARO wording ("removing the meta-information tokens, including time signature and density") and "all learned models"; add BEAT as pending re-review (learned representation, groove consistency = fidelity, not quality); keep the concession (grid over-regularises timing; syncopation measures approximate perception)

## Phase 5: User Story 3 - Verification queries and decisions logged (P2)
Independent test: quickstart.md step 5.
- [X] T011 [US3] Append one screening row for arxiv:2604.19532 to lit/screening-C16.csv (stage=full_text, decision include|exclude, reason, claim_reason=C16-R1)
- [X] T012 [US3] Confirm every T003 registry call has an RP-098 line in lit/search-log-C16.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-8 and fix any failure in the three lit files only
- [X] T014 Validate lit/C16.json parses and C16-R1 still has 3 counted links (3 direct); report "counted 3 + merged pending M", status "implemented, awaiting re-review"; report the ledger baseline difference (2/2 vs matrix 3/3) to the lead without editing the ledger

## Dependencies
T001 → T002 → T003..T006 (T004, T005 parallel with T003) → T007/T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 depends on US1's merge decision; US3 records US1's calls. MVP: US1.

## Phase 7: Convergence
- [X] T015 Relabel the BEAT entailment in lit/C16.json C16-R1 so that "the grid itself carries the groove-consistency effect" is marked as the curator's reading of the JSGC column (the authors attribute JSSC/FMD gains to the encoding), and state that the comparator REMI is itself meter-aware (Bar/Position) in the link limitations, per review-round3-C16 R1 link (partial)
- [X] T016 Revise C16-R1.argument_note: "identical 150M models (released AMT models aside)", REMI is meter-aware so BEAT shows the form of the grid matters, drop "(merged, pending re-review)", add that BEAT's two-sided metric showed no over-regularisation for its grid while Pop Music Transformer and Theme Transformer still do, per review-round3-C16 argument_notes C16-R1 (partial)
- [X] T017 Add lead_fix markers on edited C16-R1 fields and record round-3 counts (R1 4 counted, 4 direct) and the matrix update as lead-owned in specs/rp-098-c16-r1-evidence/research.md, per review-round3-C16 reasons C16-R1 (missing)
