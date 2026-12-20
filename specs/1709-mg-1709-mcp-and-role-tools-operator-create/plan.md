# Implementation Plan: One plan size limit for MCP and the command line (MG-1709)

**Branch**: `feat/g-docs-mcp` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`midigenesis mgl validate|format` and the MCP tools `mgl.validate|mgl.format` get one shared plan size limit (262144
bytes) and one refusal (`mgl.plan_too_large` plus one message naming the size and the limit). The definition is a small
header in the Qt-free core; the CLI checks the file size before reading, the MCP tools check the byte length of `source`
before parsing. A parity test runs the CLI and the in-process MCP registry on plans at the limit, one byte over, and a
multi-byte plan, and fails when they disagree; a planted one-byte shift of one side must make it fail.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); CMake 3.25 scripts for the test driver
**Primary Dependencies**: mg_core (Qt-free), mg_mcp (tool registry), `midigenesis` CLI
**Storage**: none (plan files in the test's scratch folder)
**Testing**: CTest `backlog.cap_0254.ac02_plan_size_limit_parity` (cmake driver + `mg_core_tests` program)
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged in behaviour
**Project Type**: native desktop/CLI product with an MCP server
**Performance Goals**: size check is O(1) (file size or string length) and runs before parsing
**Constraints**: mg_core stays Qt-free; offline; no output file written on refusal
**Scale/Scope**: 2 CLI subcommands, 2 MCP tools, 1 header, 1 test

## Constitution Check

- I. Native toolchains: C++/CMake only. PASS
- II. Local-first, offline, deterministic: no network; the refusal is deterministic. PASS
- III. Modular engines: shared definition in core, used by CLI and MCP; mg_core links no Qt. PASS
- IV. MIDI correctness: unaffected (no plan content changes). PASS
- V. Proportionate verification: one targeted parity test with a planted negative. PASS
- VI. No unsupported claims: none. PASS
- VII. Provenance/privacy/licence: unaffected. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1709-mg-1709-mcp-and-role-tools-operator-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/plan-size.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/core/plan_size.h      # new: limit, code, message builder (header-only, Qt-free)
src/cli/mgl_cli.cpp                       # validate/format: size check before reading
src/mcp/tools/mgl_tools.cpp               # validate/format: schema bound 1048576, byte check, descriptions
tests/mcp/plan_size_parity.cmake          # new: CLI half of the parity test
tests/mcp/plan_size_parity_check.cpp      # new: MCP half and comparison (mg_core_tests program, links mg_mcp)
tests/mcp/CMakeLists.txt                  # registers backlog.cap_0254.ac02_plan_size_limit_parity
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated (MCP schema bound changed)
```

**Structure Decision**: reuse the MG-3634 parity pattern (cmake driver runs the CLI into a work folder; an in-process
program runs the registry, which applies the input schema exactly like the server, and compares).

## Design

1. `plan_size.h` (namespace `mg::core`): `kMaxPlanBytes = 262144`, `kPlanTooLargeCode = "mgl.plan_too_large"`,
   `planTooLargeMessage(bytes)` returning the FR-003 text, `planSizeRefusal(bytes)` returning the message when
   `bytes > kMaxPlanBytes`.
2. CLI: a helper `checkPlanSize(path, exitCode)` used by `cmdValidate` and `cmdFormat` after the existing file-exists
   check and before `readInput`: it reads the file size through std::filesystem; when over the limit it prints
   `error: <message>` and returns exit 5 (validation). Other subcommands keep the 16 MiB read cap.
3. MCP: `sourceInputSchema(withForm, maxLen)`; validate and format pass 1048576 (the bounded-string ceiling of the schema
   rules), lint keeps 262144. `runValidate` and the format handler call `planSizeRefusal(source.size())` first and return
   `fail(kPlanTooLargeCode, message)`. Descriptions add "Plans over 262144 bytes (256 KiB) are refused with
   mgl.plan_too_large, as on the command line." The `static_assert` on kMaxSourceChars becomes one on kMaxPlanBytes.
4. Test: the driver writes `at-limit.mgl` (a valid small plan padded with comment lines to exactly 262144 bytes),
   `over-limit.mgl` (the same plus one byte), and `multibyte.mgl` (comment lines of 3-byte characters, 262146 bytes,
   87382 characters), runs `mgl validate` and `mgl format` on each, then runs
   `plan_size_parity_check <work>`. The program sends the same file bytes to both tools, and checks per case:
   refused on CLI == refused on MCP; refused cases have CLI message == MCP message == `planTooLargeMessage(size)`; the
   at-limit case is not refused for size on either side. `--plant cli|mcp` compares against a limit shifted by one byte
   on one side and must report a mismatch (the self-check proves the comparison can fail).
5. Governance: regenerate the interface index (MCP tool schema changed), check MODE=check prints 0 defects. The new test
   passes on PASS_REGULAR_EXPRESSION with a new driver program, so add a reviewed `honesty-reasons.json` entry and run
   `mg_repo_check test-honesty`.

## Complexity Tracking

None.
