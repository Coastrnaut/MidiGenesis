# Implementation Plan: The studio window shows the reasoning-setting verdict of the audit

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3943-mg-3943-studio-verdict-display/spec.md`

## Summary

A pure studio helper turns one audit record (MG-180, with the MG-2596 verdict and the MG-1293 breakdown flag) into the
verdict line; the provider studio shows it under "Last status check", built from the chain's last audit record after
every call, and the "no call yet" line before the first. No core change, no request.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets (studio); mg_core `mg::ai::AuditRecord`, `reasoningVerdict`, `TokenUsage` used as
they are
**Storage**: none (the audit record is the chain's in-memory record)
**Testing**: QtTest offscreen `tests/gui/test_reasoning_verdict_line.cpp` (tests/gui glob, mg_studio_tests): the 15
combinations through the helper, and one provider studio check against the existing loopback `MockHttpServer`
(tests/support) with a fake token, as in tests/gui/test_payload_inspector_dialog.cpp
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: building the line is text only
**Constraints**: mg_core unchanged; the line never holds reasoning, prompt or answer text or a key
**Scale/Scope**: one helper (2 files, picked up by the src/gui glob; a fresh configure is needed because the presets
suppress regeneration), one label in the provider studio, one test file

## Constitution Check

- I Native toolchains: no new tool. PASS
- II Local-first, offline core: no core change; showing the line sends nothing. PASS
- III Modular, safe integrations: the helper is pure; the provider studio only adds a label. PASS
- IV MIDI correctness: not touched. PASS
- V Proportionate verification: one offscreen test for all FRs and SCs; the existing provider studio tests stay. PASS
- VI Honest quality: no verdict reads "not audited", never a pass; unknown never reads as honoured. PASS
- VII Privacy: setting, verdict word and token count only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3943-mg-3943-studio-verdict-display/   spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
src/gui/reasoning_verdict_text.h, .cpp       # reasoningVerdictLine(const AuditRecord&), noCallYetLine()
src/gui/provider_studio.h, .cpp              # label providerReasoningVerdict, reasoningVerdictText(), set after each call
tests/gui/test_reasoning_verdict_line.cpp    # new offscreen test
```

**Structure Decision**: a small pure helper keeps the wording testable without a provider; the panel only shows it.

## Complexity Tracking

None.
