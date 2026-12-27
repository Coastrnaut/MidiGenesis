# Implementation Plan: A merge with a theory finding waits for the person's approval

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The rule is on main (MG-745). Add (1) a whole-key cut with "+<m> more" for the approval record and the refusal message in `commitMerge`, and
(2) the ledger acceptance test `backlog.cap_0225.ac03_merge_waits_for_finding_approval` as a short core check.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: revision record scope, 2000 bytes
(`kMaxScopeBytes`, include/midigenesis/workspace/service.h:31), unchanged | **Testing**: core standalone check | **Target Platform**: Windows
x64 (CI Linux, macOS) | **Project Type**: library | **Constraints**: Qt-free; record text changes only when it would have been cut |
**Scale/Scope**: one function, one test, about 1 h

## Code read

- src/workspace/selective_merge.cpp:964-983 `commitMerge`: conflicts first (`ws.merge.conflicts`); then `semanticFindings(staged)`; without
  `options.acceptSemantic` -> `ws.merge.semantic` with "<n> semantic finding(s) need explicit approval (accept_semantic): <keys>" cut by
  `msg.resize(kMaxReasonBytes)`; with it, scope "merge; accept_semantic=<n>: <keys>" cut by `scope.resize(kMaxScopeBytes)` (can split a key).
- include/midigenesis/workspace/merge_conflicts.h:60-80 `SemanticFinding` (kind, key "semantic:<kind>:<tick>:<id>+<id>"), `semanticFindings`
  sorted by tick, kind, key.
- include/midigenesis/workspace/merge_action.h `MergeActionRequest::acceptSemantic` (merge only, never prompted); merge_action.cpp:58-60 puts
  `semantic` and `accept_semantic` into the staged report.
- tests/workspace/semantic_merge/semantic_merge_approval_check.cpp (MG-745) helpers `addNote`, `melody`, `addHarmony`, `versions`, `headScope`;
  registered as `core.r6_semantic_merge_scripted_approval` (tests/core/CMakeLists.txt:481-485).

## Design

`std::string joinKeysWithin(std::string prefix, const std::vector<SemanticFinding>& f, std::size_t limit)` (file-local in selective_merge.cpp):
append ", "-separated keys while the text plus the reserve for " +<m> more" stays within `limit`; when keys are left out, end with
" +<m> more". Used for both the message (kMaxReasonBytes) and the scope (kMaxScopeBytes). Text is byte-identical to today whenever everything
fits, so MG-745's expectations and stored records are unchanged.

New check `merge_finding_approval_check` (tests/workspace/semantic_merge/): (1) main melody, branch adds a harmony a fifth below -> staged report
lists the keys; apply without approval -> ws.merge.semantic, every key in the message, version count unchanged; with approval -> one version,
scope "merge; accept_semantic=<n>: <keys>"; (2) a branch with a parallel-fifth harmony over 200 quarter notes (many findings) -> approved scope
<= 2000 bytes, starts with "merge; accept_semantic=<n>:", every listed key is a whole key from `semanticFindings`, ends with " +<m> more" where
m = n - listed; refusal message ends the same way; (3) clean merge -> scope "merge".

## Constitution Check

One merge action, one service; refusal writes nothing. PASS. Stored records replay unchanged; only new over-long records differ. PASS. Song
kinds: workspace songs (merges exist only there). PASS. Qt-free, offline, no provider, spend or metric rows; no GUI change. PASS.
Post-design: PASS.

## Project Structure

```text
src/workspace/selective_merge.cpp
tests/workspace/semantic_merge/merge_finding_approval_check.cpp
tests/core/CMakeLists.txt
```

## Complexity Tracking

About 1 h; no split.
