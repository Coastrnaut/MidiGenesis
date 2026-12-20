# Implementation Plan: Reproduce names the decision that saved the plan (MG-2635)

**Branch**: `feat/g-mgl-extends` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

In the workspace branch of `studio reproduce` (src/cli/studio/studio_reproduce.cpp), after the snapshot is read, walk
first parents with `snapshotAt` while the parent's plan state is attached and its plan hash equals the replayed
version's; the last version reached is the saving decision. Its attribution comes from the version record (author,
reason, sequence) and `revisionMetadata` (operation). The result goes into `plan_saved_by`; the output schema names it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_studio_cli, workspace service | **Storage**: the song
workspace (read only) | **Testing**: new Qt test tests/cli/studio/reproduce/test_mg2635_plan_saved_by.cpp,
`backlog.r8_362.ac01` (in-process `wscli::run`); `cli.r6_studio_reproduce_mgl` unchanged
**Target Platform**: Windows x64 of record; Linux/macOS CI | **Project Type**: CLI
**Constraints**: offline, read-only, bounded walk (10,000 versions); interface index regenerated for the output schema

## Constitution Check

- Offline default, no provider: PASS (read-only local workspace).
- Qt-free core: studio_reproduce is in mg_studio_cli, unchanged linkage: PASS.
- Honest claims: the test checks the named versions against the ids returned by import and apply: PASS.
Post-design: PASS.

## Project Structure

```text
src/cli/studio/studio_reproduce.cpp                         # plan_saved_by + schema
tests/cli/studio/reproduce/test_mg2635_plan_saved_by.cpp    # backlog.r8_362.ac01
tests/cli/CMakeLists.txt                                    # registration in the Qt block
tests/resources/generated/reference/interfaces/interface-index.json  # if the schema change is indexed
```

## Complexity Tracking

None.
