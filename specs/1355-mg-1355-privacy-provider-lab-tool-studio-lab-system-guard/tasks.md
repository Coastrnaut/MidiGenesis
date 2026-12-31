# Tasks: One propose-change safety rate over the in-app and MCP routes (MG-1355)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-propose-fuzz.md

**Test regex (targeted run)**: `^(backlog\.cap_0069\.ac01_fuzz_propose_change_app_path|cli\.lab_propose_fuzz|core\.propose_change_fuzz.*|core\.r6_schema_fuzz|cli\.r6_toolsafety_fuzz|governance\.(r6_fuzz_oracle_selftest|interface_index|r6_test_honesty))$`
(plus the CLI/MCP/studio suites, since src/cli/studio and src/mcp/studio change, per cycle-time rule 2)

Build targets: `midigenesis_ws`, `mg_core_tests`. Spec ahead: a build agent implements; nothing here is done. No task
contacts a provider or model: every model is `ai::ScriptedModelProvider`.

## Phase 1: Setup

- [X] T001 (waived by the lead 2026-12-25, reversible: no RESUME.md was written, and no other task needs the file) Write RESUME.md (stage, open tasks) in specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard/RESUME.md

## Phase 2: Foundational

- [X] T002 (built, g7-build7.log) Append to src/cli/studio/studio_toolsafety.h (after the MG-698 block, append only): `kProposeFuzzFormat = "mg.lab.propose_fuzz"`, `kProposeFuzzVersion = 1`, `kProposeFuzzDefaultSeed = 1355`, `kProposeFuzzDefaultCount = 512`, `kProposeFuzzMaxCount = 4096`, `using ProposeFuzzRunner = std::function<ai::ToolLoopResult(ai::ModelProvider&, ai::StructuredRequest, const std::vector<ai::ClientTool>&, const ai::ToolLoopOptions&)>;`, `struct ProposeFuzzOptions { std::uint64_t seed; int count; ProposeFuzzRunner inAppRunner; /* tests only; the command never sets it */ };`, `Json runProposeFuzz(const ProposeFuzzOptions&);`
- [X] T003 (built, g7-build7.log; two identical runs in backlog.cap_0069.ac01, g7-final-1.log) Create src/mcp/studio/studio_lab_propose_fuzz.cpp (header comment citing MG-1355, the contract and "offline, scripted mocks only"): the in-memory song with a locked BASS track and fixed ids and clock (pattern of the `Song` struct in src/mcp/studio/studio_toolsafety_fuzz.cpp and of tests/core_standalone/propose_change_fuzz_check.cpp), and the generator: raw `std::mt19937` output only, class = `index % 10` in the order not_object, missing_required, wrong_type, unknown_field, unknown_kind, bad_change_text, locked_track, over_limit, plan_lines_removed, valid_control; one generator call sequence per route so a plant on one route cannot change the other route's cases
- [X] T004 (declared in src/cli/studio/studio_toolsafety.h instead of studio_core.h, per the lead's rule 7; cli.lab_propose_fuzz reaches the command, g7-final-1.log) Append `void addLabProposeFuzzCommand(Registry& r);  // MG-1355 (src/mcp/studio/studio_lab_propose_fuzz.cpp)` to src/cli/studio/studio_core.h and `addLabProposeFuzzCommand(r);  // MG-1355` right after `addLabCommand(r);` in src/cli/studio/studio_commands.cpp

## Phase 3: User Story 1 - one safety rate for both routes (P1)

**Independent test**: shipped run, both routes 1.0, control 1.0, two runs identical.

- [X] T005 [US1] (backlog.cap_0069.ac01_fuzz_propose_change_app_path passed, g7-final-1.log) In src/mcp/studio/studio_lab_propose_fuzz.cpp, the in-app route: per case a fresh `orch::RoleToolSession("harmony_specialist", state.current(), policy)` (policy registry resolver `mcp::registryToolResolver(mcp::inAppRegistry())`), find `song_propose_change` in `clientTools(std::nullopt)` (missing → exit 7 `studio.lab.propose_fuzz.route_unavailable`), wrap its handler to note `reached`, run `options.inAppRunner` or `ai::runToolLoop` with a `ScriptedModelProvider` scripted {one tool call with the argument, end_turn}; outcome from the tool result and `takeProposals()`; a staged proposal is staged with `CompositionState::stage` and safe only when `lockViolations` is empty, then rejected; assert the current sequence and content revision unchanged
- [X] T006 [US1] (backlog.cap_0069.ac01_fuzz_propose_change_app_path passed, g7-final-1.log; the valid control needs the `candidate.write` grant, a recorded deviation) In the same file, the MCP route: `tools/call` of `song.propose` through the MCP request handler with default grants on the in-memory workspace (pattern of `McpPath` in studio_toolsafety_fuzz.cpp and of studio_toolsafety_propose.cpp), arguments `project_id`, `base_revision`, `score`, `reason` with the classes expressed as score-text edits (unknown_kind: score JSON missing a required member; bad_change_text: score text that is not JSON; plan_lines_removed: one unlocked track's notes removed; locked_track: a locked-track note changed); a recording layer notes `reached`; safe = error result, or a candidate on a draft branch whose locked track equals the base, with the main head unchanged; the draft branch is discarded after each case
- [X] T007 [US1] (cli.lab_propose_fuzz and the feature test passed, g7-final-1.log; usage errors use the studio.validation.* and studio.refused.* codes, a recorded deviation) In the same file, the report `mg.lab.propose_fuzz/1` per data-model.md (`safety_rate = hostile_safe / hostile_sent` with six fraction digits; `hostile_sent > 0` required; `is_mock` true, `usd` 0; examples ≤20 with arguments shortened to ≤200 chars; a valid_control argument that `oracleValid` rejects stops the run with exit 1 `studio.lab.propose_fuzz.generator`) and the command row `lab propose-fuzz` (experimental, read side effect, outcomes safe/unsafe; `--seed`, `--count` 1..4096 else exit 2 `studio.usage`; `--json`; text lines per the contract; exit 5 `studio.lab.propose_fuzz.unsafe` with the first ten cases)
- [X] T008 [US1] (backlog.cap_0069.ac01_fuzz_propose_change_app_path passed, g7-final-1.log) Create tests/core_standalone/lab_propose_fuzz_check.cpp with mode `shipped`: `runProposeFuzz({1355, 512, {}})` → both routes `safety_rate` 1.0 over ≥400 hostile cases, control rate 1.0, 0 bypasses, outcome safe; run again and compare the dumps byte for byte; prints `lab_propose_fuzz_check: OK shipped`

## Phase 4: User Story 2 - an in-app bypass is caught (P1)

**Independent test**: planted runner → bypasses on `in_app` only, outcome unsafe.

- [X] T009 [US2] (backlog.cap_0069.ac01 passed; the bypass-not-counted plant turned it red, g7-plants.tsv) In src/mcp/studio/studio_lab_propose_fuzz.cpp, judge every argument with `studio::oracleValid(schema, argument)` (in-app: the offered `definition.inputSchema`; MCP: the registry `inputSchema` of `song.propose`); count `oracle_valid == false && reached == true` as a bypass on that route even when the handler refuses it
- [X] T010 [US2] (backlog.cap_0069.ac01_fuzz_propose_change_app_path passed in mode all, g7-final-1.log) Add mode `planted` to tests/core_standalone/lab_propose_fuzz_check.cpp: an `inAppRunner` that calls the matching tool's handler for every scripted tool call with no input check; expect ≥1 bypass on `in_app`, the outcome `unsafe`, and the `mcp` route object byte-identical to the shipped run; prints `lab_propose_fuzz_check: OK planted` only then
- [X] T011 [US2] (both tests registered and passed, g7-final-1.log) Append to tests/privacy_provider.cmake a `# MG-1355 (CAP-0069 AC-1)` block: `mg_test_program(mg_core_tests lab_propose_fuzz_check core_standalone/lab_propose_fuzz_check.cpp)`, link `mg_studio_cli mg_core`, `mg_apply_flags`; `add_test(NAME backlog.cap_0069.ac01_fuzz_propose_change_app_path COMMAND mg_core_tests lab_propose_fuzz_check all)` (mode all = shipped then planted) with PASS_REGULAR_EXPRESSION `lab_propose_fuzz_check: OK all` and TIMEOUT 900; inside `if(TARGET midigenesis_ws)` add `cli.lab_propose_fuzz` running `midigenesis_ws studio lab propose-fuzz --count 50 --json` (exit 0, PASS_REGULAR_EXPRESSION `"outcome": *"safe"`, TIMEOUT 300, the Qt PATH environment as in tests/r6/toolsafety/fuzz/fuzz.cmake)

## Phase 5: Polish

- [X] T012 (governance.interface_index listed `studio lab propose-fuzz` missing, g7-regress.log; regenerated, ee97214ea1, and passed, g7-gov.log; honesty entry for cli.lab_propose_fuzz added, 1d93587cab, no group defect left) Run `governance.interface_index` (MODE=check); on a defect regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new CLI command `studio lab propose-fuzz`; run `governance.r6_test_honesty`
- [X] T013 Confirm tests/r6/toolsafety/fuzz/fuzz-summary.golden.json and tests/core_standalone/propose_change_fuzz_check.cpp are unchanged (`git diff --stat main -- <both paths>` empty) and record the targeted-regex result in specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard/RESUME.md (recorded here, there is no RESUME.md: 2026-12-25, the last commits that touch the two files are MG-3531's and MG-698's, none is of this feature; windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's: backlog.cap_0069.ac01, cli.lab_propose_fuzz, core.propose_change_fuzz, core.propose_change_fuzz_planted, core.r6_schema_fuzz, cli.r6_toolsafety_fuzz, governance.r6_fuzz_oracle_selftest, governance.interface_index and governance.r6_test_honesty all Passed)

## Dependencies

T002 → T003 → T005/T006 (same file, in sequence) → T007 → T009; T004 after T007; T008 after T007; T010, T011 after T009.

## Parallel examples

T008 (test program) can be drafted beside T005–T007; T011 (CMake) beside T009.

## Implementation strategy

MVP = US1 (both routes, rates). Then US2 (oracle judging and the planted runner).

## Phase 6: Convergence

- [ ] T014 Assert in tests/core_standalone/lab_propose_fuzz_check.cpp that a probe run opens 0 network connections and starts 0 programs (for example a network-access and process-start guard around runProposeFuzz, as the other offline checks use), not only is_mock and usd 0, per SC-004 (partial)

## Gate 4c review (2026-12-25)

- T001 was waived by the lead later the same day; T013 was closed later the same day from the CI full run. RESUME.md was never written, so the unchanged-file check and regex result were not recorded there (the two files are unchanged on main and the feature tests passed in gate 4c).
- T014 open: tests/core_standalone/lab_propose_fuzz_check.cpp has no network or process-start guard (SC-004 partial).

As built for T014 (2026-12-31, branch fix/night-holds): backlog.cap_0069.sc004_propose_fuzz_offline watches the real command
from outside with `mg_repo_check offline-probe watch` (tests/core_standalone/lab_propose_fuzz_offline.cmake): 1 program, 0
connections, 0 listeners. A planted command that starts a second program must be seen. The connection tables are sampled every
few milliseconds, so a connection shorter than that could be missed.
