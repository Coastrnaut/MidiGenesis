# Implementation Plan: MG-194 Transactional edit tools

**Branch**: `worktree-agent-a6be11ea8ebfa5468` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose MGL patch transactions (MG-159) as four MCP tools over workspace sessions (MG-185): `edit.preview` (dry run on a copy of
the target via `mgl::applyTransaction`; nothing stored), `edit.apply` (all-or-nothing through
`WorkspaceSessions::createCandidate`, which runs the transaction on a copy and stores exactly one candidate only on success),
`edit.undo` (removes the newest candidate of a chain after an expected-revision check and returns the parent state) and
`edit.compare` (`mgl::diffProjects` between two states of one project, bounded). Candidates gain a recorded parent and the
transaction JSON that made them. Stale base revisions are refused by the transaction engine and mapped to
`mcp.edit.stale_revision`. The user's project and file are never changed.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, `tool_support.h`), `mg_core` MGL (`loadTransactionJson`,
`applyTransaction`, `transactionToJson`, `revisionOf`, `diffProjects`)

**Storage**: none (session memory only)

**Testing**: `tests/unit/test_mcp_edit.cpp` (QtTest) and an MG-194 step in `tests/core_standalone/mcp_check.cpp`

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: native library + stdio server (toolservice layer)

**Performance Goals**: one transaction per call; bounded by existing limits (262144-byte patch, 256 ops, 10 s tool budget)

**Constraints**: no Qt, no I/O, no paths; ASCII-only tool text (byte-compared stdio goldens)

**Scale/Scope**: 1 new source, small workspace extension, 1 QtTest, docs, goldens, threat register

## Constitution Check

I native PASS. II offline, deterministic (revisions are content hashes) PASS. III toolservice only, links mg_core only PASS.
IV locks enforced by the transaction engine; the project file is never written; candidates only in memory PASS. V test-first with
red log PASS. VI no quality claims PASS. VII no third-party material PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/workspace.h      # Candidate: + parentCandidateId, transactionJson; + undoCandidate()
src/mcp/workspace.cpp                    # record parent/transaction; undoCandidate (expected revision, descendants)
include/midigenesis/mcp/music_tools.h    # + registerEditTools
src/mcp/edit_tools.cpp                   # NEW: edit.preview, edit.apply, edit.undo, edit.compare
src/mcp/tool_registry.cpp                # builtinRegistry() registers edit tools
tests/unit/test_mcp_edit.cpp             # NEW (QtTest)
tests/core_standalone/mcp_check.cpp      # + MG-194 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (added tools only)
docs/mcp/protocol.md                     # Transactional edit tools section
docs/security/threat-register.json       # T06 MG-194 mitigation implemented with test citations
```

## Migration

`Candidate` gains two fields with defaults; `createCandidate` keeps its signature and fills them. Existing tools unchanged
(byte-identical tools/list entries). Goldens refreshed by the MG-184 procedure: only added tool entries change.

## Fixtures and oracles

`mgtest::kSmallPlan` plus a two-track plan with a locked track (`lock` on LEAD) and a harmony. Oracles: the library
(`applyTransaction` on a copy for preview equality, `diffProjects` for compare equality), session snapshots (candidate ids and
revisions) before/after refused calls, revision chains for undo.

## Negative tests

Second op invalid (unknown track) -> nothing stored; locked track -> `mgl.tx.locked_track`, nothing stored; stale base revision ->
`mcp.edit.stale_revision`; full candidate storage -> `mcp.workspace.too_many_candidates`; malformed patch text; undo with wrong
expected revision, with descendants, unknown candidate; compare across projects; candidate of another project as target.

## Research citations

MG-159 patches (`specs/159-mg-159-mgl-patches/contracts/transaction.md`), MG-185 workspace contract, MCP tools page
(docs/mcp/protocol.md P6: tool errors as `isError` results, opaque handles), optimistic concurrency via content revisions
(see research.md).

## Gate

Atomic write and stale revision refusal: `test_mcp_edit::applyIsAtomic`, `test_mcp_edit::staleRevisionRefused`,
`core.mcp_standalone`, `mcp.stdio_*`; Debug/Release builds; Release + core-only CTest `mcp`.

## Complexity Tracking

No violations.
