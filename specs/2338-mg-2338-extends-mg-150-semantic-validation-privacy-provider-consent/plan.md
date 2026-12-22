# Implementation Plan: MG-2338 Close threats T01 and T20 (extends MG-150)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Prove, path by path, that model-authored MGL is semantically validated before it can reach the score, add one guard where
a path is missing it, then flip the three planned mitigations of T01 and T20 in `docs/architecture/threat-register.json`
to implemented with registered tests, regenerate `tests/resources/generated/engineering/security/threat-model.md` with
`mg_repo_check threat-model --write`, and update the "Open threats" paragraph of `docs/guides/privacy-security.md` (line 399).

## Technical Context

**Language/Version**: C++20; JSON register; Markdown guide. **Primary Dependencies**: mg_core MGL (`semantic.h`
`validateSemantics`, called by `mgl::compile` at src/mgl/compiler.cpp:554 and by the transaction layer at
src/mgl/transaction.cpp:48), MCP authoring tools (src/mcp/tools/authoring_tools.cpp:128 compiles), workspace receipts
(src/workspace/request_journal.cpp:179 checks envelope and locks, not MGL), `mg_repo_check threat-model`
(tools/repo_check/checks/threat_model.cpp). **Storage**: none. **Testing**: CTest; a new Qt-free standalone check in
`mg_core_tests` (`backlog.r8_065.ac01`) plus `governance.threat_model` and `governance.threat_model_negative`.
**Target Platform**: Windows of record, Linux/macOS dev. **Performance Goals**: none. **Constraints**: mg_core Qt-free;
mocks only; no MGL rule change; stored projects untouched. **Scale/Scope**: about four model entry paths.

## Constitution Check

- IV verified MIDI correctness / V proportionate verification: one planted case per path. PASS
- VI honest claims: the register says implemented only with registered tests. PASS
- Studio 2.0 human control: valid model changes stay proposals. PASS
Post-design: PASS.

## Project Structure

```text
tests/core_standalone/model_mgl_validation_check.cpp   # new: one planted invalid change per model path + valid control
tests/mgl/CMakeLists.txt                               # register backlog.r8_065.ac01 (mg_core_tests program)
src/<path found missing a guard>                       # only if the audit finds one (one validateSemantics call)
docs/architecture/threat-register.json                 # T01 mitigation 2 and both T20 mitigations -> implemented + tests
tests/resources/generated/engineering/security/threat-model.md  # regenerated (--write)
docs/guides/privacy-security.md                        # "Open threats" paragraph and table rows for T01 and T20
```

**Structure Decision**: The audit table lives in research.md (R1); the test enumerates the same paths, so a path added
later without validation is caught by the planted reversion.

## Complexity Tracking

None.
