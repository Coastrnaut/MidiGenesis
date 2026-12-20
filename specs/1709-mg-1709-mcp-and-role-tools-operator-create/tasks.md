# Tasks: One plan size limit for MCP and the command line (MG-1709)

**Input**: Design documents from `specs/1709-mg-1709-mcp-and-role-tools-operator-create/`
**Tests**: requested by the spec (FR-008: `backlog.cap_0254.ac02_plan_size_limit_parity`).

## Phase 1: Setup

- [ ] T001 Confirm no other MGL plan size constant must change: list the users of `kMaxSourceChars` in src/mcp/tools/mgl_tools.cpp and of `kMaxInputBytes` in src/cli/mgl_cli.cpp, and record in the commit that only validate and format move to the shared limit

## Phase 2: Foundational

- [ ] T002 Create the header-only, Qt-free definition in include/midigenesis/core/plan_size.h: `kMaxPlanBytes = 262144`, `kPlanTooLargeCode = "mgl.plan_too_large"`, `planTooLargeMessage(bytes)` returning exactly "the MGL plan is N bytes; the limit is 262144 bytes (256 KiB); shorten the plan or split it into sections", and `planSizeRefusal(bytes)` returning that message only when bytes > 262144

## Phase 3: User Story 1 - The same large plan gets the same answer on both paths (P1)

**Goal**: both paths accept at 262144 bytes and refuse at 262145 with the same message.
**Independent test**: `ctest -R "^backlog\.cap_0254\.ac02_plan_size_limit_parity$"`.

- [ ] T003 [P] [US1] In src/cli/mgl_cli.cpp add a plan size check used by `cmdValidate` and `cmdFormat` (every form: print, --check, --out) before reading the plan: the file size from std::filesystem; over the limit print `error: <message>` on stderr, write nothing, return exit 5
- [ ] T004 [P] [US1] In src/mcp/tools/mgl_tools.cpp give `sourceInputSchema` a bound parameter (validate and format 1048576, lint keeps 262144), check `planSizeRefusal(source.size())` first in `runValidate` and the format handler returning `fail(kPlanTooLargeCode, message)`, state the 262144-byte limit in both descriptions, and replace the `kMaxSourceChars` static_assert with one on the shared limit
- [ ] T005 [US1] Create tests/mcp/plan_size_parity.cmake: write at-limit.mgl (a valid plan padded with comment lines to exactly 262144 bytes), over-limit.mgl (262145 bytes) and multibyte.mgl (3-byte characters, 262146 bytes), run `midigenesis mgl validate` and `mgl format` on each into WORK (.out/.err/.rc), then run `plan_size_parity_check` through mg_core_tests and fail on a non-zero exit
- [ ] T006 [US1] Create tests/mcp/plan_size_parity_check.cpp (mg_core_tests program, links mg_mcp): call `mgl.validate` and `mgl.format` through `builtinRegistry().call` with the same file bytes; per case require refused-on-CLI == refused-on-MCP, refused messages equal on both paths and equal to `planTooLargeMessage(size)`, CLI exit 5 with empty stdout; at-limit not refused for size; then the planted checks (one side's limit shifted by one byte) must each report a mismatch; print `plan_size_parity_check: OK (3 cases, 12 calls, planted mismatches caught 2/2)`
- [ ] T007 [US1] Register the program and the test `backlog.cap_0254.ac02_plan_size_limit_parity` in tests/mcp/CMakeLists.txt (PASS_REGULAR_EXPRESSION on the OK line, TIMEOUT 300)

## Phase 4: Polish and governance

- [ ] T008 Add a reviewed entry (id, programs, reason) for the new test to tests/r6/end_user_paths/honesty-reasons.json and run `mg_repo_check test-honesty` (must print "test honesty: OK")
- [ ] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (MODE=write) and confirm MODE=check prints "0 defects"
- [ ] T010 Build `midigenesis`, `mg_core_tests`, `midigenesis_mcp` and `mg_repo_check` through the build token and run the targeted tests: the new test, `^mcp\.`, `^mgl\.` CLI tests touching validate/format, and `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 → T002 → (T003 ∥ T004) → T005 → T006 → T007 → T008 → T009 → T010.

## Parallel example

T003 (CLI) and T004 (MCP) touch different files and can be written together after T002.

## Implementation strategy

One story: MVP is the whole feature (T002-T007); T008-T010 keep governance green.
