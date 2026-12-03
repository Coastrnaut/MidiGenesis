# Tasks: Evidence C18-R1 (RP-106)

**Input**: specs/rp-106-c18-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C18.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c18/

## Phase 1: Setup
- [ ] T001 Create the scratch subdir sk-c18/r1/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [ ] T002 After "proceed", re-read lit/C18.json (review-fix pass f274dff4 and any later edits) and save a snapshot of reason C18-R1 (links: Kell and Tzanetakis, Flexer 2007, Mandel and Ellis, Nasrullah and Zhao; contrary: Kim et al. 2006; argument_note) to sk-c18/r1/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: Flexer and Schnitzer 2009 verified and merged into C18-R1.links, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [ ] T003 [P] [US1] Identity via OpenAlex W2170096380 (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed) and DOI resolution of 10.5281/zenodo.849592 and record 849593; compare title "Album and Artist Effects for Audio Similarity at the Scale of the Web", authors Flexer; Schnitzer, year 2009, venue SMC 2009 Porto with lit/candidates/scout-music/C18-R1.json; one line per call in lit/search-log-C18.jsonl with notes starting "RP-106"
- [ ] T004 [P] [US1] Recompute sha256 of docs/pdf/smc2009-flexer-album-artist-effects.pdf and compare with 3fb51fc5790cce02411a85c43336f8126418fba7fcd1c8590ae8492367294e22
- [ ] T005 [US1] Extract text with pdftotext into sk-c18/r1/ and read the locators Sec 1 (p1), Sec 3 (p2), Sec 4.1 Table 4 and Fig. 1 (p3): confirm 254,398 songs, 18,386 albums, same-album 27.9% and same-artist-other-album 35.8% nearest-neighbour figures, and the near-absent rhythm (fluctuation pattern) album effect; correct the finding if needed (<= 2 sentences, quotes < 15 words)
- [ ] T006 [US1] Duplicate check of the work_key, DOI and title against all C18-R1 links and contrary items in lit/C18.json (Flexer 2007 ismir:2007-341 is a different study, not a duplicate)
- [ ] T007 [US1] If T003-T006 pass, merge into C18-R1.links: keep every candidate field, set "revision": 3, "merged_from": "scout-music", "music_domain": true, "directness": "direct" (audio noted in limitations), add "verified" {identity, hash_match, locator_read, date}; no review verdict
- [ ] T008 [US1] If any of T003-T006 fails, do not merge; record the reason for T011

## Phase 4: User Story 2 - Argument note follows from counted and merged evidence (P1)
Goal: C18-R1.argument_note, at most 4 sentences, reviewed wording kept, production imprint and timbre-only scope conceded.
Independent test: quickstart.md step 4.
- [ ] T009 [US2] Compare the current C18-R1.argument_note with the round-2 comment in lit/review-round2-C15-C16-C18-C19.json (album-effect framing; training-composition caveat; Kim et al. hypothesis with one example); record the result in specs/rp-106-c18-r1-evidence/audit.md
- [ ] T010 [US2] Revise C18-R1.argument_note in lit/C18.json per research.md D5: keep the reviewed sentences, add Flexer and Schnitzer (album precision above artist precision at web scale, timbre only, same first author as Flexer 2007), keep "measurable, not caused by a shared palette" and the untested MIDI analogue; <= 4 sentences, names only C18-R1 items

## Phase 5: Logging (P1, part of FR-005)
- [ ] T011 [US1] Append one screening row to lit/screening-C18.csv: work_key doi:10.5281/zenodo.849592, stage=full_text, decision include|exclude, reason, claim_reason=C18-R1
- [ ] T012 [US1] Confirm every T003 registry call has a line in lit/search-log-C18.jsonl tagged "RP-106"

## Phase 6: Polish
- [ ] T013 Run quickstart.md steps 1-6 and fix any failure in the three lit files only
- [ ] T014 Validate lit/C18.json parses; C18-R1 still has its 4 counted links and 2 direct; report "counted 4 + merged pending M", status "implemented, awaiting re-review", and the ledger baseline (2/0) vs counted (4/2) discrepancy for the lead (no ledger edit)

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013 → T014.
US2 depends on US1's merge decision. Sibling features RP-107..RP-109 edit other reasons of lit/C18.json: run their
write steps sequentially, re-reading the file before each write.

## Parallel example
T003 (registry identity) and T004 (hash) touch different resources and can run together.

## Implementation strategy
MVP = US1 (verified merge); then the note (US2); logging and polish close the feature.
