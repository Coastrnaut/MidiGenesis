# Implementation Plan: The caller that has waited longest gets the next build token (MG-4906)

**Branch**: `tools/token-queue-mg4906` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4906-mg-4906-token-queue/spec.md`

## Summary

`cmake/build_token.cmake` gets a waiting line. A caller that finds no token leaves a ticket, an empty file whose name holds
everything, and renames it at every look as its sign of life. While it waits it also holds a lock on a file of its own, so a new
call from its folder sees at once whether it still runs. While an earlier ticket of the same pool and limits is waiting, a caller
tries no shared token. The code is written already (a74aec519e, repaired up to 206f9ed506); this plan describes it.

## Technical Context

**Language/Version**: CMake script (`cmake -P`), the version the repository already asks for

**Primary Dependencies**: none new

**Storage**: empty files in `<token folder>/queue/` (one ticket and one lock file per waiting caller); one more kind of line in `<token folder>/waits.log`

**Testing**: CTest `governance.build_token_queue` (`tests/governance/build_token_queue_test.cmake`, 14 cases, limit 900 s), and the
unchanged `governance.build_token`, `_pools` and `_reserve`

**Target Platform**: Windows, Linux and macOS, as the wrapper itself

**Project Type**: build tooling; no product code

**Performance Goals**: none beyond the existing look every 15 seconds

**Constraints**: no caller may block another for ever; only `file(LOCK ... GUARD PROCESS)` on a
token file grants a token; the lock file of a ticket only shows that its caller runs

**Scale/Scope**: about 10 to 20 folders of one computer

## Constitution Check

- I, native toolchains: CMake only; no personal path is written. PASS.
- II, offline core: no product code, no network. PASS.
- III, optional integrations: no new dependency. PASS.
- V, proportionate verification: one focused test, scope full (CI and by name, not in the gate), plus the wrapper's existing tests.
  What has not run through CTest yet is said in quickstart.md. PASS.
- VI, honest claims: the effect is measured after the roll-out (SC-004), not promised. PASS.
- Workflow: the code was written before this folder. The lead asked for the folder afterwards; the spec describes the code as it
  is. Noted, not a violation of the rule that the folder exists before the merge.

After the design: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4906-mg-4906-token-queue/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/waiting-line.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
cmake/build_token.cmake                         the waiting line; its header is the reference text
tests/governance/build_token_queue_test.cmake   new, 14 cases, each with a token folder of its own
tests/governance/CMakeLists.txt                 registers governance.build_token_queue
tests/gate_scope.cmake                          scope full
tests/governance/dispositions.json              the entry of the new test
tests/test-audit.tsv                            one new row (generated list, last commit; still to do)
```

**Structure Decision**: everything stays in the one wrapper file, because each folder uses its own copy of it.

## Complexity Tracking

No violations.
