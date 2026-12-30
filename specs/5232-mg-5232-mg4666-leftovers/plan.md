# Implementation Plan: The leftovers of passed features named in MG-4666 each get an answer

**Branch**: `feat/mg-5232-mg4666-leftovers` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5232-mg-5232-mg4666-leftovers/spec.md`

## Summary

Read the five promises and the code of today, then write one disposition for each, with a ledger note. For MG-4048 write the full list of places that send several paid requests for one action.

## Technical Context

**Language/Version**: none; documents only

**Testing**: a reader follows quickstart.md; no build, no new test

**Constraints**: no program file and no folder of a passed feature is changed; the ledger is written by the lead

**Scale/Scope**: five entries and one list

## Constitution Check

*GATE: passed before research and after the design.*

| Principle | How it is met |
|---|---|
| I Toolchains | nothing is built |
| II Local-first, Qt-free core | no code |
| III Privacy and no silent send | nothing is sent; a stop rule about sends that isn't enforced gets its own id |
| V Honest verification | each entry says what is read, not run; the lead's part is named as open |

## Project Structure

```text
specs/5232-mg-5232-mg4666-leftovers/
├── spec.md, plan.md, research.md, quickstart.md, tasks.md
├── contracts/dispositions.md     the five entries with their ledger notes, and the new id MG-5357
└── checklists/
```

**Structure Decision**: no data model, because nothing is stored. The list for MG-4048 stands in research.md.

## Complexity Tracking

No violation to justify.
