# Implementation Plan: Critique check shows its source facts, cited results and error rates

**Branch**: `feat/g-critique-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new core unit takes a finished critique check and its fact set and adds what a reader needs: the source fact and bars of each
statement, and the cited, uncited and unknown result ids. A second function in the same unit measures the checker on labelled
statements. The command line and the tool interface print the same objects, only when asked. The findings screen shows the source line
of a finding in its existing details box.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets; Qt 6 for the findings screen only

**Primary Dependencies**: none new

**Storage**: none; nothing is written

**Testing**: CTest `core.critique_evidence`, `core.critique_rates`, `cli.studio_critique_sources`, `mcp.critique_sources`,
`gui.agent_findings_panel` (one new case)

**Performance Goals**: linear in statements times facts; the 600 statement set in under 60 seconds

**Constraints**: results without the new options stay byte-identical; offline; core without Qt

**Scale/Scope**: 1 new core file pair, 2 options, 1 command, 2 tool fields, 1 screen line

## Constitution Check

- I Native toolchains: C++20, CMake, Qt only in the studio. Pass.
- II Local, offline, deterministic core: no clock, path or random value in a result. Pass.
- III Modular engines: the unit reads the MG-747 check; the splitter and matcher are not changed. Pass.
- V Proportionate, honest verification: a rate without a total is shown as not available; the set is named. Pass.
- VI No unsupported claims: the rates describe the checker on one set, not musical quality. Pass.
- AI roles: the tool stays read-only; the rates and the labelled set are not offered to a role. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
include/midigenesis/orchestration/critique_evidence.h, src/orchestration/critique_evidence.cpp   sources, citations, rates, text and JSON
src/cli/studio/studio_critique_check.cpp      --sources, --tool-results, critique rates
src/mcp/tools/critique_check_tools.cpp        sources, tool_results
include/midigenesis/orchestration/agent_findings.h, src/orchestration/agent_findings.cpp   sourceText()
src/gui/agent_findings_panel.cpp              the source line in the details box
tests/r6/critique/check/critique_evidence_check.cpp, critique_sources.cmake
docs/cli/README.md, docs/mcp (generated tool reference)
```

**Structure Decision**: a separate unit keeps the MG-747 guard and its goldens unchanged.
