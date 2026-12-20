# Tasks: CLI backend disables Claude Code built-in plugins in headless calls (MG-3768)

**Input**: Design documents from `specs/3768-mg-3768-cli-builtin-plugins-off/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/settings-text.md

## Phase 1: Setup

- [X] T001 Confirm the branch is current with main and the only `--settings` producers are the files listed in plan.md (`git grep disableAllHooks -- src tests`)

## Phase 2: Foundational

- [X] T002 Declare `cliBuiltinPlugins()` (name plus first-seen CLI version, ordered by version then name) and `cliSettingsJson()` in include/midigenesis/ai/claude_cli.h with a comment that a new CLI version can add names
- [X] T003 Define the versioned list (names match `[a-z0-9-]+`, no duplicates; 2.1.332: cc-plugin-agents-md, cc-plugin-plugin-authoring, cc-plugin-privacy; 2.1.353: cc-plugin-flag, cc-plugin-flag-gate, cc-plugin-verbs) and build the compact settings text from it in src/ai/provider/claude_cli_args.cpp

## Phase 3: User Story 1 - A CLI cell starts with no built-in plugin loaded (P1)

**Independent test**: the built command line's `--settings` value equals contracts/settings-text.md.

- [X] T004 [US1] Pass `cliSettingsJson()` after `--settings` in buildCliArgs in src/ai/provider/claude_cli_args.cpp (no other argument changes)
- [X] T005 [P] [US1] Update the `--settings` purpose text to name enabledPlugins in src/ai/provider/claude_cli_flags.cpp
- [X] T006 [US1] Update the pinned argument head to use `cliSettingsJson()` and add a settings-text test (exact contract text, six names false, disableAllHooks true, prompt still 15 stdin bytes and absent from argv) in tests/qt/test_claude_cli_invoker.cpp

## Phase 4: User Story 2 - The void rule keeps protecting the arm (P1)

- [X] T007 [US2] Keep the stream void rule "plugins" unchanged in src/ai/provider/claude_cli_stream.cpp and confirm the planted case `void_plugins.jsonl` in tests/qt/test_claude_cli_stream.cpp still voids with rule plugins (AC-1)

## Phase 5: User Story 3 - The flag change is recorded, nothing else is touched (P2)

- [X] T008 [P] [US3] Record `--settings <cliSettingsJson()>` in the studio provider's isolation flags in src/qt/claude_cli_provider.cpp
- [X] T009 [P] [US3] Use `cliSettingsJson()` in cliIsolationFlagText and cliLoopExtraArgs in tests/tools/real_validation.cpp
- [X] T010 [US3] Confirm no code writes a Claude Code settings file or runs `claude plugin` (`git grep -n "plugin disable\|settings.json" -- src`) (AC-3)

## Phase 6: Polish

- [X] T011 Build the CLI test targets and run `ctest -R "claude_cli|real_validation_cli|provider_factory"` through the test token, then `ctest --preset agent-ninja-product` once
- [X] T012 Merge main, rerun the targeted tests, and record results in the report (main 3ab6840d59 merged: ledger and plan text only, no code, so the 12/12 targeted results stand; agent-ninja-product skipped on the lead's instruction, the batch gate runs the product guards)

## Dependencies

T002 → T003 → T004..T009 → T010 → T011 → T012. US1, US2 and US3 are independent after Phase 2.

## Parallel examples

T005, T008 and T009 touch different files and can run together after T003.

## Implementation strategy

MVP is US1 (T002-T006); US2 is a no-change confirmation; US3 makes the records match.
