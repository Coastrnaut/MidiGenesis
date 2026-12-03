# Tasks: Evidence C04-R3 (RP-052)

**Input**: specs/rp-052-c04-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-051's writes (same file).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/r3/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c04/r3/ (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C04.json and snapshot C04-R3 (links Olausson/Du/Stechly, contrary Huang/Smit/Wang, argument_note) to sk-c04/r3/pre.json

## Phase 3: User Story 1 - Candidates verified and sorted by bearing (P2)
Goal: 3 candidates verified and merged as indirect links stating the clause and method they add, or dropped.
Independent test: quickstart.md steps 1-2.
- [X] T003 [P] [US1] Identity via OpenAlex (bearer header, key never printed) for arXiv 2407.00215 (LLM Critics Help Catch LLM Bugs) and 2206.05802 (Self-critiquing models), checking for published versions; via Crossref (User-Agent `MidiGenesis-research/0.1`) for doi:10.1145/3654777.3676450 (Who Validates the Validators?, UIST 2024) with arXiv 2404.12272 as the read copy; compare with lit/candidates/scout-hci/C04-R3.json; log each call in lit/search-log-C04.jsonl tagged "RP-052"
- [X] T004 [P] [US1] Recompute sha256: docs/pdf/arxiv-2407.00215.pdf = dc44559c2d7c01c6500541c9909aaa28d2cea549d91b1be105b141e1464b258c; docs/pdf/arxiv-2206.05802.pdf = 8c63b209f0e1b4c7f5b53ef652b7112dec4a80d9423bd417261d789155dac64d; docs/pdf/arxiv-2404.12272.pdf = 878149396d6ff3e025295192dda661d09894284d6790a4775de70eddad963f05
- [X] T005 [US1] Extract text with pdftotext to sk-c04/r3/ and read locators: CriticGPT Sec 1 Fig 1, Sec 3.4; Self-critiquing Sec 1 Fig 1, Sec 3.4, Sec 5; EvalGen Sec 1, Sec 5.2.2, Sec 7. Note whether critic and generator are the same model. Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T006 [US1] Duplicate check against all C04-R3 links and contrary items in lit/C04.json
- [X] T007 [US1] Merge the verified works into C04-R3.links: keep every field, "directness": "indirect" (set for EvalGen, whose scout value is blank), "revision": 3, "merged_from": "scout-hci", "verified" {identity, hash_match, locator_read, date}; `entailment` says which clause it supports and `limitations` says the critic is read by a human (CriticGPT, Self-critiquing) or that evaluators were unaligned (EvalGen), and the method it adds
- [X] T008 [US1] If T005 shows a same-model critic helping without independent information, add it to C04-R3.contrary instead, with its bearing
- [X] T009 [US1] For any candidate failing T003-T006, do not merge; record the reason for T011

## Phase 4: User Story 2 - Argument note stays accurate (P2)
Independent test: quickstart.md step 3.
- [X] T010 [US2] Revise C04-R3.argument_note in lit/C04.json (<= 4 sentences, per research.md D4): keep Olausson/Stechly/Du entailment and the Huang/Smit/Wang concession; add the merged critics only if the 4-sentence limit holds; keep "no music critic study was found"

## Phase 5: Logging
- [X] T011 [US1] Append one screening row per candidate (3) to lit/screening-C04.csv (claim_reason=C04-R3)
- [X] T012 [US1] Confirm every T003 registry call has a line in lit/search-log-C04.jsonl

## Phase 6: Polish
- [X] T013 Run quickstart.md steps 1-5 and fix failures in the three lit files only
- [X] T014 Validate lit/C04.json parses; C04-R3 keeps 3 counted links and 1 direct; status: "implemented, awaiting re-review"; report the Olausson directness mismatch (code, labelled direct) to the lead

## Dependencies
T001 → T002 → T003, T004 (parallel) → T005 → T006 → T007/T008/T009 → T010 → T011 → T012 → T013 → T014.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2).

## Phase 7: Convergence

- [X] T015 Correct EvalGen (doi:10.1145/3654777.3676450) in lit/C04.json: finding = measured results (Sec 5.2.2 alignment and coverage 49% to 73%; criteria drift in the user study), the "inherit" statement marked as the paper's premise; round-3 verdict partial (not countable); fill authors, year, venue, doi, openalex, url from Crossref/OpenAlex, per FR-003 and review-round3 links (partial)
- [X] T016 Add caveats: CriticGPT entailment (prompted ChatGPT also caught more inserted bugs than contractors, Fig. 1b; training adds on top); Self-critiquing (positive generator-critique gap: same-family self-critique helped refinement), per review-round3 links (partial)
- [X] T017 Add RoCo (doi:10.1109/icra57147.2024.10610855) to C04-R3.links as an indirect robotics analogue of a verifier that feeds back failure reasons (Sweep Floor tied; Pack Grocery and Arrange Cabinet within 1 SE; ablation arm has twice the episode budget), coordinated with RP-053, per review-round3 links C04-R4 RoCo (missing)
- [X] T018 Rewrite C04-R3.argument_note (<= 4 sentences): CriticGPT and Self-critiquing for the first clause with the ChatGPT Fig. 1b caveat; the same-model half rests on Huang, Stechly, Smit and Wang, and Saunders found same-family self-critique helped; EvalGen and RoCo as context; no music critic study, per FR-006 and review-round3 argument_notes C04-R3 (partial)
