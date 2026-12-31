# Tasks: Spend guards on tool-loop input growth, unchanged material and estimate overruns (MG-1375)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/spend-guards.md

**Test regex (targeted run)**: `^(backlog\.cap_0089\.ac0[1-3]_.*|cli\.cap_0089_budget_overruns|core\.r6_declared_scope|ai\.toolloop_truncated_code|core\.provider_budget_standalone|governance\.(interface_index|r6_test_honesty))$` plus the CLI and studio suites because src/cli/studio changes.

**Tests**: requested by the acceptance text (each AC names a test and a planted failure).

## Phase 1: Setup

- [ ] T001 No RESUME.md: the commits and this list hold the state

## Phase 2: Foundational

- [x] T002 (outside reader, closeout/reads-night-2.md section 26) Add `int maxInputMultiple = 0` ("0 = off (byte-identical behaviour); 1..64") to `ToolLoopOptions`, `long long inputSentTokens = 0` to `ToolLoopResult` and `inline constexpr const char* kInputGrowthCode = "tool.input_growth_exceeded"` in include/midigenesis/ai/toolloop.h
- [x] T003 (outside reader, closeout/reads-night-2.md section 26) Add `int maxLoopInputMultiple = 0` to `RoleTaskBudget` in include/midigenesis/orchestration/role_configuration.h and to `ProviderBudget` in include/midigenesis/orchestration/role.h, with contract comments

## Phase 3: User Story 1 - tool loop stops before its added-up input passes the multiple (P1)

**Independent test**: `backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo`

- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US1] In `runToolLoop` (src/ai/provider/toolloop.cpp), beside `budgeted()`: track `first` and `sent` (reported input + cache creation + cache read per turn, or `estimateInputTokensUpperBound` of that turn's request when not reported; replayed turns at their saved usage); before every send after the first, `sent + estimate(next) > maxInputMultiple * first` returns `kInputGrowthCode` (FailureKind::LimitExceeded, not retryable) with the message of data-model.md, before the journal or the provider; the MG-1101 final turn goes through the same check; set `out.inputSentTokens`
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US1] Role configuration: validate `budget.maxLoopInputMultiple` "0 or 1..64, else `orch.roleconfig.invalid`; offline roles must keep 0"; JSON writes the key only when non-zero and accepts it when absent (keysOk list) in src/orchestration/roles/role_configuration.cpp; `roleProviderBudget` copies it
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US1] Pass `budget.maxLoopInputMultiple` to `opts.maxInputMultiple` in `askProvider`'s tool path (src/orchestration/roles/role.cpp, where `opts.maxIterations` is set)
- [ ] T007 [US1] Case `ac01` in tests/core_standalone/spend_guards_check.cpp: scripted mock provider (reports input 1,000, 1,000, 1,100, 1,200 ... and keeps asking for a tool), multiple 4: exactly 3 sends, failure `tool.input_growth_exceeded`, 0 sends after; no multiple: old behaviour (iteration limit); unreported usage counts at the estimate; multiple 1 sends one request; a role configuration JSON without the key round-trips byte-identically and one with 65 is refused (planted, as a patch: a guard comparing only each turn's input with the multiple)

## Phase 4: User Story 2 - notes outside the request verified unchanged by content (P1)

**Independent test**: `backlog.cap_0089.ac02_check_material_outside_request_prese`

- [x] T008 (outside reader, closeout/reads-night-2.md section 26) [US2] Add a `planted-count` argument to tests/core_standalone/r6_declared_scope_check.cpp: a count-only comparator (note count per track outside the scope) runs over the same cases; the run prints `r6_declared_scope_check: OK` only when the real rule refuses the pitch move (case 2, same note count) and the count-only comparator would have accepted it; without the argument the program is unchanged

## Phase 5: User Story 3 - overrun frequency and size report (P2)

**Independent test**: `backlog.cap_0089.ac03_check_preflight_token_estimate_again`, `cli.cap_0089_budget_overruns`

- [x] T009 [P] [US3] Create include/midigenesis/workspace/estimate_overrun.h and src/workspace/estimate_overrun.cpp: `OverrunStats`, `OverrunReport`, pure `estimateOverruns(attempts)` ("comparable: dispatched && usageKnown && (Completed || FailedSent)"; excess = reported - reserved when > 0; sizes ascending; median and p95 by nearest rank ceil(p x n); mean also kept) and `estimateOverruns(ledger, sessionLabel)` (`ws.budget.no_session`); read-only; `overrunReportJson` writing `mg.budget.overruns/1`; re-run `cmake --preset windows-msvc-ninja` (sources are globbed)
- [x] T010 [US3] Read row `budget overruns` (`--input`, `--session`, `--json`; usage errors `studio.usage`) in src/cli/studio/studio_provider.cpp beside `budget show`, per contracts/spend-guards.md
- [ ] T011 [US3] Case `ac03` in tests/core_standalone/spend_guards_check.cpp: planted attempt list (10 comparable, input excesses 50, 200, 1,000; output excesses chosen apart; plus open, uncertain, refused and unknown-usage attempts) equals the hand values for both dimensions; empty list gives frequency none; ledger read leaves rows byte-identical (planted, as a patch: the mean in place of the median)
- [x] T012 [US3] CLI test tests/cli/studio/budget_overruns/ (`cli.cap_0089_budget_overruns`) on a planted workspace with mock attempts only: exit 0 JSON as expected; unknown session exit 2 `ws.budget.no_session`

## Phase 6: Polish

- [x] T013 (outside reader, closeout/reads-night-2.md section 26) Register program `spend_guards_check` and rows `backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo` (`spend_guards_check growth`), `backlog.cap_0089.ac02_check_material_outside_request_prese` (`r6_declared_scope_check planted-count`), `backlog.cap_0089.ac03_check_preflight_token_estimate_again` (`spend_guards_check overruns`) in tests/privacy_provider.cmake (TIMEOUT 300); register `cli.cap_0089_budget_overruns` in tests/cli/CMakeLists.txt; add dropped-test rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [ ] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `budget overruns` and `mg.budget.overruns/1` (MODE=write, then MODE=check "0 defects"); add a reviewed honesty entry for `spend_guards_check` in tests/r6/end_user_paths/honesty-reasons.json
- [ ] T015 Build `mg_core_tests` and `midigenesis` through the build token and run the targeted regex; name the log here (closeout/group-1-logs/t12-named-tests.log and t11-lists-and-honesty.log, 2026-12-31: all green but governance.r6_test_honesty, which needs every test program built; open until the gate has run it)
- [x] T016 [US1] The saved multiple reaches the window's run and its resume: `roleInputMultiples`, `RoleToolPolicy::inputMultiples`, `setRoleInputMultiples` (src/gui/composer_session.*, src/gui/mainwindow.cpp), `attachTools` in src/orchestration/coordinator.cpp (FR-004)
- [x] T017 (outside reader, closeout/reads-night-2.md section 26) [US1] `studio role run` reads the saved multiple (src/mcp/studio/studio_roles.cpp) (FR-004)
- [ ] T018 (outside reader, closeout/reads-night-2.md section 26) [US1] Fallback code, role, sum and limit in src/orchestration/roles/role.cpp (FR-010)
- [ ] T019 [US1] Tests from the saved configuration: `role_tool_use_check`, `savedInputLimit` in tests/cli/studio/roles/roles_check.cpp, `savedInputLimitHoldsAfterResume` in tests/gui/test_mg4765_resume_model.cpp (planted, as a patch: `roleProviderBudget` without a caller)
- [x] T020 [US1] The role panel keeps a saved multiple when another setting is saved (src/gui/role_config_panel.cpp) (reopened 2026-12-31: MG-4017 replaced the line that the reader had confirmed; the panel now shows and saves the multiple itself, to be shown by MG-4017's test `limitIsStoredForOneRole`)
- [x] T021 [US1] Mends of the outside read (2026-12-31): unreadable role settings are said (src/gui/composer_session.cpp, FR-011; `unreadableRoleSettingsAreSaid`); the sentence about the roles done offline is read in `savedInputLimitHoldsAfterResume`; the copies of wrong guards are out of spend_guards_check.cpp; written while builds were paused, not run yet
- [x] T022 [US1] A failure of only one of the two reads of the role settings is said too. The run's record keeps it (`tools_off_why`), so a resumed run, also after a restart, stays without tools and says it again (src/gui/composer_session.cpp, FR-011; `oneFailedReadIsSaid`)
- [x] T023 [US1] Mends of the outside read, section 35 (2026-12-31): the offline sentence names the role that the person set with its reviews behind it (`RoleOutcome::step`, `SessionOfflineRole::reviews`, FR-010; `savedInputLimitHoldsAfterResume`, `offlineRolesTold`); a read that fails only at the resume has a sentence of its own, kept as `tools_off_since_resume` (FR-011; `readFailsAtTheResumeOnly`); not compiled, not run
- [x] T024 [US1] Mends of the outside read, section 44 (2026-12-31): the offline sentence has the titles of the panel; a record saved during the run holds the roles done offline until then with their reviews (`offlineRolesOf`, `keepAnswerNow` in src/gui/composer_session.cpp, FR-010; `savedInputLimitHoldsAfterResume`, `offlineRolesTold`, `offlineRolesAfterKill`); not built, not run

## Dependencies

T002-T003 before US1. US2 (T008) depends on nothing. US3 (T009-T012) depends on nothing in US1. T013-T015 last.

## Parallel examples

T008 and T009 run beside T004-T007 (disjoint files). T012 waits for T010.

## Implementation strategy

MVP: US1 (the guard), then US2 (test only), then US3 (report and CLI row).
