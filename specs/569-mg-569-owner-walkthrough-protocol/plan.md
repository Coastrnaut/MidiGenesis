# Implementation Plan: MG-569 Owner walkthrough protocol

**Branch**: `569-mg-569-owner-walkthrough-protocol` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/569-mg-569-owner-walkthrough-protocol/spec.md`

## Summary

A one-page owner checklist (`docs/round3/evaluation/owner-walkthrough.md`) that is the single entry point for the
owner's personal audition, usability walkthrough, accessibility checks and hardware/installation checks, pointing to
the existing detailed scripts (MG-315 protocol, MG-568 keyboard journey, MG-540 Narrator/contrast scripts, owner
validation guide and `scripts/owner/*.ps1`). Every item is pending; owner feedback has its own section, empty with a
statement until the owner gives some. A Python checker (`scripts/owner_walkthrough_check.py`, `--self-test`) runs in
CTest. Research/design-only feature: no C++ change, so no native build beyond registering the CTest checks.

## Technical Context

**Language/Version**: Markdown; Python 3.10+ standard library (checker)
**Primary Dependencies**: none new
**Storage**: repository files; owner records in `docs/round3/evaluation/records/`
**Testing**: CTest `governance.owner_walkthrough`, `governance.owner_walkthrough_negative`
**Target Platform**: Windows x64 (owner's machine for the walkthrough)
**Project Type**: documentation + governance checker
**Performance Goals**: n/a (time estimates in the document are planning estimates)
**Constraints**: no participant study; no human result without a record; no names, e-mails, profile paths; no copying of existing script steps
**Scale/Scope**: about 22 items in four parts, under about 150 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | n/a (documentation) |
| II Offline core | pass: nothing contacts a provider; W6 provider item stays the owner's choice under existing consent rules |
| V Test-first | pass: red phase (checker before the document) recorded |
| VI Honest claims | pass: pending labels, feedback only with date and source, forbidden wording checked |
| VII Privacy | pass: no personal data; record rules reused |

Post-design re-check: no violations.

## Design

Document sections: Status; Before you start; Part A - Personal audition (AU1..AU5); Part B - Usability walkthrough
(US1..US6 -> W1..W6); Part C - Accessibility (AC1..AC4 -> KB1, NR1..NR5, HC1..HC3, FP1); Part D - Hardware and
installation (HW1..HW3 -> owner scripts); Record form; Owner feedback; Forbidden claims; Evidence status. Each part is a
table `| ID | Do | Write down | Reference | Status |` with a time estimate line above it.

Checker rules: required sections; item IDs unique and of the part's prefix; reference column contains at least one
Markdown link or code path that exists relative to the document or repository root; status rule (pending / not
performed (reason) / performed (see records/<file>) with existing file); owner feedback section either contains the
exact "no feedback" sentence or a table whose rows have an ISO date and a source (`records/<file>` existing, or
`owner message YYYY-MM-DD`); forbidden wording (MG-315 list plus Narrator/human claims) outside the Forbidden claims
section unless negated; e-mail and user-profile patterns; the guide `docs/guides/owner-validation.md` links back.
Self-test plants one defect per class.

## Project Structure

```text
specs/569-mg-569-owner-walkthrough-protocol/      spec, plan, research, data-model, quickstart, tasks, checklists
docs/round3/evaluation/owner-walkthrough.md        the checklist
docs/guides/owner-validation.md                    pointer to the checklist (one paragraph)
docs/round3/evaluation/protocol.md, records/README.md   links / record naming
scripts/owner_walkthrough_check.py                 checker + self-test
tests/CMakeLists.txt                               two governance tests
.autonomy/evidence/MG-569/                         red phase, checker logs, governance/docs ctest log
```

## Complexity Tracking

None.
