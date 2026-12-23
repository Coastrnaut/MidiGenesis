# Implementation Plan: A plan cut off at the output limit is reported as cut by song create and provider send

**Branch**: `fix/cut-reply-named` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4205-mg-4205-cut-reply-is-named-by-song-create/spec.md`

## Summary

The one-call dispatch of the studio commands (`dispatchProvider`, src/cli/studio/studio_provider.cpp) never reads a
reply's stop reason, so a whole JSON plan that stopped at the output limit passes as finished, and a correct plan inside
one code fence is refused as "not a JSON object". The fix reads the stop reason right after the send: it is named in the
run record (`stop_reason`, `stop_reason_raw`), a `max_tokens` reply (or a provider failure `response.truncated`) is
refused as `studio.provider.reply_cut` (outcome `cut`) before any check of its text, and the received text goes back to
the caller through a new optional out-parameter, never into the run record. Exactly one code fence around a JSON object
is taken off and named (`fence_removed`). `studio song create` names each reply turn in `plan.replies`, keeps a cut reply
as `received` in its result (returned once; the flow record keeps only its facts as `cut_reply`, never the text), and lets `--fallback offline` follow a cut as it
follows a provider failure. `studio provider send` names the stop reason in its result and run file and returns
`received` with the cut error.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux, AppleClang on macOS)

**Primary Dependencies**: mg_studio_cli (Qt-free), mg_core (`ai::StructuredResponse`, `ai::StopReason`,
`ai::stopReasonName`, the mock provider's authored replies)

**Storage**: the draft's flow record in the workspace (song create); the run file of `--out` (content-free)

**Testing**: CTest; a new mode `cut` of tests/cli/studio/song/song_flow_check.cpp, registered as `core.mg4205.cut_reply`
(in-memory workspaces, scripted mock replies with a per-reply `stop_reason`); existing core.r6_studio_song_flow,
core.r6_studio_song_fallback_announced and the provider suites as regression guards

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: CLI (studio command line) over a Qt-free core

**Performance Goals**: none beyond today's (one provider call per turn)

**Constraints**: no new provider call, no resend or continuation, no change to consent, budget or settlement; the run
record stays content-free; no MGL schema or grammar change; no new MCP tool

**Scale/Scope**: two source files (studio_provider.cpp/.h, studio_song.cpp), one test file, one CMake registration,
the provider send catalog output, the CLI guide

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: C++ and CMake only; no new tool or language. Pass.
- **II. Local-first, offline, deterministic core**: no network code; only the mock and replay providers run on this
  path; offline stays the default; no silent fallback (the fallback after a cut needs `--fallback offline` and is
  announced). mg_core gains nothing; the change is in mg_studio_cli, which does not link Qt. Pass.
- **III. Modular engines and safe optional integrations**: one call per turn, no resend, no switch to another provider;
  consent and budget run before the send exactly as today; a cut reply was delivered, so it is settled as completed and
  charged. Pass.
- **IV. Verified MIDI correctness**: no MIDI or MGL change. Pass (not affected).
- **V. Proportionate, honest verification**: each AC gets a test on the user's way (the `studio` command line through
  `st::run`) with a planted fault named in the test. Pass.
- **VI. Honest quality claims**: a cut plan is no longer counted as a finished model plan. Pass.
- **VII. Provenance, privacy**: the received text is returned once in the command result and never stored in the song
  (MG-4131 FR-014);
  the run record and logs keep only the stop reason, size and SHA-256. Pass.

Post-design re-check (after Phase 1): unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/4205-mg-4205-cut-reply-is-named-by-song-create/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── cut-reply.md
├── checklists/
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
src/cli/studio/
├── studio_provider.h     # dispatchProvider: optional out-parameter for the received text
├── studio_provider.cpp   # stop reason, cut refusal, one-fence read; provider send result and error result
└── studio_song.cpp       # plan.replies, received / cut_reply, fallback after a cut, failure kind
tests/cli/studio/song/
└── song_flow_check.cpp   # mode `cut`
tests/core/CMakeLists.txt # core.mg4205.cut_reply
docs/cli/README.md        # reply_cut, stop_reason, fence_removed
```

**Structure Decision**: the fix stays in the shared dispatch so every caller (song create, provider send, album bible)
gets the same cut refusal; only the two named commands add the received text to their results.

## Complexity Tracking

No constitution violation; nothing to justify.
