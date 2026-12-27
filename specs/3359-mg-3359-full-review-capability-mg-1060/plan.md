# Implementation Plan: Accept parts of two candidates together (MG-3359)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Additive, Qt-free, in mg_core. Nothing existing changes behaviour.

1. **include/midigenesis/orchestration/selective_acceptance.h** (after `proposeSelection`):
   - `struct AcceptancePart { std::string candidate, candidateHash; AcceptanceSelection selection; };`
   - `inline constexpr std::size_t kMaxCombinedParts = 8;`
   - `struct CombinedPreview { std::string target; std::vector<SelectivePreview> parts; std::vector<DependencyProblem> problems; ws::RevisionEnvelope proposed; std::string currentToken; ws::BranchId targetId; std::string previewHash; ws::VersionDiff diff; bool safe() const; std::string summary() const; };`
     `safe()` is true only when `problems` is empty and every part is safe.
   - `Result<CombinedPreview> previewCombined(ws::WorkspaceService&, std::string_view target, const std::vector<AcceptancePart>&);`
   - `Result<ws::CommitResult> acceptCombined(ws::DocumentBridge& person, const CombinedPreview&, std::string_view confirmedHash, std::string label);`
   - New `DependencyKind::Overlap` with name "overlap" appended at the end of the enum (existing names and values unchanged).
2. **src/orchestration/selective_acceptance.cpp**:
   - `previewCombined`: refuse `cand.combined.parts` for 0 or more than 8 parts. Preview each part with the existing
     `previewSelection` (same target). All part previews must carry the same `staged.merge.currentToken`; else
     `ws.service.stale`. Overlap check over every pair (spec Clarifications): tick ranges from each part's
     `staged.merge.scope` (none = whole song), track sets (empty = all), chords/sections flags; each overlap adds a
     `DependencyKind::Overlap` problem naming both parts' indexes, the shared bars and tracks.
     Fold: `result = head envelope` (part 0's `staged.merge.current`); for each part i, `ws::mergeEnvelopes(&head, result,
     part_i.staged.merge.proposed, MergeScope{})`; its conflicts become Conflict problems tagged with the part index; the
     merged `proposed` becomes `result`. With one part, `proposed` is that part's proposed envelope (no merge call), so the
     hash equals the MG-508 preview hash (FR-006). `previewHash = ws::envelopeHash(result)`,
     `diff = ws::diffEnvelopes(head, result)`.
   - `acceptCombined`: `cand.partial.unsafe` unless safe; `cand.partial.preview` unless confirmedHash and the recomputed
     hash equal `previewHash`; then `person.acceptCombined(...)`.
3. **include/midigenesis/workspace/document_bridge.h / src/workspace/document_bridge.cpp**: new
   `acceptCombined(RevisionEnvelope proposed, std::string_view baseToken, const std::vector<PartRecord>& parts, std::string label,
   const std::optional<BranchId>& origin)` beside `acceptPartial` (~227), with `struct PartRecord { RevisionId candidate;
   std::string candidateHash; std::string selection; };`. Same body shape: `requireOrigin`, token check, `ChangeKind::Approval`,
   scope "combined partial" + candidate ids, one Approve decision whose rationale is
   "combined partial: <cand> <hash> (<selection>); ...; preview <hash>: <label>". If the rationale would exceed
   kMaxReasonBytes (2000) it is refused `cand.combined.too_long` before writing (never truncated). One version, one decision,
   one transaction (submitRequest). No merge parents.

Undo (FR-007) uses the existing `DocumentBridge::undo()`; the test checks it restores the exact previous envelope hash.

Test: new tests/core_standalone/combined_acceptance_check.cpp, registered in tests/candidate_decisions.cmake after
core.selective_acceptance_standalone (~23): `backlog.mg_3359.ac01_verse_and_chorus_together`, mg_core only, pass
"combined_acceptance_check: OK". Fixture as selective_acceptance_check.cpp builds it (MemoryWorkspaceStore, a head with 16
bars, sections verse 1-8 and chorus 9-16, two candidate branches A and B saved with ws::saveCandidate).

Split **MG-3359-gui** (studio window slot): letting the person pick parts from two compared candidates in compare_dock.cpp /
candidate_decisions_panel and calling previewCombined/acceptCombined. Not part of this feature's tasks.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (selective acceptance, merge, document bridge, workspace service)

**Storage**: existing revision and decision records; no schema change

**Testing**: `^backlog\.mg_3359\.`; rerun `^core\.selective_acceptance`

**Target Platform**: Windows x64 record; Linux, macOS

**Project Type**: library

**Performance Goals**: up to 8 parts on a 16-bar song in under 1 s

**Constraints**: Qt-free; no change to existing preview/accept behaviour or stored decisions; one atomic commit

**Scale/Scope**: 2 headers, 2 sources, 1 test, 1 CMake edit

## Constitution Check

- Single durable workspace service; one atomic validated commit through the bridge; stale and locked refused by the service. PASS.
- No competing mutable scores: candidates are read only, never changed. PASS.
- Stored projects replay unchanged; a missing field takes the old route (no stored field added). PASS.
- Qt-free core. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/selective_acceptance.h
src/orchestration/selective_acceptance.cpp
include/midigenesis/workspace/document_bridge.h
src/workspace/document_bridge.cpp
tests/core_standalone/combined_acceptance_check.cpp
tests/candidate_decisions.cmake
```

## Complexity Tracking

None.
