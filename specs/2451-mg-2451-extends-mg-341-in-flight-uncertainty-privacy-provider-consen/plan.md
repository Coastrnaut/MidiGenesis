# Implementation Plan: In-flight uncertainty, three persisted states and the restored connection (MG-2451)

**Branch**: `feat/r7-g005-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-341's request journal already keeps never_sent, unknown and response_incomplete apart. This residual proves each
state on its own after a reopen of the workspace on the same store, with recovery and the pending list run twice and a
counting sender that must stay at 0 (AC-2). It adds a Qt-free note to the connection status text, "; N request(s) with
no known outcome, not resent", used for the restored and the stale connecting paths (AC-3), and makes the refusal of a
second retry name the existing retry child (AC-1 child matching). The other AC-1 parts are a proposed split.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_core only (`workspace/request_journal`, `ai/connection_status`)

**Storage**: none new

**Testing**: CTest, one Qt-free program `inflight_states_check` (mg_core_tests runner) with one registered test per
acceptance: `backlog.r8_178.ac01` (child matching), `backlog.r8_178.ac02_never_sent`, `backlog.r8_178.ac02_unknown`,
`backlog.r8_178.ac02_incomplete` (one per state), `backlog.r8_178.ac03` (restored versus stale status)

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: none

**Constraints**: Qt-free; no network; no resend; existing status texts byte-identical with 0 uncertain requests

**Scale/Scope**: one overload and one note function in connection_status, one message change in resolve, one test file

## Constitution Check

- **II Local-first, Qt-free core**: all in mg_core. PASS.
- **III Safe optional integrations**: no resend, no switch; only text and a refusal message. PASS.
- **V Proportionate verification**: one test per state plus planted faults (an auto-resend on recovery; a note without
  the count). PASS.
- **VI Honest claims**: the split is listed; nothing claims the rest of AC-1. PASS.
- **Studio 2.0 rules**: no automatic resend, no automatic contact on reopen. PASS.

## Project Structure

```text
include/midigenesis/ai/connection_status.h      # connectionStatusText(status, uncertainRequests), uncertainRequestsNote(n)
src/ai/provider/connection_status.cpp           # the note
src/workspace/request_journal.cpp               # resolve: an already retried attempt names its retry child
tests/core_standalone/inflight_states_check.cpp # new (modes ac01, never_sent, unknown, incomplete, ac03)
tests/privacy_provider.cmake                    # registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows when the core filter drops them
```

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- backlog.r8_178.ac01, ac02_never_sent, ac02_unknown, ac02_incomplete, ac03, core.workspace_inflight_standalone, core.connection_status: pass (0 sends after every reopen). Planted faults caught: a recovery that resends (zero-send oracle), a note without its count (ac03). Goldens unchanged; connectionStatusText with 0 uncertain requests is byte-identical to the old text.
