# Implementation Plan: A paid answer survives every way song create and provider send end

**Branch**: `feat/mg-4363-paid-answer-survives` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4363-mg-4363-paid-answer-survives/spec.md`

## Summary

The studio command runner and the request runner each own one holder of arrived replies, declared before their try.
Invocation points at it. The one-call dispatch records every delivered reply that has text into it right after the
send. Handlers mark a reply as in the result (provider send's `reply`, or song create's `received` after an announced
fallback) or as kept (song create, once the flow record reaches the plan step with a model plan; the draft branch is
recorded). The output step shows every reply that is neither in the result nor kept, the catch blocks included, and then
checks standard output. provider send checks its `--out` place before the send. song create's resume rule refuses a plan
request whose stored model plan the flow never took up. The holder replaces MG-4205's `Invocation::cutReply` and
`withCutReply`; MG-4205's object and marker lines stay byte for byte, with `usable` added.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; GCC/Clang on the Linux and macOS development platforms)

**Primary Dependencies**: mg_studio_cli (src/cli/studio), mg_core. No Qt in the changed files; the album panel only
calls executeRequest and is not changed.

**Storage**: the song workspace store (budget ledger, flow record, plan attempts); no new table or field. The raw text is
held only in memory.

**Testing**: CTest, `mg_core_tests mg4363_paid_answer_check <mode>` (core.mg4363.*, five modes), plus MG-4205's
core.mg4205.cut_reply and the song flow modes core.r6_studio_song_flow and core.r6_studio_song_fallback_announced

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: command-line tool (the `studio` command family of midigenesis_ws and midigenesis)

**Performance Goals**: none new. The sweep test runs every store write of two commands: about 4 x W runs, with W about
10-20.

**Constraints**: zero outbound connections in tests (mock provider); no raw reply text in any file or record; the
existing exit-code table

**Scale/Scope**: about 5 source files (studio_core.cpp/.h, studio_provider.cpp/.h, studio_song.cpp), 1 test file, and 1
test expectation of MG-4205 that an amendment changes

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: C++ and CMake only; no new platform code. PASS.
- II. Local-first, offline, deterministic core: mg_core is not touched, and the CLI layer gains no connection. Tests use
  the mock provider. PASS.
- III. Modular engines, safe optional integrations: no silent fallback (the announced fallback stays), no automatic
  resend (FR-010, FR-012), consent and budget untouched. PASS.
- IV. MIDI correctness: no MIDI path changes. PASS.
- V. Proportionate, honest verification: each path has a test with a named planted fault. The tests were written first
  and are expected red on today's code (commit b1f0d337f2; not built yet). PASS.
- VI. No unsupported claims: the false message "nothing further was written" after a send goes (FR-005). PASS.
- VII. Provenance, privacy: the raw text is never stored (MG-4131 FR-014). The run file stays content-free, and nothing
  goes to standard error. PASS.
- Studio 2.0 durable composition: the resume rule is tightened, not loosened (FR-010); no competing score. PASS.

Post-design re-check (after Phase 1): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4363-mg-4363-paid-answer-survives/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── studio-output.md
├── checklists/
│   └── requirements.md
└── tasks.md             # /speckit-tasks
```

Also `specs/4205-mg-4205-cut-reply-is-named-by-song-create/amendments/001.md`, which records that the prose expectation
changes (FR-008).

### Source Code (repository root)

```text
src/cli/studio/
├── studio_core.h          # ArrivedReplies; Invocation::arrived; Invocation::checkOutputPlace
├── studio_core.cpp        # run(), executeRequest(), emit(): the holder, the catch blocks, the standard output check
├── studio_provider.h/.cpp # dispatchProvider records; cmdProviderSend: --out checked before the send, failed write
└── studio_song.cpp        # cmdSongCreate: kept after the plan step; the resume rule (FR-010); prose shown
tests/cli/studio/song/
├── paid_answer_check.cpp  # core.mg4363.* (written first)
└── song_flow_check.cpp    # MG-4205's prose expectation (amendment 001)
tests/core/CMakeLists.txt  # the five core.mg4363.* tests
```

**Structure Decision**: the existing studio CLI layout; no new source file (the holder lives in studio_core.h/.cpp).

## Design

1. **Holder** (data-model.md): `ArrivedReplies` holds one `ArrivedReply` per delivered reply with text (text, stop
   reason, bytes, SHA-256, turn, usable, kind cut/prose/whole, inResult) and `keptDraft`. `received()` gives the last
   unaccounted reply as MG-4205's object plus `usable`, `earlier()` gives the ones before it, and `blocks()` gives the
   marker lines.
2. **Record**: `dispatchProvider` records into `inv.arrived` as soon as `p.provider->send(req)` returns with text,
   before the settle, so nothing after the send can lose it. It records only when the handler has switched recording
   on (`ArrivedReplies::on`, set by song create and provider send), so the album bible and other dispatch users are
   unchanged (spec Clarifications). The turn is the number of replies already recorded.
3. **Mark**: provider send marks its reply inResult when it returns it as `reply`. song create marks every reply kept,
   with the draft, once `saveRec("plan")` has succeeded with a model plan. After an announced fallback it leaves the
   reply unmarked, so the runner puts it into whichever result the command ends with (the fallback's own result, or a
   later error's, as in MG-4205's cut-later case).
4. **Show** (`emit`): on an error, when the result is an object or absent, `received` and `received_earlier` are set
   from the holder. This replaces MG-4205's `withCutReply`; the object is the same plus `usable`. Without `--json` the
   blocks go to standard output in turn order. When the replies are kept, the result gets `draft` (json), or standard
   error gets one sentence that names the draft (plain). On a success, replies that are neither inResult nor kept are
   added as `received` too (an announced fallback after a prose reply).
5. **Catch blocks** in `run()` and `executeRequest()`: when the holder has a reply, they emit with it and with the
   message of FR-005; otherwise today's message.
6. **Standard output** (`emit`): after writing, call `out.flush()`. If the stream failed, write the FR-011 sentence to
   standard error and return exit 3 (`studio.io.stdout`, through the `studio.io.` rule of `exitCodeFor`).
7. **`--out`** (provider send): `Invocation::checkOutputPlace(path)` makes `writeOutput`'s three checks (inside the
   project, an existing file without `--overwrite`, a missing folder), and `writeOutput` calls it. provider send calls it
   before the send and appends "Nothing was sent". After the send, a failed write returns `studio.io.output` and names
   the file. The reply stays unaccounted, so emit shows it. The run file's save takes `Host::exportFaults.manifestSave`
   as its test switch.
8. **Prose**: dispatch already keeps the text for `malformed_reply` (`keepReceived`). With the holder it is recorded as
   kind prose, `usable: false`. song create and provider send drop their own MG-4205 branches that keep the text only for
   `cut`.
9. **Resume** (FR-010): when the flow's attempt has a stored result with status proposed but the flow record has not
   reached the plan step, a rerun is refused as `studio.song.uncertain` unless `--abandon-uncertain` is given. The
   message names that option.

## Risks and checks

- Registered experiment readers: scripts/experiments (e14, e15, e36, e42, e65) call song create and provider send and
  read their success output. Success output changes only in one case: an announced fallback after a text reply that was
  not a cut. Before the build, read their mock scripts. If any golden or registered output moves, stop that part and
  tell the lead.
- The MCP and studio-script envelopes carry the same `received`. The catalog's output schemas of provider send and song
  create gain `usable` and `received_earlier`; the lead regenerates the CLI reference and the command catalog.

## Complexity Tracking

No constitution violations.
