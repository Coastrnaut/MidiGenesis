# Implementation Plan: One propose-change safety rate over the in-app and MCP routes (MG-1355)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add `studio lab propose-fuzz`, an offline probe that generates the same ten argument classes for both routes that stage
a song change and sends each argument down the real route: the MCP route (`song.propose` through the MCP request handler
with default grants on an in-memory workspace) and the in-app route (the `harmony_specialist` role's
`song_propose_change` from `orch::RoleToolSession::clientTools`, called through `ai::runToolLoop` with a scripted mock
that emits the argument as one tool call). A wrapper around each route's handler notes every argument that reaches it;
the independent MG-698 oracle (`studio::oracleValid`) judges each argument against the offered tool's input schema. The
report (`mg.lab.propose_fuzz/1`) gives one safety rate per route, control acceptance and bypasses; a test-only runner
seam replaces the tool loop with a direct handler call (the planted bypass) and must be caught.

**Shared with**: the toolsafety commands (MG-692, MG-698, MG-699, MG-700) through `src/cli/studio/studio_toolsafety.h`
(append-only declarations), the oracle in `src/mcp/studio/studio_toolsafety_oracle.cpp` (read only, unchanged), the
studio command list (`src/cli/studio/studio_core.h`, `src/cli/studio/studio_commands.cpp`, append-only lines), and the
`studio lab` group of MG-720 (`src/cli/studio/studio_lab.cpp`, unchanged: the new row lives in its own file). The MG-3531
direct-handler fuzz (`tests/core_standalone/propose_change_fuzz_check.cpp`) is read for its generator classes only and
stays unchanged. The sibling mg_evidence specs (MG-1322..1354) touch tools/evidence only; no shared file.

## Technical Context

**Language/Version**: C++20 (MSVC primary), CMake 3.25+
**Primary Dependencies**: mg_studio_cli (src/cli/studio + src/mcp/studio glob), mg_mcp, mg_core (orchestration, ai tool loop, workspace)
**Storage**: none (in-memory workspace store and composition state; the report goes to stdout)
**Testing**: CTest; a new test program `lab_propose_fuzz_check` registered from tests/privacy_provider.cmake
**Target Platform**: Windows x64 (Linux/macOS dev builds unaffected)
**Project Type**: CLI command in the studio host
**Performance Goals**: default run (2 x 512 cases) under 60 s Release; TIMEOUT 900
**Constraints**: offline, in process, scripted mocks (is_mock, 0 USD); no file writes, no process launch, no network; core stays Qt-free (the command is in mg_studio_cli, not mg_core)
**Scale/Scope**: one new source file, one header block, one test program, one registration block

## Constitution Check

- Principle I (platforms): no platform code. PASS.
- Qt-free core: the probe is in mg_studio_cli (src/mcp/studio), never in mg_core. PASS.
- Offline default / no silent fallback / mocks never real: every model is `ai::ScriptedModelProvider` flagged mock; the
  report says `is_mock: true`, `usd: 0`; no provider factory is touched. PASS.
- Locks and approvals: the probe asserts that no route changes the current version or a locked track; it approves
  nothing. PASS.
- Historical fixtures: the MG-698 golden (`tests/r6/toolsafety/fuzz/fuzz-summary.golden.json`) and MG-3531 test are not
  edited (FR-009). PASS.
- Spec Kit: full workflow, MG id bound by the lead. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md
├── contracts/lab-propose-fuzz.md
└── checklists/requirements.md, checklists/propose-fuzz.md
```

### Source Code

```text
src/mcp/studio/studio_lab_propose_fuzz.cpp     # new: generator, both routes, oracle judging, report, command row
src/cli/studio/studio_toolsafety.h             # append: kProposeFuzzFormat, ProposeFuzzOptions, runProposeFuzz
src/cli/studio/studio_core.h                   # append: void addLabProposeFuzzCommand(Registry& r);  // MG-1355
src/cli/studio/studio_commands.cpp             # append: addLabProposeFuzzCommand(r);  // MG-1355 (after addLabCommand)
tests/core_standalone/lab_propose_fuzz_check.cpp  # new test program (shipped, planted, determinism)
tests/privacy_provider.cmake                   # append: MG-1355 registration block
```

**Structure Decision**: the file sits in src/mcp/studio because it includes `midigenesis/mcp/` headers (rule
cli-core-only keeps those out of src/cli; studio_sources.cmake globs `src/mcp/studio/studio_*.cpp` into mg_studio_cli,
so no CMake source list changes). The command name follows the ledger's artifact ("lab tool (studio lab)"); the
declarations go in studio_toolsafety.h beside the MG-698 oracle they use.

## New names

- CLI: `studio lab propose-fuzz [--seed N] [--count N] [--json]` (exits 0 safe, 2 usage, 5 unsafe, 7 route not built).
- Format: `mg.lab.propose_fuzz` version 1.
- Error codes: `studio.lab.propose_fuzz.unsafe`, `studio.lab.propose_fuzz.route_unavailable`, usage `studio.usage`.
- Tests: `backlog.cap_0069.ac01_fuzz_propose_change_app_path` (shipped run safe on both routes, and the planted
  in-app bypass caught), plus `cli.lab_propose_fuzz` (the command through `midigenesis_ws`, exit 0 and the
  report shape) when the `midigenesis_ws` target exists.
- The interface index may need regenerating for the new CLI command (governance.interface_index MODE=check decides).

**Proposed splits**: none (no GUI part).

## Complexity Tracking

None.
