# Implementation Plan: Build output of finished or idle work folders goes with one command

**Branch**: `feat/mg-4425-4426-cleanup` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4425-mg-4425-idle-build-trees-go/spec.md`

## Summary

`cmake/agent_slot.cmake` already knows the work folders (prepare, release, list). It gets one more action, `builds`: list
the build trees of all work folders, with `-DDELETE=ON` remove the ones that go. The rules live in one new script,
`cmake/idle_builds.cmake`, included only for this action, so that test copies of `agent_slot.cmake` alone keep working.
`cmake/build_token.cmake` writes a small record beside each token it holds, because a lock alone doesn't say who has it.

## Technical Context

**Language/Version**: CMake script mode; 3.25 as agent_slot.cmake, 3.29 for build_token.cmake (as today)

**Primary Dependencies**: git; nothing else

**Storage**: `<token folder>/<token>.owner` (two lines of text, only while the token is held)

**Testing**: CTest `governance.r6_agent_slot_builds` (made-up repository in the build tree) and new cases in
`governance.build_token`

**Target Platform**: Windows x64; Linux works through `/proc`; macOS lists only (no way to see running programs from a
CMake script), deletion is refused there

**Project Type**: repository tooling

**Performance Goals**: only trees that pass every cheap check are walked; measured 0.2 to 0.3 ms per file under load, so
about half a minute for a tree of 100,000 files

**Constraints**: standard CMake only, no shell, no operating system calls, no network (rule of the cmake/ scripts)

**Scale/Scope**: about 80 work folders, 25 full trees

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | No build change. Platform difference (running programs) in one function. Pass |
| II Offline core | Not touched. Pass |
| III Safe integrations | No network. Pass |
| V Honest verification | One planted case per rule, on made-up folders; the real clean-up is never run by a test. Pass |
| VII Privacy | Output holds local paths on the console only; nothing is written to the repository. Pass |
| Workflow | Full Spec Kit folder; no edits to the ledger. Pass |

After the design: unchanged, no violation.

## Order of the checks for one tree (cheap first, first hit decides)

1. folder: main checkout, own folder, locked, protected name in the path (matched on the text, before anything is opened)
2. `build/<name>`: protected name; no `CMakeCache.txt`; configured for another folder
3. token: a held token without a record, or with a record inside this folder
4. Git: unfinished merge etc., `git --no-optional-locks status` (doesn't touch the index)
5. last use against the 2 hours or 3 days
6. walk: size, protected entries, unreadable names, programs
7. running programs
8. with DELETE: remove at once, then go on with the next tree

## Project Structure

### Documentation (this feature)

```text
specs/4425-mg-4425-idle-build-trees-go/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/builds-command.md
└── checklists/requirements.md, removal-safety.md
```

### Source Code (repository root)

```text
cmake/agent_slot.cmake                       # ACTION=builds, header, list of actions
cmake/idle_builds.cmake                      # new: the rules, the walk, the removal
cmake/build_token.cmake                      # writes and removes <token>.owner
tests/r6/agent_slot/slot_builds_test.cmake   # new: governance.r6_agent_slot_builds
tests/governance/build_token_test.cmake      # cases for the record
tests/governance/CMakeLists.txt              # registration
docs/guides/build.md                         # the command
```

**Structure Decision**: extend the slot script; one new file for the rules, because agent_slot.cmake has 350 lines and
these rules can be read on their own.

## Complexity Tracking

No violations.
