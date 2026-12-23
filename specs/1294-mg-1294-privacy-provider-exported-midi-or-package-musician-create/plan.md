# Implementation Plan: Realising a score to MIDI never contacts a provider (MG-1294)

**Branch**: `feat/spec-ahead-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1294-mg-1294-privacy-provider-exported-midi-or-package-musician-create/spec.md`

## Summary

No product behaviour changes. One new in-process check runs `studio snapshot` through `mg::studio::run` with a copy of
the workspace host (`mg::wscli::studioHost()`, the host of `midigenesis_ws`, which links the network transport) whose
key ring is a planted in-memory vault holding a fake Claude key. The rest of the tempting set-up: a cloud and a mock
consent grant in a consent store redirected into the work dir, and a stand-in provider server
(`tests/support/mock_http_server.h`) listening on 127.0.0.1, with `MG_NO_LIVE_CALLS=1`. Around the one command it takes
the MG-292 transport counters (`mg::qt::transportCounters()`: attempts, host lookups, network objects) and the
stand-in's accepted connections, and requires every delta to be 0; it reads `song.mid` back with `midi::readSmf` and
checks it is playable. Two planted realise routes (the same command followed, inside the measured window, by one
`guardedPostJson` to the stand-in or to a policy-refused URL) must make the check fail, naming the moved counter.
Inputs: the existing `tests/fixtures/r6/main/songs/main-01.mgl` and a project directory imported from it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_ws_cli (studio host: `src/cli_ws/studio_host.h`), mg_studio_cli (`src/cli/studio/studio_core.h`
`mg::studio::run`, `Host`), mg_qtsupport (`include/midigenesis/qt/transport_counters.h`, `include/midigenesis/qt/llm.h`
`guardedPostJson`), mg_core (`include/midigenesis/midi/smf.h` `readSmf`), `tests/support/mock_http_server.h`, Qt6::Core,
Qt6::Network

**Storage**: planted project directory and key ring under the test's work directory only

**Testing**: one test program `tests/cli/studio/export/realise_offline_check.cpp`, registered in `tests/cli/CMakeLists.txt`
inside the existing `if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws AND TARGET mg_ws_cli)` block, with
`mg_test_program(mg_qt_tests realise_offline_check ...)` as the sibling `cli/studio/song/*` checks do. CTest name
`backlog.cap_0008.ac01_realise_score_offline_without_provid`, `PASS_REGULAR_EXPRESSION "realise_offline_check: OK"`,
`RUN_SERIAL TRUE` (process-wide counters), `ENVIRONMENT "${_mg_script_env};MG_NO_LIVE_CALLS=1"`, `TIMEOUT 300`.

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application with a Qt-free core and a Qt workspace host

**Performance Goals**: the check finishes in under 2 minutes (SC-004)

**Constraints**: zero outbound connections (127.0.0.1 stand-in only, MG_NO_LIVE_CALLS=1); fake key never printed;
mg_core stays Qt-free (no core change); the realise command's output and bytes unchanged (FR-007); no new CLI command,
MCP tool, schema literal or studio action (no interface-index change)

**Scale/Scope**: 1 new test file, 1 CTest registration (one program, all modes in one run), 1 honesty-reasons entry; 0 product source files

## Constitution Check

- I Native toolchains: C++/CMake only, no new script language. PASS
- II Local-first, offline, deterministic core: the check proves the offline promise in the provider-capable host and
  byte-identical repeats; no core change. PASS
- III Safe optional integrations: no send, no resend, no fallback; the stand-in is registered as planted and never
  counts as a real model. PASS
- IV Verified MIDI correctness: `song.mid` read back with the product reader, note count compared. PASS
- V Proportionate verification: one targeted check with two planted failures. PASS
- VI Honest measurement: counters measured over the one operation, both planted failures must trip them. PASS
- VII Privacy: fake key only, never printed; nothing leaves the computer. PASS

Post-design re-check: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/1294-mg-1294-privacy-provider-exported-midi-or-package-musician-create/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/realise-offline-check.md
├── checklists/requirements.md, checklists/privacy.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/cli/studio/export/realise_offline_check.cpp     # new check (modes ac01_mgl, ac01_project, ac01_offline, plant_send, plant_refused)
tests/cli/CMakeLists.txt                              # registration in the mg_ws_cli block
tests/r6/end_user_paths/honesty-reasons.json          # reviewed entry for the new driver program
```

**Structure Decision**: a test under tests/cli/studio/export (the realise/export area), linking mg_ws_cli like the
existing `cli/studio/song` checks. Not tests/privacy_provider.cmake: that file holds Qt-free mg_core checks, and this
one needs the Qt host. Not registered in the Qt-free core build, so no core-step-dropped row is needed.

**GUI**: the studio window's export menu is not covered; a window check would be a proposed split (new id, studio
window slot).

## Complexity Tracking

None.
