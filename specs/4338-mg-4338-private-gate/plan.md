# Implementation Plan: No AI request with a marked song (MG-4338)

**Branch**: `spec/mg-4303-private-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4338-mg-4338-private-gate/spec.md`

Shared documents, not repeated here: [research](../4303-mg-4303-private-marks/research.md), [data model](../4303-mg-4303-private-marks/data-model.md),
[marks](../4303-mg-4303-private-marks/contracts/private-marks.md), [send gate](../4303-mg-4303-private-marks/contracts/send-gate.md),
[tests and planted faults](../4303-mg-4303-private-marks/contracts/route-tests.md), [the person's way](../4303-mg-4303-private-marks/quickstart.md).

## Summary

The request type gets a statement of content: nothing said (the default), no song, or full song with a source that reads the song's present marks. Two layers of the
provider chain check it: one outside privacy, budget and consent, one directly around the adapter for retries. The batch sender uses the same function. Each route with
song content asks the same question at its front door, before consent, preview and its own cost record.

## Technical Context

As in the [plan of MG-4303](../4303-mg-4303-private-marks/plan.md): C++20, Qt 6 for window and provider chain, CTest, no new dependency, no database table. The song of a request is read through a connection of the sending thread.

## Constitution Check

Checked before and after the design; no violation. I and II: no new toolchain, core parts without Qt or network. III and VII: less leaves the program, and a
refusal starts nothing else. IV: MIDI bytes don't change. V: each test has a planted fault with a named log, stand-in providers only. VI: public texts change with
MG-4342 in the same batch.

## Project Structure

| File | Change |
|---|---|
| `include/midigenesis/ai/provider.h` | field `content` of the request, never sent, never hashed |
| `include/midigenesis/ai/private_gate.h`, `src/ai/consent/private_gate.cpp` | statement, source, rule, the provider layer, texts for the person |
| `src/qt/provider_factory.cpp` and its header | the two layers; statement of `complete()` |
| `src/ai/provider/batch_send.cpp` | the rule at the offer and at the send |
| `src/ai/verbs.cpp`, `src/ai/api_verb_route.cpp`, `src/gui/api_verb_transport.cpp`, `src/qt/cli_studio_route.cpp`, `src/gui/cli_send_preview.cpp` | R1, R2 |
| `src/gui/ai_connection.cpp`, `ai_song_flow.cpp`, `mainwindow.cpp`, `context_action_dialog.cpp` | R3 to R6 |
| `src/orchestration/coordinator.cpp`, `critique_iteration.cpp`, `full_song_workflow.cpp`, `roles/role.cpp`, `independent_critic.cpp` | R7, R8 |
| `src/cli_ws/studio_host.cpp`, `src/cli/studio/studio_critique*.cpp`, `src/mcp/studio/studio_roles.cpp` | R8, R9 and the stand-in commands |
| `src/ai/factory/factory_run.cpp`, `src/qt/factory_cli_route.cpp`, `src/gui/provider_studio.cpp`, `panels.cpp` | R10, R11: "no song" |
| `tests/qt/test_private_gate.cpp`, `tests/gui/test_private_routes.cpp`, `tests/cli/studio/private_routes_cli_check.cpp` | tests of the person's way |

## Complexity Tracking

Nothing to justify.
