# Implementation Plan: MG-2357 Run setup and one-contract provider comparison (extends MG-180)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional audit-level `run_setup` object to `SessionAudit` (include/midigenesis/ai/audit.h), stamped by
`RecordingProvider::send` (src/ai/consent/audit.cpp:282) from the run's first request plus the host-declared prompt format
and budget caps (`BudgetLimits`, include/midigenesis/ai/budget.h:96). Add a pure `compareAudits(a, b)` and a read-only
`studio audit compare A B --json` command beside `audit export` (src/cli/studio/studio_audit.cpp, `addAuditCommands`).

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core ai (audit, budget, provider request types), studio CLI
registry. **Storage**: the audit JSON file (format version stays 2; `run_setup` optional). **Testing**: new Qt-free
standalone check `run_setup_compare_check` in `mg_core_tests` (`backlog.r8_084.ac01`), the existing `core.provider_ops`
(auditToJson writes exactly the listed fields) and `docs.audit_fields`, plus a CLI test `cli.studio.audit_compare`.
**Target Platform**: Windows of record; Linux/macOS dev. **Performance Goals**: none. **Constraints**: no prompt text in
the setup (hashes only); mocks only; old audits read unchanged; mg_core Qt-free. **Scale/Scope**: pairwise comparison.

## Constitution Check

- Privacy and offline default: setup holds hashes, identities and caps only, passed through `redactTelemetryValue`. PASS
- Honest evidence: comparison never ranks; mock runs labelled mock. PASS
- Stored projects/audits replay unchanged (FR-006). PASS
- Interface change (new CLI command) -> regenerate interface-index.json. Noted in tasks.
Post-design: PASS.

## Project Structure

```text
include/midigenesis/ai/audit.h            # RunSetup, TaskContract, SessionAudit::runSetup (optional), compareAudits
src/ai/consent/audit.cpp                  # stamp on first send; contract_changed on later differing hashes; JSON in/out
src/cli/studio/studio_audit.cpp           # "audit compare" row + catalog
tests/core_standalone/run_setup_compare_check.cpp   # new
tests/workspace/CMakeLists.txt            # register backlog.r8_084.ac01
tests/cli/ (studio audit tests file)      # cli.studio.audit_compare
docs/guides/privacy-security.md           # "Recorded fields": run_setup fields (kRunSetupFields list, docs.audit_fields)
docs/architecture/interface-index.json    # regenerated
```

**Structure Decision**: A host-declared `promptFormat` (name and version, like `LocalModelDeclaration`) is set on the
audit before the first call; undeclared reads `unknown`, and a contract with an unknown prompt format is still comparable
only if both sides are unknown AND all hashes match (research R2).

## Complexity Tracking

None.
