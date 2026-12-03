# Tasks: Evidence C02-R2 (RP-043)

**Input**: specs/rp-043-c02-r2-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c02-r2-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in `sk-c02/`
in the session scratchpad.

**Tests**: none requested. **Gate**: Phases 2+ start only after the lead's "proceed". No git writes.

## Phase 1: Setup

- [ ] T001 Snapshot reasons[C02-R2] (links, contrary, argument_note) to sk-c02/r2-before.json from lit/C02.json
- [ ] T002 [P] List both scout-music C02-R2 candidates (work_key, cache_file, cache_sha256, locator, verdict_proposed) in sk-c02/r2-candidates.txt from lit/candidates/scout-music/C02-R2.json

## Phase 2: Foundational

- [ ] T003 Confirm "proceed", re-read the file, and check for duplicates of both candidates against the C02-R2 links and contrary entries in lit/C02.json

## Phase 3: User Story 1 - verify and merge into the right list (P1)

Goal: The preprint is merged into `links` and Collins into `contrary`, or either is dropped with a reason.

Independent test: quickstart.md steps 1, 2 and 4.

- [ ] T004 [P] [US1] Identity of arXiv 2611.01047 via OpenAlex (bearer header) and the arXiv listing; check whether a published version exists; log it in lit/search-log-C02.jsonl
- [ ] T005 [P] [US1] Identity of doi:10.1017/s0890060414000687 via Crossref and OpenAlex; check open-access status (Crossref `license` or OpenAlex `best_oa_location`) and drop the candidate if it is not lawfully open (research.md R2); log it in lit/search-log-C02.jsonl
- [ ] T006 [P] [US1] Compute the sha256 of docs/pdf/arxiv-2611.01047.pdf and docs/pdf/collins2016-aiedam-style.pdf and compare it with cf77aef4... and 467623eb... in sk-c02/r2-verify.json
- [ ] T007 [US1] Read the preprint locators (Measures and Table 1, pp.11-12; Results, Tables 2-3) and check the finding (direction on all main measures, Holm-corrected; 66% of contexts; 3-21% of the real gap; low label inert); record the direct verdict and the supported part ("controllable and measurable", not named operations) in sk-c02/r2-verify.json
- [ ] T008 [US1] Read the Collins locators (Sec 3 intro, p.7; Sec 4.3.2 and the results table) and check the null result (pattern-inheriting vs plain Markov, 32 judges) in sk-c02/r2-verify.json
- [ ] T009 [US1] Merge the passing entries into lit/C02.json:
  - the preprint into reasons[C02-R2].links, with "version": "preprint", its limits stated in limitations and
    counterevidence, and an entailment naming the supported part;
  - Collins into reasons[C02-R2].contrary, with a `bearing` that limits the reason only for perceived stylistic
    success.

  Both keep all scout fields and add "revision": 3, "merged_from": "scout-music" and a verification block.
- [ ] T010 [US1] Add 2 screening rows (claim_reason C02-R2), noting the Theme Transformer directness mismatch (matrix "indirect", file "direct") for the lead, in lit/screening-C02.csv

## Phase 4: User Story 2 - argument note with concessions (P1)

Independent test: quickstart.md step 3.

- [ ] T011 [US2] Update reasons[C02-R2].argument_note in 4 sentences or fewer:
  1. Theme Transformer, MorpheuS and Yin-Yang carry recurrence and development; Yin-Yang carries the
     named-operations contrast.
  2. The preprint is provisional support for "controllable", with its small effect.
  3. Concede looping inflation (MT SD 0.67 > YY 0.63; POP909_lm 100% label repetition).
  4. Concede the Collins null result.

  Edit lit/C02.json.
- [ ] T012 [US2] Count the sentences and check that each named work is counted or merged here, in lit/C02.json

## Phase 5: User Story 3 - round recorded (P2)

- [ ] T013 [US3] Check that all lookups (notes "RP-043") are in lit/search-log-C02.jsonl and both candidates are in lit/screening-C02.csv

## Phase 6: Polish

- [ ] T014 Validate the JSON parse, the CSV columns and the unchanged other reasons (against sk-c02/r2-before.json) for lit/C02.json
- [ ] T015 Run quickstart.md steps 1-4 and append results (counted / merged links / merged contrary / dropped) under "Results" in specs/rp-043-c02-r2-evidence/quickstart.md

## Dependencies

- Setup → Foundational ("proceed") → US1 → US2 → US3 → Polish.
- T004, T005 and T006 run in parallel; T007 and T008 need T006; T009 needs T004-T008.

## Implementation strategy

MVP is US1. End state: "implemented, awaiting re-review".
