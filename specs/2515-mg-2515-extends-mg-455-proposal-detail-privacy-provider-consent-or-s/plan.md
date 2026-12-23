# Implementation Plan: MG-2515 Show and announce a changed role model before sending

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free unit in the orchestration module compares what made a proposal (MG-455 ProposalDetail: role, provider
profile, model, mock) with what a request will use (MG-505 RevisionRequestSpec, or the MG-483 RoleConfiguration of the
role) and words the difference. `revisionSendPreviewText` puts the change line first, before the MG-505 payload size, hash
and scope. `announceRoleModelChanges` gives one line per changed role in the caller's role order. Nothing is sent.
Existing MG-455/MG-505/MG-483 code is not changed (their files belong to passed features and other slots).

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core orchestration (proposal_detail.h, revision_request.h, role_configuration.h)
**Testing**: CTest `backlog.r8_242.ac01`, `backlog.r8_242.ac02` (one program, two modes) | **Constraints**: no Qt, no network,
no request text, keys or replies in any line.

## Constitution Check

- Qt-free core: new orchestration files only. PASS.
- No silent switch between providers: the change is made visible before send (this feature's purpose). PASS.
- Offline default / no automatic resend: describe-only functions. PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_model_change.h
src/orchestration/role_model_change.cpp
tests/core_standalone/r8_242_role_model_change_check.cpp
tests/privacy_provider_r7.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
