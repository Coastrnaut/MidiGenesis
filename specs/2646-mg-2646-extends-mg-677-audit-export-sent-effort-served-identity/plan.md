# Implementation Plan: Sent effort and served identity in the audit export (MG-2646)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`exportAudit` (MG-677) writes one content-free line per call and one per configuration. The audit record already holds
the sent effort (`effortSent`, MG-2620) and the asked-for id when it differs (`requestedModel`). The export now copies
them per call (`effort_sent`, `requested_model`, `served_matches_requested`) and counts them per configuration
(`effort_sent` counts with `none`, `served_mismatch_calls`). The golden of `cli.r6_audit_export` is regenerated once,
together with MG-2647 part 1, which adds its own per-call fields in the same change.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (`src/ai/consent/audit.cpp`); `studio audit export` (src/cli/studio/studio_audit.cpp) calls it unchanged
**Storage**: the exported JSON lines file
**Testing**: `backlog.r8_373.ac01`, `backlog.r8_373.ac03` (new program audit_export_identity_check), `core.r6_audit_fields`, `cli.r6_audit_export`
**Target Platform**: Windows x64 (and the Linux/macOS dev builds)
**Project Type**: desktop app with a Qt-free core and CLI
**Constraints**: Qt-free core; nothing content-bearing read; deterministic bytes; redaction of every copied string
**Scale/Scope**: about 30 lines in exportAudit; one new check; two changed expectations

## Constitution Check

- Qt-free core: audit.cpp is in mg_core. PASS
- Privacy: only identities and counts, each through `redactTelemetryValue`; planted secret, path and hash checks. PASS
- Goldens: one named change (`tests/ai/audit/export.golden.jsonl`, old sha256 41bd9e1a…51d9ed), shared with MG-2647. PASS
- Mock only. PASS

## Project Structure

```text
include/midigenesis/ai/audit.h                 # export contract comment
src/ai/consent/audit.cpp                       # exportAudit
tests/ai/audit/audit_export_identity_check.cpp # backlog.r8_373.ac01 / ac03
tests/ai/audit/r6_audit_fields_check.cpp       # MG-677 exact key sets
tests/ai/audit/export.golden.jsonl             # regenerated once (with MG-2647)
tests/privacy_provider.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Results

Targeted run 2026-12-22: backlog.r8_373.ac01, backlog.r8_373.ac03, core.r6_audit_fields, cli.r6_audit_export, backlog.r8_347.* passed; governance.interface_index 0 defects. Planted faults (effort dropped, served-equals-requested forced) refused; planted key, path, prompt and hashes absent. Golden tests/ai/audit/export.golden.jsonl sha256 41bd9e1a6d70ed2616e990629b0481a2f0531b91485675d28c062fc4cb51d9ed -> 547e8d815f89174ba33c4201dee23ecba150ab9e033dfa8e7a3811e136625819 (shared with MG-2647 part 1). core.r6_audit_fields exact call and summary key sets extended. Split: per-task aggregates (AC-2 per task).
