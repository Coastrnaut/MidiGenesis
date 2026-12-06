# Tasks: Project Claude Code skills: experiment-family runbooks (MG-810)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/skills-checks.md. Tests first (named in the plan
entry); checks are `cmake -P` drivers under tests/r6/operator/skills/.

## Phase 1: Setup

- [ ] T001 Create tests/r6/operator/skills/skills_common.cmake: extract fenced `sh` lines and entry ids from `.claude/skills/r6-*/**.md`, replace `<bin>`, `<session>`, `<entry>`, `<fresh>`, `<song>` placeholders, and an embedded parser script importing scripts/experiments/studio.py (VERBS, VERB_OPTIONS, studio_request)
- [ ] T002 Register the three checks in tests/r6/operator/skills/skills.cmake and include it from tests/governance/CMakeLists.txt (label governance; skip line without midigenesis_ws for studio lines and the header check)

## Phase 2: Tests first (Foundational)

- [ ] T003 [P] tests/r6/operator/skills/skills_cover.cmake: offline registry entries (`cost` == offline) vs the `Entries:` lines of families/*.md, each exactly once; planted copies: an uncovered entry and a doubly covered entry are reported
- [ ] T004 [P] tests/r6/operator/skills/skills_commands.cmake: every command line is a wrapper verb with known options or a schema-valid catalogued studio command; every entry id is in evidence_registry.json and frozen.json; planted copies: unknown verb and unregistered entry reported
- [ ] T005 [P] tests/r6/operator/skills/skills_lint.cmake: frontmatter exactly name (= folder) and description; families table rows `| family | families/<f>.md | sha256 |` equal the LF sha256 of every families/*.md; header `skills` of a recorded `op studio info` session equal the on-disk r6-*/SKILL.md sha256; planted copies: stale family hash and an extra frontmatter key reported

## Phase 3: User Story 1 - run one experiment from its family runbook (P1)

- [ ] T006 [US1] .claude/skills/r6-run-experiment/SKILL.md: plan, show, run, verify `--chain --schema`, replay, report; stop rules of operator-contract.md section 7 (no retry, no resend, no provider switch); report recorded values only; cookbook linked for background; families table
- [ ] T007 [P] [US1] .claude/skills/r6-run-experiment/families/recorded-llm-plans.md (E13 E56 E57 E58 E59 E63)
- [ ] T008 [P] [US1] .claude/skills/r6-run-experiment/families/pipeline-provenance.md (E01 E07 E08 E15 E26 E39 E46)
- [ ] T009 [P] [US1] .claude/skills/r6-run-experiment/families/plan-adherence.md (E02 E03 E17 E42 E65)
- [ ] T010 [P] [US1] .claude/skills/r6-run-experiment/families/production-album.md (E11 E29 E31 E32)
- [ ] T011 [P] [US1] .claude/skills/r6-run-experiment/families/tool-safety.md (E06 E14 E34 E35 E36 E60)
- [ ] T012 [P] [US1] .claude/skills/r6-run-experiment/families/metric-validity.md (E04 E05 E09 E10 E41 E43 E44 E64)
- [ ] T013 [P] [US1] .claude/skills/r6-run-experiment/families/critique-theory-mgl.md (E47 E48 E49 E50 E51 E52)

## Phase 4: User Story 2 - plan only and replay only (P2)

- [ ] T014 [P] [US2] .claude/skills/r6-plan-experiment/SKILL.md (op plan and op status only; stop after the table)
- [ ] T015 [P] [US2] .claude/skills/r6-replay-verify/SKILL.md (op verify and op replay only)

## Phase 5: User Story 3 - the procedure is part of the record (P2)

- [ ] T016 [US3] Families sha256 table in .claude/skills/r6-run-experiment/SKILL.md regenerated after the runbooks are final (LF bytes)

## Phase 6: Polish

- [ ] T017 docs/lab/engineering/rounds/round6/operator/operator-contract.md: the three skills marked `exists` (docs.r6_operator_guide_commands)
- [ ] T018 tests/r6/end_user_paths/honesty-reasons.json: skills_lint.cmake, skills_commands.cmake, skills_cover.cmake in the cmake-scripts entry
- [ ] T019 Run `ctest -R "^governance\.r6_operator_skills_(lint|commands|cover)$"` and the governance/docs subset; divergence note: MG-786 is a pre-build (registry read at check time)

## Dependencies

T001-T002 -> T003-T005 (fail first) -> US1 (T006-T013) -> US3 (T016) ; US2 (T014-T015) any time after T001. Polish last.

## Strategy

MVP: US1 with the cover and commands checks green; then US2, US3 and the lint.
