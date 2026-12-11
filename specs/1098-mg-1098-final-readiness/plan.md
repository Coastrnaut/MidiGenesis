# Implementation Plan: Final readiness (phase 7)

**Branch**: `specs/r8-next2` (spec folder `specs/1098-mg-1098-final-readiness`) | **Date**: 2026-12-11 |
**Spec**: [spec.md](spec.md)

## Summary

A CMake driver `cmake/final_readiness.cmake` composes existing pieces on the exact candidate and adds no status logic:
(1) `-DMODE=lineage` runs `mg_ledger spec-history verify` (MG-1003) and binds its log as the authority `trace_report`
through MG-1051's `cmake/release_candidate.cmake -DMODE=bind`; (2) `-DMODE=integration` runs
`cmake/integration_review.cmake` (MG-1002, pin from its review file) and binds its log together with the final gate
manifest as the integration `gate_manifest` record (status = worse of the two); (3) `-DMODE=ci` binds the three CI run
records for the SHA as `ci_run`; (4) `-DMODE=signoff` binds a role-filled signoff file (pm, qa, research) or the owner
merge authorization (MG-1051 format); (5) `-DMODE=handoff` writes the protocol handoff package (SHA, binaries and kit
commands with sha256, readiness check results) and runs the field-name content check; (6) `-DMODE=record` runs
`release_candidate.cmake -DMODE=evaluate -DACTION=merge` and writes the readiness record with the reopen list. All
output goes to `.autonomy/evidence/MG-1098/<sha>/`. One CTest `governance.r8_final_readiness` drives planted sets.

## Technical Context

**Language/Version**: CMake script mode (3.29, as integration_review.cmake); C++ only through existing tools
(`mg_repo_check release-checklist`, `mg_ledger spec-history`)

**Primary Dependencies**: MG-1051, MG-1002, MG-1003, MG-1097 (qualification records reused as rows), MG-1100 (final
documents feeding the documentation row through MG-1053's docs check)

**Storage**: gitignored `.autonomy/evidence/MG-1098/<sha>/`

**Testing**: `governance.r8_final_readiness` on planted git repositories (SKIPPED without git), test token

**Target Platform**: Windows of record (portable CMake)

**Project Type**: release tooling (driver + data)

**Performance Goals**: n/a

**Constraints**: no change to MG-1051/1002/1003 tools (FR-012); no outbound connection; no merge or tag performed;
decision HOLD without the owner record; start X06

**Scale/Scope**: 15 checklist areas, 4 signoff roles, 1 handoff package per candidate

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains (CMake/C++, no Python) | pass |
| II Offline: handoff creation and all checks local; git transport disabled as in MG-1003 | pass |
| V Evidence-backed: every row bound to the exact SHA with digests; planted negatives with hand-written expectations | pass |
| VI No unsupported claims: no merge without owner record; rerun-only and stale never pass | pass |
| VII Provenance: research-only science row; owner words verbatim | pass |

Post-design re-check: pass.

## Project Structure

```text
cmake/final_readiness.cmake                       new driver (lineage, integration, ci, signoff, handoff, record)
tools/release/templates/signoff.json              signoff template (role, area, candidate, verdict, words, time)
tools/release/templates/protocol_handoff.json     handoff package schema example (no outcome fields)
tests/governance/r8/final_readiness.cmake         planted-set driver (S1)
tests/governance/r8/final_readiness/              planted sets + expected.tsv (hand-written)
```

**Structure Decision**: same layout as MG-1097 (templates under tools/release/templates, test in tests/governance/r8).

## Complexity Tracking

None.
