# Implementation Plan: Proposals record the base revision of their context

**Branch**: `feat/mg-1226-1239-workspace` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free unit `stale_proposal` in the workspace library adds `ProposalContext` (base revision id and token,
scope tracks and tick range, extra read tracks) built from the snapshot a scoped proposal (MG-1059 `ScopedProposal`)
was made on, and `contextFindings(base, head, context)`, a pure comparison of the base and head scores over the read
set (chords, key, meter and tempo, form boundaries, scope tracks, read tracks) that reports kind, 1-based bars and
tracks. `checkProposalContext(service, context, branch)` reads both versions; `acceptWithContext` refuses a proposal
with any finding with `ws.proposal.context_stale` before any write. MG-1239 extends the same unit with acceptance of a
moved head.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace service, generators edit
`ScopedProposal`, core score) · **Storage**: none new (the context is a value kept beside the proposal) ·
**Testing**: Qt-free core check `core.workspace_proposal_context` · **Target Platform**: Windows x64 (record), Linux,
macOS · **Project Type**: Qt-free core library · **Performance Goals**: linear in notes and chords of the two
versions · **Constraints**: mg_core Qt-free; no change to existing acceptance (`acceptScopedProposal`) · **Scale/Scope**:
one header, one source, one check

## Constitution Check

- II deterministic local core: pure comparison, sorted output. PASS
- V test-first with planted failures: chord rewrite must be named (silent commit fails); rename must give 0 findings
  (flag-on-any-move fails). PASS
- Studio 2.0: the context never bypasses the single commit path; refusal happens before any write. PASS

## Project Structure

```text
include/midigenesis/workspace/stale_proposal.h   ProposalContext, ContextFinding, contextOf, contextFindings,
                                                 checkProposalContext, acceptWithContext
src/workspace/stale_proposal.cpp
tests/core_standalone/workspace_proposal_context_check.cpp, tests/workspace/CMakeLists.txt
```

## Complexity Tracking

None.
