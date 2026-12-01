# Implementation Plan: MG-383 Version diff

**Branch**: `worktree-agent-aec94cfe4f4226745` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Add Qt-free `include/midigenesis/workspace/version_diff.h` / `src/workspace/version_diff.cpp`: `diffEnvelopes(from, to)`
compares two revision envelopes by identity (notes and tracks by stable ID, chords by start tick, sections by start bar,
constraints by ID, plan by state/hash/detach reason, song settings, and every lock kind separately) and returns sorted
change lists plus a plain summary. `diffVersions(service, from, to)` resolves revision ids, branch heads and named
versions through the existing verified reads (snapshotAt, snapshot, snapshotNamed) and compares them. No writes, no
provider. Existing comparisons (orch::upstreamChange, MG-445 timeline comparison, workbench diff) stay unchanged; this
is the identity-level diff that MG-384/MG-385 build on.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX | **Primary Dependencies**: mg_core workspace (envelope, service, named
versions), orchestration lock summary (regions) | **Storage**: none (read only); no migration | **Testing**:
`core.workspace_version_diff_standalone`: hand-built fixtures (add/remove/move by start/move by track/field changes;
each lock kind on and off; chord, section, constraint, plan state and song setting changes; identity -> empty); a
brute-force oracle written in the test (linear scans over every ID, its own field comparison) against 500 seeded random
edit sequences; determinism (two runs equal); diffVersions by revision id, branch name and named version, unknown ->
ws.diff.unknown, counts of versions/events unchanged; 100,000-note timing reported (bound asserted only in optimized
builds) | **Target Platform**: Windows x64 | **Project Type**: Qt-free core library | **Performance**: O(n log n) by
sorting IDs | **Constraints**: no network, no writes

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass |
| III Modular | Pass: one header; reused by MG-384/385 |
| IV Bounded input | Pass: works on validated envelopes; field lists fixed |
| V Test-first | Pass: red phase before implementation |
| VI Honest | Pass: timing reported as measured on this host only |
| VII Privacy | Pass: summary has counts and ids only |

Post-design re-check: pass.

## Interfaces

[contracts/version-diff.md](contracts/version-diff.md); [data-model.md](data-model.md).

## Thread and transaction boundaries

Pure function plus read snapshots through the service on the store-owning thread; nothing is written.

## Project Structure

```text
include/midigenesis/workspace/version_diff.h; src/workspace/version_diff.cpp     (new, mg_core)
tests/core_standalone/workspace_version_diff_check.cpp; tests/workspace_alternatives.cmake
docs/round3/research/mg-383-version-diff.md; source S731 (git-diff rename detection)
```

## Complexity Tracking

None.
