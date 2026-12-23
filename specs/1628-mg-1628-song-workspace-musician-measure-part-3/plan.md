# Implementation Plan: Each phrase names the roles that produced it

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a derived "authors" summary (assistant roles in first-touch order, plus whether a person, an import or the system
changed the phrase) to MG-3048's phrase lineage record, its JSON and its check. Nothing is stored.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: none | **Testing**: one
mode in the existing reports check program | **Target Platform**: Windows x64 (CI Linux, macOS) | **Constraints**:
existing record fields and checks unchanged | **Scale/Scope**: about 1 h

## Code read

- include/midigenesis/workspace/phrase_lineage.h:15-45 `LineageStep{author, authorType, role, ...}`, `PhraseLineage{steps, ...}`,
  `phraseLineage`, `verifyPhraseLineage` (codes lineage.step/.count/.references/.closed/.phrase), `phraseLineageJson`.
- src/workspace/phrase_lineage.cpp:60-87 `read()` fills author, authorType ("user" | "system" | "agent"), role;
  :163-195 `verifyPhraseLineage` recomputes the record and compares steps; :197-230 `phraseLineageJson`.
- include/midigenesis/workspace/service.h:46 `kImportAuthor = "import"` (imported versions: authorType user, author "import").
- tests/cli/studio/reports/song_lineage_check.cpp:52-113 `lineage()`, :210-240 `lineageFalse()` (planted false records via
  `rejected(name, code, ...)`); tests/cli/studio/reports/reports.cmake:14, 27-28 (`mg_reports_test(name program mode)`).

## Design

- phrase_lineage.h: `struct PhraseAuthors { std::vector<std::string> roles; bool person = false, imported = false,
  system = false; bool operator==(const PhraseAuthors&) const = default; }`; `PhraseLineage::authors`;
  `PhraseAuthors phraseAuthorsOf(const std::vector<LineageStep>& steps)` (oldest first; agent steps add `role` once;
  authorType user with author `kImportAuthor` -> imported, other user -> person; system -> system).
- phrase_lineage.cpp: `phraseLineage` sets `authors = phraseAuthorsOf(steps)` at the end (open records: from the steps read);
  `phraseLineageJson` adds `"authors": {"roles": [...], "person": b, "import": b, "system": b}`; `verifyPhraseLineage`
  after the steps check: `record.authors != phraseAuthorsOf(record.steps)` -> `lineage.roles` "the roles are not the
  ones of the listed versions".
- Studio view of the lineage (if it lists fields by hand): a split for the studio window slot to show "Made by: melody,
  arranger; edited by a person".

## Constitution Check

Qt-free; offline; no provider, spend or metric rows; no prompt or transcript read. PASS. Stored data unchanged (derived).
PASS. Song kinds: workspace songs. PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/phrase_lineage.h
src/workspace/phrase_lineage.cpp
tests/cli/studio/reports/song_lineage_check.cpp   (new modes roles, roles_false)
tests/cli/studio/reports/reports.cmake
```

## Complexity Tracking

About 1 h; no split.
