# Implementation Plan: CLI sends run until the CLI account's weekly usage reaches 100% (MG-3907)

**Branch**: `feat/cli-weekly-to-100` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3907-mg-3907-cli-weekly-to-100/spec.md`

## Summary

Move the fixed weekly stop of the Claude Code CLI route from 79% to 100% (owner amendment 2026-12-22, decisions 338 and
341). One constant (`kCliWeeklyStopPercent` in the Qt-free send guard header) already drives both decisions, the studio
send guard (`decideSend`) and the factory run guard (`checkUsage` in factory_run.cpp); the change sets it to 100 and
rewrites every message, help line, panel label, preview text and doc that names 79%. Tests that planted 79% as a stop
now plant 78/79/95/99 as sends and 100 as the stop. A new Qt test program `factory_parallel_processes` (CTest
`factory.parallel_processes`) starts N concurrent `midigenesis_ws factory run` processes over the fake Claude program
and checks every run folder.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets), CMake 3.25+

**Primary Dependencies**: mg_core (Qt-free send guard and factory runner), mg_qtsupport (studio CLI route), Qt 6 Widgets
(settings panel, send preview, factory ask view), Qt 6 Core/Test (process-level tests)

**Storage**: run folders on disk (plan.json, consent, cells/NNN/attempt-K/record.json, usage-log.jsonl)

**Testing**: CTest; Qt-free checks in mg_core_tests (`core.cli_send_guard`, `core.factory_run`), Qt programs in
mg_qt_tests and mg_studio_tests (`cli.factory_auto_usage`, `test_claude_cli_studio_route`, `test_proof_d_cases`,
`test_factory_ask`, `test_cli_send_preview`, new `factory.parallel_processes`), all over the fake Claude program (`fake_claude_cli` in mg_core_tests)

**Target Platform**: Windows x64 (record), Linux and macOS (CI)

**Project Type**: desktop app + CLI

**Performance Goals**: the parallel test with N = 5 finishes well inside its CTest timeout; N = 20 is added when N = 5
takes under 15 s (spec clarification)

**Constraints**: mg_core stays Qt-free; no test reaches `claude` or a provider; refusal codes and exit codes unchanged

**Scale/Scope**: about 10 source files, 6 test files, 2 docs; one new test program

## Constitution Check

- I. Native toolchains: no build change beyond one test registration. PASS.
- II. Offline core: the guard stays in mg_core with no Qt or network. PASS.
- III. Optional integrations: the CLI route stays opt-in with consent; only the threshold changes, on the owner's
  amendment recorded in CLAUDE.md (17663a2244). No silent fallback, switch or resend is added. PASS.
- V. Proportionate verification: focused guard, factory and GUI tests plus the new parallel test; the batch gate runs
  the product guards. PASS.
- VI. Honest claims: tests use the fake, which is never evidence. PASS.
- VII. Privacy: the parallel test keeps the credential-variable removal of the existing factory tests; no secrets logged.
  PASS.
- Workflow: full Spec Kit; gated spec folders (3588, 3656, 3662, 3769) are not edited (CLAUDE.md lesson). PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3907-mg-3907-cli-weekly-to-100/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/weekly-stop.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/cli_send_guard.h        kCliWeeklyStopPercent = 100.0, comments
src/ai/cli_send_guard.cpp                      session-stop and stop messages name 100%
src/ai/factory/factory_run.cpp                 factory stop message names 100%
src/cli/factory_batch_cli.cpp                  help line (the guard line prints the constant)
src/gui/cli_route_settings_panel.cpp           "100% (fixed)"
src/gui/cli_send_preview.cpp                   "stop at 100% weekly"
src/gui/factory_ask_view.cpp                   prints the constant (no edit expected)
src/qt/cli_studio_route.cpp                    consent wording "stops at 100% of the week"
docs/cli/README.md, docs/lab/engineering/proof-d-how-to-test.md
tests/core_standalone/cli_send_guard_check.cpp, tests/core_standalone/factory_run_check.cpp
tests/cli/factory/test_factory_auto_usage.cpp, tests/qt/test_claude_cli_studio_route.cpp
tests/gui/test_proof_d_cases.cpp, tests/gui/test_factory_ask.cpp, tests/fixtures/claude_cli/usage_week*.txt
tests/cli/factory/test_factory_parallel_processes.cpp (new), tests/cli/CMakeLists.txt (registration)
tests/r6/end_user_paths/honesty-reasons.json, tests/governance/gate_core_step/core-step-dropped-tests.tsv (if needed)
```

**Structure Decision**: edit in place; the new test lives beside the other factory CLI tests and reuses their pattern.

## Design notes

- The constant stays a fixed `inline constexpr double`; a reading is valid only in 0..100, so `>= 100` means exactly a
  full account.
- Messages: session stop "Claude Code sends are stopped for this session by the 100% weekly limit (the account has
  nothing left); enter a new reading below 100% to continue"; stop "weekly usage is P (source), at or above the 100%
  stop; Claude Code sends stop for this session"; factory "weekly usage is at or above the 100% stop; the run stops".
- Fixture `tests/fixtures/claude_cli/usage_week79.txt`: check its readers; if it plants a stop, add a 100% fixture and
  point the stop case at it, keeping the 79% fixture as a "sends" case.
- Parallel test: per run k, its own pool (two cells titled `P<k>-1`, `P<k>-2` with distinct briefs), its own run
  folder, its own FAKE_CLAUDE_RECORD file; `factory plan` and `factory consent` run serially first, then N `factory run
  --auto-usage --fake-claude` processes start together with a planted usage report at 99% weekly (so the run also proves
  the new stop). After all finish: exit 0, `run done`, cells/001..002 each with attempt-1 record in state `replied`,
  record `title` and `request_sha256` matching that run's plan, route_actual `cli`, no foreign title anywhere in the
  folder, every JSON file parses, each fake record file exists. N = 20 is decided from the measured N = 5 time
  (research.md).
