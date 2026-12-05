# Tasks: Second review wave and fact audit of the paper (RP-180)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/rp-180-review-wave-fact-audit/`
**Paths**: relative to `docs/lab/paper/` unless they start with `specs/`.

Referee assignment (each claim read by two new referees; Clarifications):

| Lens | Claims |
|------|--------|
| cc (computational creativity, composition practice) | C02 C03 C06 C13 C14 C15 C17 C18 |
| pl (programming languages, DSL design) | C01 C02 C04 C05 C07 C08 C11 C16 |
| rse (research software engineering, reproducibility) | C01 C05 C09 C10 C11 C12 C14 C20 |
| law (music copyright, licensing) | C03 C06 C08 C10 C13 C18 C19 C20 |
| daw (DAW, music-production practice) | C04 C07 C09 C12 C15 C16 C17 C19 |

## Phase 1: Setup

- [x] T001 Add `--pass review2` (log review2/oa-calls.jsonl, caps 0.80 / 0.10 per referee cc|pl|rse|law|daw / 0.30 shared / floor 0.03) and the `batch` command with is_retracted, publication_date and locations to tools/oa.py; extend selftest with review2 cases; RP-179 behaviour unchanged
- [x] T002 Write tools/citation_health.py per contracts/citation-health.md (batch lookups, VOR detection with surname+title rule, one cites page per counted work, recent = 2025+, cache in out/rp180/)
- [x] T003 [P] Write review2/BRIEF-fact-audit.md (slices A-E per research D4, entry schema per contracts/fact-audit.md, sources and rules)
- [x] T004 [P] Write review2/BRIEF-referee.md adapted from peer-review/BRIEF-reviewer.md (lenses, assignment table, review2 pass, seeds from citation health, prior-status against RP-179 objections)

## Phase 2: User Story 1 - Citation health (P1)

- [x] T005 [US1] Run tools/citation_health.py; write review2/citation-health.json and review2/citation-health.md
- [x] T006 [US1] Lead review of retracted works and accepted VOR matches: record actions in review2/citation-health.md; update manuscript references for accepted VORs

## Phase 3: User Story 2 - Fact audit (P1)

- [x] T007 [P] [US2] Fact-audit agent slice A (abstract, sec 1-2, Appendix D) -> review2/fact-audit-A.json
- [x] T008 [P] [US2] Fact-audit agent slice B (sec 3, Appendix C, E) -> review2/fact-audit-B.json
- [x] T009 [P] [US2] Fact-audit agent slice C (sec 4-5, Appendix F) -> review2/fact-audit-C.json
- [x] T010 [P] [US2] Fact-audit agent slice D (Appendix G results detail) -> review2/fact-audit-D.json
- [x] T011 [P] [US2] Fact-audit agent slice E (sec 6-10, statements, references, Appendix A, B, H, I, J) -> review2/fact-audit-E.json
- [x] T012 [US2] Lead applies fixes in manuscript.md (and wording_log in lit/CXX.json where claim wording changes); writes review2/fact-fixes.md with one row per wrong or unverifiable entry

## Phase 4: User Story 3 - Second review wave (P1)

- [x] T013 [P] [US3] Referee cc -> review2/cc.md, review2/cc.json
- [x] T014 [P] [US3] Referee pl -> review2/pl.md, review2/pl.json
- [x] T015 [P] [US3] Referee rse -> review2/rse.md, review2/rse.json
- [x] T016 [P] [US3] Referee law -> review2/law.md, review2/law.json
- [x] T017 [P] [US3] Referee daw -> review2/daw.md, review2/daw.json
- [x] T018 [US3] Verifier agents (none verifies its own lens) -> lit/review-round16-{cc,pl,rse,law,daw}.json

## Phase 5: User Story 4 - Answer, integrate, regrade (P1)

- [x] T019 [US4] Lead decisions per objection in review2/objections.md (answer type a/b/c or already answered with RP-179 id)
- [x] T020 [US4] Answer agents apply decisions to lit/CXX.json (contrary entries revision 5, redteam_response, wording_log), disjoint claim groups
- [x] T021 [US4] Run tools/integrate.py, tools/build_sources.py --offline, tools/test_integrate_redteam.py and scripts/r6/paper/citation_integrity.py; fix errors
- [x] T022 [US4] Write "Round 2 (RP-180)" section in peer-review/claim-strength.md (20 rows)
- [x] T023 [US4] Rewrite manuscript 7.1 for both waves and the fact audit (LLM agents, not people); add new references

## Phase 6: Polish

- [x] T024 Run quickstart checks; `tools/oa.py --pass review2 budget`; no key in logs; governance/docs ctest note
- [x] T025 Update ledger.json RP-180 (done, evidence), specs/rp-180-review-wave-fact-audit/status.md; commit and push research/paper

## Dependencies

T001 -> T002 -> T005 -> T006 and T004 (seeds) -> T013-T017 -> T018 -> T019 -> T020 -> T021 -> T022 -> T023.
T003 -> T007-T011 -> T012 (independent of the review wave; T012 before T023 so 7.1 reports the audit).
Parallel: T007-T011 with T013-T017 (disjoint output files; lead alone edits manuscript.md and lit/CXX.json except T020).
