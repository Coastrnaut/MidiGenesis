# Implementation Plan: "Local only" stops Claude Code (MG-4279)

**Branch**: `fix/mg-4279-local-only-claude-code` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Every Claude Code route of the studio already asks one check, set in one place (src/gui/ai_connection_wiring.cpp). Today it answers yes
or no: "is the network Offline?". It will answer with a reason: nothing holds Claude Code back, Offline, or "Local only". The refusal, the
stop of a running program and the batch rules take their code and words from that reason. No route gets a check of its own, so none
can be forgotten.

- `NetworkHold` (include/midigenesis/qt/offline_watch.h): the reason. A check that answers true or false still works and means Offline.
- src/gui/ai_connection_wiring.cpp: the check answers "Local only" when that mode is stored.
- src/qt/cli_studio_route.cpp: `offlineRefusal` and `offlineStopped` give `net.local_only` and its words; the usage reading too.
- `OfflineWatch` remembers the reason that stopped a program, so the result names the mode that was read and not a later one.
- src/ai/factory/factory_run.cpp: `net.local_only` follows the batch rules of `net.offline` (paused, refused or uncertain).
- src/gui/cli_send_preview.cpp, factory_ask_view.cpp, ai_connection.cpp: the places that look for `net.offline` accept both.
- src/gui/ai_connection.cpp: the question about a model on this computer says what its answer does to the mode; when Claude Code is
  turned on it has two answers. The mode is stored only with an answer that named it (FR-008).
- src/gui/network_mode_link.cpp: one button, shown with the refusal in six places, that opens the setting and changes nothing (FR-009).

## Technical Context

**Language/Version**: C++20; Qt 6 (mg_qt, mg_gui); the batch rules in mg_core (no Qt)
**Primary Dependencies**: MG-4104 (the check), MG-4110 (nothing stored), MG-4227 layer 2 (stop rules)
**Storage**: none new; the stored key `network/mode` is read
**Testing**: tests/gui/test_local_only_stops_claude_code.cpp (new), tests/core_standalone/factory_run_check.cpp, changed setups in
tests/gui/test_offline_stops_claude_code.cpp and test_unchosen_network_mode.cpp; the stand-in program only
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: desktop application (studio)
**Performance Goals**: a running program ends within 10 seconds (SC-002)
**Constraints**: the command line's Claude Code batches have no check and stay as they are
**Scale/Scope**: about 18 source files, 5 test files

## Constitution Check

- II, offline default and no silent fallback: stricter than before; no other provider is used instead; nothing is resent. Pass.
- I and III, Qt-free core: the core change compares two codes. Pass.
- V and VI, honest checks: the stand-in is labelled a mock; nothing is claimed before it is built and run. Pass.
- VII, privacy: closes a way in which song text left the computer against the person's choice. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

```text
include/midigenesis/qt/offline_watch.h, cli_studio_route.h, factory_cli_route.h
src/qt/cli_studio_route.cpp, factory_cli_route.cpp
src/ai/factory/factory_run.cpp, factory_cells.cpp
src/gui/ai_connection_wiring.cpp, ai_connection.cpp, cli_send_preview.cpp, factory_ask_view.cpp, studio_shell.cpp, panels.cpp (tooltip)
src/gui/network_mode_link.h, network_mode_link.cpp (new)
docs/guides/ai-composer.md
tests/gui/test_local_only_stops_claude_code.cpp, test_local_offer_asks_first.cpp (new)
```

**Structure Decision**: the existing single check is widened; the button is one small widget shared by the six places.

## Complexity Tracking

No violation to justify.
