# Tasks: Desktop-app operator walkthrough (MG-814, R6-197)

**Input**: spec.md, plan.md, data-model.md, contracts/walkthrough-checks.md, quickstart.md
**Tests**: requested (test-first): docs.r6_operator_desktop_walkthrough, docs.r6_operator_walkthrough_no_settings

## Phase 1: Setup

- [ ] T001 Create tests/r6/operator/walkthrough/walkthrough_common.cmake: inputs PYTHON, REPO, WORK, DOC, optional WS; an embedded `python -I` check script importing scripts/experiments/studio.py (VERBS, VERB_OPTIONS, EXP_OPTIONS, parse_options, split_op_options, STUDIO_OPTIONS, studio_request) that parses `### Step N - <title>` steps, their `- Desktop app:` and `- Terminal:` lines, fenced `sh` lines and inline `/r6-<name>` calls, and prints `error: <rule>: <where>: <text>` plus a JSON summary; helpers to run it on the doc and on planted copies
- [ ] T002 Register both checks (label docs, PASS_REGULAR_EXPRESSION `<name>: OK`) in tests/r6/operator/walkthrough/walkthrough.cmake and include it from tests/governance/CMakeLists.txt

## Phase 2: User Story 1 - one cycle from the desktop app (P1)

- [ ] T003 [US1] tests/r6/operator/walkthrough/desktop_walkthrough.cmake (`docs.r6_operator_desktop_walkthrough`): rules no_desktop, no_terminal (every step has both forms), verb, option, program (commands are `cd`, `claude`, wrapper verbs with accepted options, runner `--entry/--bin/--root`, or `op studio` lines passing the request checks on the live catalog, with `skip: midigenesis_ws not built` without a host), skill (`/r6-<name>` names a .claude/skills/r6-<name>/SKILL.md), section (the four section titles of US3); placeholders `<name>`, `<session>`, `<entry>`, `<bin>`, `<fresh>`, `<worktree>` take sample values; planted copies: unknown verb, unknown skill, a step without a terminal form
- [ ] T004 [US1] docs/lab/engineering/rounds/round6/operator/desktop-app.md: open the research worktree (Code tab, or `claude` in that folder); steps scaffold (/r6-new-experiment), edit, freeze, plan (/r6-plan-experiment), run (/r6-run-experiment or the runner), verify and replay (/r6-replay-verify), report; each step with `- Desktop app:` and `- Terminal:` lines

## Phase 3: User Story 2 - no install, no settings change (P1)

- [ ] T005 [US2] tests/r6/operator/walkthrough/no_settings.cmake (`docs.r6_operator_walkthrough_no_settings`): rules install (`pip install`, `npm install`, `winget`, `choco`, `scoop`, `claude mcp add`, `/plugin install`, `/install`), settings (`settings.json`, `settings.local.json`, a hook edit), flag (`--dangerously-skip-permissions`, `--permission-mode`, `--allowedTools`); lines that state a negation (`no `, `not `, `never `) are not findings; planted copies: an install command and a settings edit
- [ ] T006 [US2] desktop-app.md: a "Before you start" note that nothing is installed, no `.claude/` settings file or hook is changed and the app's ordinary permission prompts apply (owner decision 2026-12-03)

## Phase 4: User Story 3 - outputs and citation (P2)

- [ ] T007 [US3] desktop-app.md sections "Where things land" (out/r6-operator/<session>/, prereg.lock.json, docs/lab/experiments/<name>/results/), "Reading a replay mismatch", "Reading a freeze lint finding", "When a result can be cited" (identical agent-free replay and equality with the agent-free pipeline result)

## Phase 5: Polish

- [ ] T008 [P] tests/r6/end_user_paths/honesty-reasons.json: desktop_walkthrough.cmake and no_settings.cmake in the cmake-scripts entry
- [ ] T009 [P] docs/lab/engineering/rounds/round6/operator/operator-contract.md: link desktop-app.md as the desktop walkthrough (no status change to other rows)
- [ ] T010 Run `ctest -R "^(docs\.r6_operator_desktop_walkthrough|docs\.r6_operator_walkthrough_no_settings)$"` and the governance/docs subset

## Dependencies

T001 -> T002 -> (T003, T005) -> T004, T006, T007 -> T008, T009 -> T010. US1 and US2 share the doc; US3 adds sections.

## Parallel examples

T003 and T005 (different test files); T008 and T009.

## Implementation strategy

MVP: US1 (walkthrough with both forms and checked commands); then US2 and US3 in the same doc.
