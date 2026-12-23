# Implementation Plan: The revision panel announces a role's model change before it sends

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3945-mg-3945-studio-role-model-change/spec.md`

## Summary

The revision request panel (MG-505) asks the core for the selected candidate's proposal detail (MG-455
`proposalDetail`) and words the difference to the request's side with MG-2515 `roleModelChange`. The line is shown in a
new "Role model change" area above the payload preview whenever the preview refreshes on the provider route. Before
every provider send the panel computes the line for the request about to be sent (the panel's fields for a new
request, before saving; the saved request from `loadRevisionRequest` for a resend) and compares it with the area's
text from before the send's own preview refresh; when it is not empty and not that text, it shows it, says so in the
status, and saves and sends nothing. No core change.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets; mg_core `mg::orch` (proposal_detail.h, role_model_change.h, revision_request.h) as it is
**Storage**: none (reads the song's stored candidate and request records)
**Testing**: QtTest offscreen `tests/gui/test_role_model_change_panel.cpp` (tests/gui glob, mg_studio_tests);
`mgtest::produceCandidate` (session_mode_fixture.h) for a role's candidate; a counting scripted sender (no provider)
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: one proposal-detail read per preview refresh and per send; small
**Constraints**: mg_core unchanged; the gate runs before consent, the dispatch record and the sender
**Scale/Scope**: src/gui/revision_request_panel.h/.cpp, one new test file

## Constitution Check

- I Native toolchains: no new tool. PASS
- II Local-first, offline core: no core change; the feature sends nothing and adds a refusal before a send. PASS
- III Modular, safe integrations: no silent switch of provider or model (constitution and CLAUDE.md "no silent switch"). PASS
- IV MIDI correctness: not touched. PASS
- V Proportionate verification: one offscreen test; test_revision_request_panel stays as it is. PASS
- VI Honest quality: the core's line only; no line when the detail cannot be read. PASS
- VII Privacy: the line holds profile and model labels only, no request text, key or reply. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3945-mg-3945-studio-role-model-change/  spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
src/gui/revision_request_panel.h, .cpp        # change area, line for the panel and for a saved request, send gate
tests/gui/test_role_model_change_panel.cpp    # new offscreen test
```

**Structure Decision**: one private helper words the line for a (parent, profile, model, mock) side, used by the
preview and by the gate, so both give the same text.

## Complexity Tracking

None.
