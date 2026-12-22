# Implementation Plan: A safety stop by Claude is named and never sent again unchanged (MG-4119)

**Branch**: `feat/mg-4119-safety-stop` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4119-mg-4119-cli-safety-stop-named/spec.md`

## Summary

The Claude Code stream reader names a result with is_error true and stop_reason `refusal` `cli.safety_stop` (kind
refusal, not retryable), after the isolation, key, model-swap and usage-limit rules and before every other error rule. It
records a `safety_stop` block (category from the system event, stop and end reason, Claude Code's count, retry messages).
Claude Code's retry message (`isSynthetic` with `refusal_retry`) is no longer a continuation, so the factory's watcher
lets Claude Code finish and the continuation signs ignore it. The factory classifies the safety stop first (class
`safety_stop`, held, no halt, not counted for repeated errors), keeps text that came as incomplete `reply.txt`, refuses a
rerun of such a cell (new or old record, decided by the stream), counts it as refused in status and names old records.
`factory post` refuses the class. The studio needs no code change: its verb panel already drops the request after a
failed send; a test pins that.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Qt-free) for the stream reader, the factory and post; Qt 6 only in src/qt (the process
watcher) and src/gui (verb panel)
**Storage**: run folders (record.json, stream.jsonl, reply.txt); records are never rewritten
**Testing**: CTest: test_claude_cli_stream (Qt test of the reader), core.factory_run (mg_core_tests check),
cli.factory_cli_route (fake Claude Code through midigenesis_ws), a studio verb panel test (mg_studio_tests)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop studio plus CLI
**Performance Goals**: none new (one more line check per stream line in the watcher, string search first)
**Constraints**: mg_core stays Qt-free; no real Claude Code, fakes only; fixtures made up; no resend by itself
**Scale/Scope**: about 8 source files, 4 test files, 4 fixtures, docs/cli/README.md

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, offline, deterministic core: the reader and factory stay in mg_core, no network; no automatic resend.
  PASS
- III Safe optional integrations: Claude Code stays an announced opt-in backend; a stop is never retried by MidiGenesis.
  PASS
- IV Verified MIDI correctness: no MIDI change; safety-stopped text is never filed as a song. PASS
- V Proportionate verification: targeted tests plus planted faults (rule order, retry line as continuation). PASS
- VI Honest quality: the record names what happened; old records are named, not rewritten. PASS
- VII Provenance and privacy: fixtures are made up; the real streams are read for their shape only and never copied;
  Claude Code's explanation text is not copied into records. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4119-mg-4119-cli-safety-stop-named/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/safety-stop.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        CliStreamRecord: safety fields
src/ai/provider/claude_cli_stream.cpp      cliSyntheticUserLine, parseCliStream order, streamRecordJson
src/qt/claude_cli.cpp                      watcher: unchanged call, behaviour follows cliSyntheticUserLine
src/ai/factory/factory_join.cpp            streamFacts: retry line is no cut, no synthetic sign
src/ai/factory/factory_run.cpp             classify, record block, text kept, rerun refusal, oldSafetyStop()
src/ai/factory/factory_cells.cpp           status count and the old-name note
src/orchestration/factory_post.cpp         class safety_stop refused as incomplete
docs/cli/README.md                         the new code, class and refusal
tests/fixtures/claude_cli/                 safety_stop*.jsonl (made up)
tests/qt/test_claude_cli_stream.cpp        reader cases
tests/core_standalone/factory_run_check.cpp factory cases
tests/cli/factory/test_factory_cli_route.cpp run, rerun, interleave, status, post through the CLI
tests/gui/test_ai_verbs_gui.cpp            studio verb panel after a safety stop
```

**Structure Decision**: existing files only; no new library or target.

## Complexity Tracking

None.
