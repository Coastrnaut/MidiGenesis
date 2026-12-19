# Implementation Plan: Revise a failed proposal from history without sending anything

**Branch**: `feat/g002-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1297-mg-1297-privacy-provider-proposal-review-musician-create/spec.md`

## Summary

Extend the MG-505 revision request module (Qt-free mg_core) with `reviseFailedRevision`: it reads the stored request,
refuses unless its outcome is failed or refused, copies its saved specification with the new text and a `revises` link,
and saves it through the existing `saveRevisionRequest` path. It never calls the dispatch functions. The request record
gains an optional `revises` field (written only when non-empty, so existing records and their bytes are unchanged) that
the reader and the view expose. A Qt-free check uses the MG-505 guided-session fixture, a counting scripted mock and an
independent event-log count, plus a planted revise path that reuses the dispatch wiring.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core orchestration (revision_request, inline_correction, candidate store), workspace service

**Storage**: workspace event log (memory store in the check)

**Testing**: CTest via `mg_core_tests` (core_standalone check)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application core library

**Performance Goals**: N/A

**Constraints**: Qt-free, no network; nothing sent; existing records byte-identical

**Scale/Scope**: one new function, one optional record field

## Constitution Check

- II Offline core: no provider call, no network. PASS
- VII Privacy/consent: revising sends nothing; a later send keeps the MG-505 consent gate and no-resend rule. PASS
- Studio 2.0 durability: saved before anything else (correction request first). PASS
- V Verification: one check with a plant. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/revision_request.h   # revises fields, reviseFailedRevision
src/orchestration/revision_request.cpp                 # implementation
tests/core_standalone/revise_failed_request_check.cpp  # check + plant
tests/core/CMakeLists.txt                              # backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch
```

**Structure Decision**: extend the existing MG-505 module; no new module.

## Complexity Tracking

None.
