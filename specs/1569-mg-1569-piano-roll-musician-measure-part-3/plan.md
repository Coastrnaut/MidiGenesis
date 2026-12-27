# Implementation Plan: MG-1569 Listening notes keep their links

**Branch**: `spec/mg-1569-listening-notes` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free store for listening notes in the song workspace, modelled on MG-503 annotations (versioned events, the person only). A revision request (MG-505) and a preference (MG-504) gain an optional `listeningNote` key written only when set, so older records keep their bytes. The note's view joins its links from the stored requests and preferences, and the answering edit from the request's child. A "Listening notes" tab in the compare dock saves, lists and reopens notes through `openCandidate` and `setSideA`.

## Technical Context

**Language/Version**: C++20; mg_core for the store (no Qt, no network); Qt Widgets for the tab.
**Primary Dependencies**:
- `orch::validatePersonText` and the versioned-event pattern of include/midigenesis/orchestration/candidate_annotations.h.
- `RevisionRequestSpec`/`RevisionRequestView` (revision_request.h:47-100) and the optional-key pattern of `revises` (revision_request.cpp:88, 353).
- `PreferenceInput`/`PreferenceRecord` (preference_feedback.h:41-60) and the optional `section` key (preference_feedback.cpp:55, 96).
- `CandidateRecord::candidateRevision` (candidate_store.h:57-62) as the source revision.
- `CompareDock::openCandidate` and `setSideA` (src/gui/compare_dock.h:60-64) for the reopen.
**Storage**: workspace events `listening.note` with blob schema `mg.listening.note/1`, in the transaction pattern of MG-503.
**Testing**:
- Core: tests/core_standalone/listening_notes_check.cpp, registered as core.listening_notes in tests/candidate_feedback.cmake (pattern of lines 17-20) (store, links, versions, refusals, byte identity of old request and preference records).
- User's way: tests/gui/test_mg1569_listening_notes.cpp (`mg_studio_tests`), registered as backlog.cap_0200.ac03_listening_note_links.
**Constraints**: no MGL schema or grammar change; MG-511 comparison journey gains the notes (its fingerprint changes only for songs that hold notes); nothing is sent to a provider.
**Scale/Scope**: about 4-5 h, so a split is proposed: A = store and links (FR-001, 002, 005, core test), B = the tab and the reopen (FR-003, 004, the GUI test).

## Design

1. `include/midigenesis/orchestration/listening_notes.h`: `ListeningNoteSpec { pair (A, B record hashes; A = "" for the base), candidate, fromBar, toBar, text }`, `saveListeningNote`, `listeningNote(id)`, `listeningNotes(task)`, `ListeningNoteView` with `revision` (the candidate's `candidateRevision` copied at save time), `requests`, `answers`, `preferences`, versions. Errors `orch.listening.not_permitted`, `orch.listening.text`, `orch.listening.pair`, `orch.listening.candidate`.
2. revision_request.cpp and preference_feedback.cpp: an optional `listeningNote` id, checked to exist and to name a note of the same task (`orch.revision.note`, `orch.preference.note`), written only when set.
3. Links are read, never stored twice: `listeningNote(id)` scans the task's requests and preferences for the id; answers are those requests' `child`.
4. Reopen (GUI): `openCandidate(note.candidate)`, `setSideA(note.pairA)`, and the side-B version shown is the stored candidate revision; the status line names that revision and, when it is not the head, says so ("Revision <id>, not the current head").
5. MG-511 `comparison_journey` includes every note version and link (read-only).

## Constitution Check

- mg_core stays Qt-free and network-free. PASS
- Offline by default, no provider payload unless included by the person (MG-505 unchanged). PASS
- Transactional, validated writes through the workspace service; old record bytes kept. PASS
- Owned files untouched: candidate_record.cpp, candidate_flow.cpp undo/apply, service.cpp authorship and approvals. PASS

## Project Structure

```text
include/midigenesis/orchestration/listening_notes.h, src/orchestration/listening_notes.cpp
include/midigenesis/orchestration/revision_request.h, src/orchestration/revision_request.cpp
include/midigenesis/orchestration/preference_feedback.h, src/orchestration/preference_feedback.cpp
src/orchestration/comparison_journey.cpp
src/gui/listening_notes_panel.{h,cpp}, src/gui/compare_dock.cpp
tests/core_standalone/listening_notes_check.cpp, tests/candidate_feedback.cmake, tests/gui/test_mg1569_listening_notes.cpp
```
