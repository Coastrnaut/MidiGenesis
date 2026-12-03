# Tasks: Evidence C01-R4 (RP-041)

**Input**: specs/rp-041-c01-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-040 (serialized writes to lit/C01.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).

## Phase 1: Setup
- [X] T001 Use scratch dir C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c01/ for extracted text and registry responses

## Phase 2: Foundational
- [X] T002 Re-read lit/C01.json and snapshot C01-R4's four links (DeepBach, AMT, MMM, SketchNet) with work_key, DOI and arXiv IDs to the scratch dir

## Phase 3: User Story 1 - Edit locality rests on more than one music study (P1)
Goal: Composer's Assistant and MusIAC each verified and merged as direct, or dropped with a logged reason.
Independent test: quickstart.md steps 1-2.

Composer's Assistant (lit/candidates/scout-music/C01-R4.json, item 1):
- [X] T003 [P] [US1] Identity: OpenAlex W4318752072 by DOI 10.5281/zenodo.10265291 and by arXiv 2301.12525 (bearer header, never printed), plus doi.org resolution of the Zenodo record; compare title, author (Malandro), year 2023, venue ISMIR 2023; log calls to lit/search-log-C01.jsonl tagged "RP-041"
- [X] T004 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2301.12525.pdf; must equal the candidate's `cache_sha256`
- [X] T005 [P] [US1] Read Sec 1 (p.1), Sec 6 / Table 1 (pp.5-6) and Sec 7 / Table 2 (p.6) in extracted text; confirm selected track-measures are regenerated with the rest as context, 16 of 18 objective comparisons vs MMM, 25-listener test, expert comment on direction; note which arXiv version was read

MusIAC (item 2):
- [X] T006 [P] [US1] Identity: Crossref for doi:10.1007/978-3-031-03789-4_22 and OpenAlex W4225570023 / arXiv 2202.05528; compare title, authors (Guo; Simpson; Kiefer; Magnusson; Herremans), year 2022, venue EvoMUSART 2022 (LNCS); log calls tagged "RP-041"
- [X] T007 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2202.05528.pdf; must equal the candidate's `cache_sha256`
- [X] T008 [P] [US1] Read Sec 3 / Fig 1 (p.4), Sec 5.1 / Table 2 (pp.10-11), Sec 5.2 / Figs 6-7 (pp.11-13); confirm masked track or bar regeneration with surrounding context and the 7-metric comparison over 1000 songs

Merge:
- [X] T009 [US1] Duplicate check against C01-R4.links (work_key, DOI, arXiv); for each candidate passing its three checks, append to C01-R4.links in lit/C01.json with every candidate field, "revision": 3, "merged_from": "scout-music", "verified" {identity, hash_match, locator_read, date}, `directness` "direct" per research.md D3, and limitations naming the version read ("arXiv version read; LNCS version not read" for MusIAC, `version: preprint` kept)
- [X] T010 [US1] For a failing candidate, do not merge; reason goes to its screening row (T012) (not needed: both candidates passed)

## Phase 4: User Story 2 - Note keeps the concession (P1)
Independent test: quickstart.md step 3.
- [X] T011 [US2] Rewrite C01-R4.argument_note in lit/C01.json per research.md D4 (<= 4 sentences): DeepBach/AMT/MMM establish the mechanism; SketchNet plus each merged candidate test it on symbolic music; joint entailment; concede preservation by construction (unmeasured) and infills below originals (SketchNet ratings, Composer's Assistant expert comment if merged)

## Phase 5: User Story 3 - Searches and decisions logged (P2)
Independent test: quickstart.md step 4.
- [X] T012 [US3] Append one screening row per candidate (2301.12525, 2202.05528) to lit/screening-C01.csv (stage=full_text, decision, reason, claim_reason=C01-R4)
- [X] T013 [US3] Ensure every T003/T006 call has a line in lit/search-log-C01.jsonl

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-5; fix failures in the three lit files only
- [X] T015 Validate lit/C01.json parses; report C01-R4 counts (up to 6 links, up to 3 direct); status "implemented, awaiting re-review"

## Dependencies
T001 → T002 → {T003, T004, T005} and {T006, T007, T008} [P] → T009 → T010 → T011 → T012 → T013 → T014 → T015. Starts after RP-040.

## Parallel opportunities
The two candidates' verification chains (T003-T005, T006-T008) are independent.

## Implementation strategy
MVP = US1 merge decisions; then US2 note, US3 logs, polish. Writes only to the three lit files; no git writes.
