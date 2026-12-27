# Implementation Plan: MG-2382 Extends MG-221 Composer session UI

**Branch**: `feat/r7-g114-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free comparison of two accepted changes over one base song (tools on versus tools off), reported as text with an
identical-events verdict; and two stronger journeys of the MG-221 panel: the staged plan asserted through six contracts
together, and staged changes kept pending after cancel.

## Technical Context

**Language/Version**: C++20; Qt 6.11 Widgets only in the test
**Primary Dependencies**: mg_core orchestration (new tool_arm_compare), ws::changedRange (stale_edit.h), the MG-221
ComposerSessionPanel/Service and its StartParams::useTools switch
**Storage**: none
**Testing**: `tests/gui/test_composer_session_ext.cpp`, registered as backlog.r8_109.*
**Target Platform**: Windows x64 offscreen; core part builds everywhere
**Project Type**: desktop application
**Performance Goals**: comparison linear in the notes of the range
**Constraints**: mg_core stays Qt-free; read only; offline; no CLI/MCP surface added (no interface-index change)
**Scale/Scope**: 1 new core header + source, 1 new test file, registration

## Constitution Check

- Qt-free core: tool_arm_compare in src/orchestration (std only). PASS
- Offline default, mocks never real models: the arms run the offline native coordinator; no provider. PASS
- Evidence honesty: the verdict is about event identity only, never a quality claim. PASS
- Transactional changes and approvals: the comparison writes nothing; approvals go through the panel. PASS

## Project Structure

```text
include/midigenesis/orchestration/tool_arm_compare.h   ToolArmComparison compareToolArms(base, on, off)
src/orchestration/tool_arm_compare.cpp                 implementation + report text
tests/gui/test_composer_session_ext.cpp                slots ac01..ac03 + planted
tests/qt/CMakeLists.txt                                backlog.r8_109.* registration
```

## Complexity Tracking

None.
