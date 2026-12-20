# Tasks: README and guide commands tagged with their host and run offline (MG-1856)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [contracts/docs-check-hosts.md](contracts/docs-check-hosts.md)

## Phase 1: Foundational

- [X] T001 Keep each block's fence info words (`mg-verify`, `mg-usage`, `host=`) in the block reader and add the `--host NAME` and `--scope commands` options (scope pages: README.md, docs/guides/quickstart.md, engines.md, ai-composer.md, professional.md) in tools/repo_check/checks/docs_check.cpp

## Phase 2: User Story 1 - Every documented command says where it runs and is run (P1)

Independent test: `docs.documented_commands_run` passes on Windows with 0 defects.

- [X] T002 [US1] Skip run examples whose `host=` list excludes `--host` (counted as blocks for other hosts) and print the scope summary `documented commands: B blocks/C commands run on HOST, O blocks for other hosts; D defects` in tools/repo_check/checks/docs_check.cpp
- [X] T003 [US1] Pass `--host` (from CMAKE_SYSTEM_NAME: Windows, Linux, Darwin -> windows, linux, macos) to docs.check and register `docs.documented_commands_run` (`--only hosts,examples --scope commands`, same tools and environment) in tests/repo_check/batches/r6-277.cmake
- [X] T004 [P] [US1] Tag every run example `host=windows,linux,macos` in README.md, docs/guides/quickstart.md, engines.md and ai-composer.md; turn the engines `aliases --resolve` text block into a run example and the strategies/preview, pipeline and judge synopses into `mg-usage` blocks
- [X] T005 [P] [US1] In docs/guides/professional.md: midi-export synopsis to `mg-usage`; the song-marks exports, score-check and lanes blocks to run examples that first generate a song; `midigenesis studio export` corrected to `midigenesis_ws studio export ... --out daw`

## Phase 3: User Story 2 - A wrong, untagged or online command is refused (P1)

Independent test: `docs.check_negative` detects HOST, UNVERIFIED, USAGE and NETWORK.

- [X] T006 [US2] Add the static `hosts` section (`HOST`, `UNVERIFIED`, `USAGE` over the scope pages) and the `NETWORK` refusal in the examples section (`--endpoint`, `--key-file`, `http://`/`https://` words, `--provider` other than `offline`, `mock...`, `replay...`; not run) in tools/repo_check/checks/docs_check.cpp
- [X] T007 [US2] Add the four planted self-test cases and tag the clean planted README block with `host=windows,linux,macos` in tools/repo_check/checks/docs_check.cpp

## Phase 4: Polish

- [X] T008 Add an honesty entry only if `governance.r6_test_honesty` asks for one (the new test uses the docs.check driver) in tests/r6/end_user_paths/honesty-reasons.json
- [X] T009 Build mg_repo_check and run `docs.documented_commands_run`, `docs.check`, `docs.check_negative`, `governance.(interface_index|r6_test_honesty|cmake_script_policy)`; record results in the hand-back

## Dependencies

T001 -> T002, T006 -> T007; T003 after T002; T004 and T005 are page edits in parallel; T009 last.

## Phase 5: Convergence

- [X] T010 Make the pass pattern of `docs.documented_commands_run` in tests/repo_check/batches/r6-277.cmake require 0 defects: CTest splits the pattern at `;`, so `...other hosts; 0 defects` became two alternatives and a run with defects would pass, per FR-005 (contradicts)
