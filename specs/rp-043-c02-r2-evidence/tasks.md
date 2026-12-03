# Tasks: Evidence C02-R2 (RP-043)

**Input**: specs/rp-043-c02-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r2-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in `sk-c02/`
in the session scratchpad.

**Tests**: none requested. **Gate**: Phases 2+ start only after the lead's "proceed". No git writes.

## Phase 1: Setup

- [X] T001 Snapshot reasons[C02-R2] (links, contrary, argument_note) to sk-c02/r2-before.json from lit/C02.json
- [X] T002 [P] List both scout-music C02-R2 candidates (work_key, cache_file, cache_sha256, locator, verdict_proposed) in sk-c02/r2-candidates.txt from lit/candidates/scout-music/C02-R2.json

## Phase 2: Foundational

- [X] T003 Confirm "proceed", re-read the file, and check for duplicates of both candidates against the C02-R2 links and contrary entries in lit/C02.json

## Phase 3: User Story 1 - verify and merge into the right list (P1)

Goal: The preprint is merged into `links` and Collins into `contrary`, or either is dropped with a reason.

Independent test: quickstart.md steps 1, 2 and 4.

- [X] T004 [P] [US1] Identity of arXiv 2611.01047 via OpenAlex (bearer header) and the arXiv listing; check whether a published version exists; log it in lit/search-log-C02.jsonl
- [X] T005 [P] [US1] Identity of doi:10.1017/s0890060414000687 via Crossref and OpenAlex; check open-access status (Crossref `license` or OpenAlex `best_oa_location`) and drop the candidate if it is not lawfully open (research.md R2); log it in lit/search-log-C02.jsonl
- [X] T006 [P] [US1] Compute the sha256 of docs/pdf/arxiv-2611.01047.pdf and docs/pdf/collins2016-aiedam-style.pdf and compare it with cf77aef4... and 467623eb... in sk-c02/r2-verify.json
- [X] T007 [US1] Read the preprint locators (Measures and Table 1, pp.11-12; Results, Tables 2-3) and check the finding (direction on all main measures, Holm-corrected; 66% of contexts; 3-21% of the real gap; low label inert); record the direct verdict and the supported part ("controllable and measurable", not named operations) in sk-c02/r2-verify.json
- [X] T008 [US1] Read the Collins locators (Sec 3 intro, p.7; Sec 4.3.2 and the results table) and check the null result (pattern-inheriting vs plain Markov, 32 judges) in sk-c02/r2-verify.json
- [X] T009 [US1] Merge the passing entries into lit/C02.json:
  - the preprint into reasons[C02-R2].links, with "version": "preprint", its limits stated in limitations and
    counterevidence, and an entailment naming the supported part;
  - Collins into reasons[C02-R2].contrary, with a `bearing` that limits the reason only for perceived stylistic
    success.

  Both keep all scout fields and add "revision": 3, "merged_from": "scout-music" and a verification block.
- [X] T010 [US1] Add 2 screening rows (claim_reason C02-R2), noting the Theme Transformer directness mismatch (matrix "indirect", file "direct") for the lead, in lit/screening-C02.csv

## Phase 4: User Story 2 - argument note with concessions (P1)

Independent test: quickstart.md step 3.

- [X] T011 [US2] Update reasons[C02-R2].argument_note in 4 sentences or fewer:
  1. Theme Transformer, MorpheuS and Yin-Yang carry recurrence and development; Yin-Yang carries the
     named-operations contrast.
  2. The preprint is provisional support for "controllable", with its small effect.
  3. Concede looping inflation (MT SD 0.67 > YY 0.63; POP909_lm 100% label repetition).
  4. Concede the Collins null result.

  Edit lit/C02.json.
- [X] T012 [US2] Count the sentences and check that each named work is counted or merged here, in lit/C02.json

## Phase 5: User Story 3 - round recorded (P2)

- [X] T013 [US3] Check that all lookups (notes "RP-043") are in lit/search-log-C02.jsonl and both candidates are in lit/screening-C02.csv

## Phase 6: Polish

- [X] T014 Validate the JSON parse, the CSV columns and the unchanged other reasons (against sk-c02/r2-before.json) for lit/C02.json
- [X] T015 Run quickstart.md steps 1-4 and append results (counted / merged links / merged contrary / dropped) under "Results" in specs/rp-043-c02-r2-evidence/quickstart.md

## Dependencies

- Setup → Foundational ("proceed") → US1 → US2 → US3 → Polish.
- T004, T005 and T006 run in parallel; T007 and T008 need T006; T009 needs T004-T008.

## Implementation strategy

MVP is US1. End state: "implemented, awaiting re-review".

## Implementation notes (2026-12-03, Phase B)

- Both candidates verified (OpenAlex, Crossref; sha256 match in docs/pdf; locators read) and merged with "revision": 3, "merged_from": "scout-music", "music_domain": true.
- Similarity-label preprint (arXiv 2611.01047) to links, direct; locator extended to Table 3 (PDF pp.15-16) and a selection counter-finding added.
- Collins et al. (AIEDAM 30(1), 2016 issue, online 2015) to contrary with a narrow bearing (rated stylistic success). The publisher copy is free to read (bronze), not openly licensed.
- Theme Transformer directness mismatch (file "direct", matrix "indirect") noted in screening for the lead, not changed.
- Reviewer checklist checklists/evidence.md left open (lead decision).

## Phase 7: Convergence

- [X] T016 Relabel Theme Transformer "directness": "direct" with "lead_fix": "directness per music-claim rule (lead, round 3)" in lit/C02.json per review-round3-C02 reasons[C02-R2] and the lead's music-claim rule (contradicts)
- [X] T017 Mark the similarity-label preprint (arXiv 2611.01047) as context only, not support (prompt continuation plus a label, no named operations; its listening test missed the effect; best-of-12 selection matched), with a lead_fix, and use the reviewer's suggested wording in the note, in lit/C02.json per review-round3-C02 links[2611.01047] and argument_notes[C02-R2] (contradicts)
- [X] T018 Extend the Collins bearing: tangential to R2 (which claims controllability and measurability, not quality); belongs equally to the claim-level counterargument, in lit/C02.json per review-round3-C02 contrary_reviews (partial)
- [X] T019 Log the round-3 fixes (notes "RP-043 round-3 fix") in lit/search-log-C02.jsonl and update quickstart Results per FR on logging (missing)

## Phase 8: Convergence

- [X] T020 Answer the R2 verdict "concede": reword reasons[C02-R2].revised_text so it is true (recurrence controllable and countable by construction; perceived development rests on Yin-Yang; theme conditioning did not develop; LLMs copy motifs; motif measures agree poorly) and log it in wording_log, per redteam-C02.json (RP-139) reasons[R2].proposed_wording (contradicts)
- [X] T021 Add Theme Transformer's own development failure (Sec VIII-C, Table IV; structureness 3.16 vs 3.39) to its counterevidence and as a C02-R2 contrary entry, after reading the cached PDF, per reasons[R2].audit.cherry_picking (missing)
- [X] T022 Verify and merge Zhou et al. 2024 (arXiv 2407.21531; GPT-4 repeats the given condition) into C02-R2 contrary as revision 3, merged_from "redteam-RP-139" (missing)
- [X] T023 Verify and merge Ren et al. 2020 (arXiv 2010.12325; boundary F1 0.149-0.815 against annotators) into C02-R2 contrary as revision 3, merged_from "redteam-RP-139" (missing)
- [X] T024 Verify and merge Bhandari & Colton 2024 into C02-R2 contrary (development an open problem) as revision 3, merged_from "redteam-RP-139" (missing)
- [X] T025 Mark MorpheuS as recurrence by construction, not development, and separate "recurrence" from "development" in the R2 argument_note, per reasons[R2].audit.overstated_links (contradicts)
- [X] T026 Record reasons[C02-R2].redteam_response answering every R2 finding with a/b/c/d and the must_answer (what shows perceived development) (missing)
- [X] T027 Log the reconciliation (notes "RP-043 red-team RP-139") in lit/search-log-C02.jsonl and update quickstart Results (missing)

## Phase 9: Convergence

- [X] T028 Add to Theme Transformer (link counterevidence and the R2 contrary finding) that rated theme variation was 3.25 vs 3.29 for originals and theme-related MOS were similar, so the development failure rests on the authors' listening plus structureness, per review-round4-C02 contrary_reviews[Theme Transformer] (partial)
- [X] T029 Reword Zhou et al. 2024 (one illustrative case; copying "occasionally"; condition-adherence GPT-4 6.3, Gemma 4.6, Llama2 4.3, Qwen 2.9) and use "sometimes copied", per contrary_reviews[Zhou] (contradicts)
- [X] T030 Fix Bhandari & Colton R2 locator (Sec 5 p.13, Sec 6 p.14), mark directness indirect and not independent of Shih et al., per contrary_reviews[Bhandari R2] (partial)
- [X] T031 Rewrite C02-R2 revised_text per review-round4-C02 reason_tests[C02-R2].proposal with "sometimes copied", update argument_note and redteam_response R2-F3, and log "RP-043 round-4 fix" with quickstart Results (contradicts)

## Phase 10: Convergence

- [X] T032 Add "on a 10-point scale" to the Zhou et al. 2024 (arxiv:2407.21531) R2 contrary finding, per review-round5-C02 wording_proposals W12 (partial)
- [X] T033 Record a round-5 review_response on C02-R2, a wording_log entry and a search-log note "RP-043 round-5 fix"; update quickstart Results (missing)

Note (round 5): results recorded in research.md (the round-5 brief limits writes to tasks.md, research.md and trace.md, so quickstart.md was left unchanged).
