# Implementation Plan: Per-call values or explicit unavailability in the audit export (MG-2647 part 1)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`exportAudit` (MG-677) gains five per-call keys: `capability_fingerprint`, `app_version`, `selection`, `pin_held` and
`unavailable`. It is the same code change as MG-2646 in `src/ai/consent/audit.cpp`, with one regeneration of the
`cli.r6_audit_export` golden for both ids.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core audit (`exportAudit`), capability fingerprint constants (`kCapabilityUnknown`, `kCapabilityNone`)
**Storage**: the exported JSON lines file
**Testing**: `backlog.r8_374.ac07` (program audit_export_identity_check, shared with MG-2646), `core.r6_audit_fields`, `cli.r6_audit_export`
**Target Platform**: Windows x64 (and the Linux/macOS dev builds)
**Project Type**: desktop app with a Qt-free core and CLI
**Constraints**: Qt-free; content-free; deterministic; fingerprint validated, never cut or copied when malformed
**Scale/Scope**: about 25 lines in exportAudit; assertions in the shared check

## Constitution Check

- Qt-free core: PASS. Privacy: identities only, redacted; malformed fingerprint not copied: PASS.
- Goldens: the one shared change with MG-2646 (old sha256 41bd9e1a…51d9ed): PASS. Mock only: PASS.

## Project Structure

```text
src/ai/consent/audit.cpp                       # exportAudit (shared with MG-2646)
include/midigenesis/ai/audit.h                 # export contract comment
tests/ai/audit/audit_export_identity_check.cpp # ac07 part (backlog.r8_374.ac07)
tests/ai/audit/r6_audit_fields_check.cpp       # MG-677 exact key sets
tests/ai/audit/export.golden.jsonl             # regenerated once
```

## Results

Targeted run 2026-12-22: backlog.r8_374.ac07, core.r6_audit_fields, cli.r6_audit_export passed. Planted fault (an unknown left out of unavailable) refused; malformed planted fingerprint exported as unknown; planted key and path in the build redacted. Golden: the single shared change with MG-2646 (41bd9e1a...51d9ed -> 547e8d81...625819). Split: rest of AC-1 (arms at equal measured budgets), AC-2..AC-6.
