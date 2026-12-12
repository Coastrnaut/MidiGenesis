# Implementation Plan: Stale proposal accepted only when scope and read set are disjoint

**Branch**: `feat/mg-1226-1239-workspace` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-1238 unit (`stale_proposal.h/.cpp`) with `acceptIfDisjoint`: unmoved head -> plain acceptance
(`semantic_check` not_needed); moved head -> MG-1238 context check (refuse `ws.proposal.context_stale`), then place the
proposal's scope notes onto the head (`placeOnHead`), run MG-745 `semanticFindings` with the head as current and the
placed version as proposed (refuse `ws.proposal.semantic`), else commit through `WorkspaceService::commit` against the
head token with the declared scope. The result carries a `SemanticCheck` value and `semanticCheckJson`. The default
acceptance (`acceptScopedProposal`, `acceptWithContext`) is unchanged.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace service, scoped_accept, merge_conflicts
semanticFindings, generators edit) · **Storage**: none new · **Testing**: Qt-free core check
`core.workspace_stale_accept` · **Target Platform**: Windows x64 (record), Linux, macOS · **Project Type**: Qt-free
core library · **Performance Goals**: one semantic pass per acceptance · **Constraints**: mg_core Qt-free; single
commit path; no silent rebase (only with the explicit option) · **Scale/Scope**: additions to two files and one check

## Constitution Check

- Studio 2.0 single commit path, lock checks, stale refusal: placement commits against the current head token through
  `commit`, with declared scope; whole-head refusal stays the default. PASS
- Test-first with planted failures (whole-head refusal, scope-only check, semantic-blind placement). PASS
- Qt-free core. PASS

## Project Structure

```text
include/midigenesis/workspace/stale_proposal.h   + SemanticCheck, DisjointAccept, placeOnHead, acceptIfDisjoint,
                                                   semanticCheckJson
src/workspace/stale_proposal.cpp
tests/core_standalone/workspace_stale_accept_check.cpp, tests/workspace/CMakeLists.txt
```

## Complexity Tracking

None.
