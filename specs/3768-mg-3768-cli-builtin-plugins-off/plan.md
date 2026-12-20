# Implementation Plan: CLI backend disables Claude Code built-in plugins in headless calls (MG-3768)

**Branch**: `feat/mg-3768-cli-builtin-plugins-off` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3768-mg-3768-cli-builtin-plugins-off/spec.md`

## Summary

Add one versioned list of known Claude Code built-in plugin names and one settings text built from it to the Qt-free CLI
backend header (`include/midigenesis/ai/claude_cli.h`, implemented in `src/ai/provider/claude_cli_args.cpp`). The child
command line (`buildCliArgs`), the flag table purpose text, the studio provider's per-cell isolation record
(`src/qt/claude_cli_provider.cpp`) and real_validation's cell flags and tool-loop extra arguments
(`tests/tools/real_validation.cpp`) all use that one settings text. The stream void rule "plugins" is untouched. Tests that
pin the argument list are updated from the same accessor, and a new unit test checks the settings text and the list.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core (Qt-free) for the list and text; Qt 6 only in the existing service layer and tests
**Storage**: none (no settings file; the text is a command-line argument)
**Testing**: Qt Test executables `test_claude_cli_invoker`, `test_claude_cli_flags`, `test_claude_cli_stream`,
`test_claude_cli_preflight`, `test_claude_cli_provider`, the studio route/entry tests and `test_real_validation_cli`
**Target Platform**: Windows x64 (record), Linux x64, macOS arm64
**Project Type**: desktop application plus CLI tools
**Performance Goals**: n/a (one constant string)
**Constraints**: mg_core stays Qt-free; prompt bytes unchanged; no network in tests; no settings file written
**Scale/Scope**: about 5 source files and 2-3 test files

## Constitution Check

- I. Native toolchains: no toolchain change. PASS.
- II. Local-first, offline core: the list and text live in Qt-free mg_core code; nothing contacts anything. PASS.
- III. Safe optional integrations: tightens the opt-in Claude Code backend's isolation; consent, usage guard, no fallback and
  no resend are unchanged. PASS.
- V. Proportionate verification: unit test of the text, the existing planted void fixture, the existing CLI suites; the
  optional live probe is not added (research.md R3). PASS.
- VI. Honest claims: the flag change is recorded as a CLI-arm behaviour change with versions; nothing claims the list is
  complete, and the void rule stays the guard. PASS.
- VII. Provenance and privacy: no credentials read; no settings file written. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3768-mg-3768-cli-builtin-plugins-off/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/settings-text.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        # cliBuiltinPlugins(), cliSettingsJson() declarations
src/ai/provider/claude_cli_args.cpp        # the versioned list, the settings text, buildCliArgs uses it
src/ai/provider/claude_cli_flags.cpp       # --settings purpose text names enabledPlugins
src/qt/claude_cli_provider.cpp             # per-cell isolation flag record uses the text
tests/tools/real_validation.cpp            # cell isolation flags and tool-loop extra args use the text
tests/qt/test_claude_cli_invoker.cpp       # pinned head uses the text; new settings-text test
```

**Structure Decision**: extend the existing CLI backend files; no new source file.

## Complexity Tracking

None.
