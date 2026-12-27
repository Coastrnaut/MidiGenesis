# Implementation Plan: MG-4428 An edited candidate keeps two authors

**Branch**: `feat/mg-4428-edited-candidate-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

When a person keeps an edit of a model's candidate, the kept child records the model and the person's notes. Applying the child stores the
person's approval with the provider `candidate.edited`. The note marks read the person's notes from the kept child, through the lookup that
MG-4146 already passes to them. The version record gets no new field.

## Technical Context

**Language**: C++20. **Dependencies**: none new. **Platform**: Windows x64 of record; no platform code.

**Storage**: the existing record `mg.candidate/2` with one optional field. Records without it are written and read byte for byte as before.

**Testing**: one Qt-free check, one studio test (offscreen) with the command line in process. Stand-in candidates only.

**Performance**: nothing extra for songs without edited candidates. With one, the kept candidates of the branch are read once per reading of
new versions, as for the old approvals of MG-4146.

**Constraints**: mg_core without Qt; no stored record is rewritten; earlier builds must still read the song.

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: portable C++, no platform code |
| II Local-first, offline | Pass: local records only |
| III Modular engines | Pass: no provider code |
| IV MIDI correctness | Pass: no note, tempo or export byte changes, except the AI mark that was missing |
| V Proportionate verification | Pass: tests on both ways of the person, one planted fault for each point |
| VI No unsupported claims | Pass: "author unknown" where the record can't be read |
| VII Provenance, privacy | Pass: this is a repair of provenance; note numbers and the model label only |

Checked again after the design: the same.

## Design

1. `roll::changedNotes(before, after)` (pianoroll/authorship): the notes of `after` that a version storing it over `before` adds or changes.
   It uses the rule that the marks already use (`sameNote`), so there is one rule.
2. `orch::CandidateEdit{model, personNotes}` is an optional part of `FlowCandidate`. `CandidateFlow::keepEdit` fills it when the parent is a
   model's work or has such a part itself: the changed notes of the child against the parent, and the parent's person notes that are still
   the same. `keepEdit` is the one way of both the window and the command line.
3. `flowCandidateToJson` writes `editedBy` only when it is set; `flowCandidateFromJson` reads and checks it. A malformed one makes the
   record damaged (`candidate.record`), as every other field does.
4. `candidateModel` gives the recorded model of an edited child. `CandidateFlow::apply` stores `candidate.edited` for it.
5. `CandidateFlow` keeps the edit part of every readable kept record of the branch, also of discarded ones (`editOf(id)`).
6. `approvalAuthorLookup` also answers for approvals with the provider `candidate.edited`: author model with the person's notes, or unknown
   when the record isn't readable. `ApprovalAuthor` gets `personNotes`.
7. `AuthoredVersion` gets `personNotes`; `noteAuthorship` gives these notes to the person when the version added or changed them.
   `AuthorshipTracker` asks the lookup for such a version even though it names a provider.
8. The AI mark of the export needs no change: it reads the provider.

## Project Structure

```text
include/midigenesis/pianoroll/authorship.h, src/pianoroll/authorship.cpp          EDIT changedNotes, personNotes
include/midigenesis/workspace/approval_author.h                                    EDIT personNotes, kEditedCandidateProfile
include/midigenesis/orchestration/candidate_flow.h, src/orchestration/candidates/candidate_flow.cpp   EDIT edit part, keep, apply, lookup
tests/core_standalone/mg4428_edited_candidate_check.cpp                            NEW rules, record, reading
tests/gui/test_mg4428_edited_candidate_marks.cpp                                   NEW window and command line
tests/pianoroll.cmake, tests/qt/CMakeLists.txt                                     EDIT registration
docs/cli/README.md, docs/guides/professional.md                                    EDIT one paragraph each
```

## Complexity Tracking

None.

## Fault in the code (moved from spec.md, reader ae11, 2026-12-23)

Both ways keep the child without the model's name: (src/gui/candidate_edit_window.cpp:73-80, src/cli_ws/ws_cli.cpp:1422-1428). When it is applied,
`candidateModel` (src/orchestration/candidates/candidate_flow.cpp:95-101) therefore finds no model, and the version is stored as the
person's work alone.
