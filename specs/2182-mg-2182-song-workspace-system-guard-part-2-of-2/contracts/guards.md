# Contract: MG-2182 guards (mg_core)

## Partial acceptance (orchestration/selective_acceptance.h)

```text
std::string selectionKey(const AcceptanceSelection&);
struct PartialConfirmation { std::string previewHash; std::string selectionKey; };
PartialConfirmation confirmPreview(const SelectivePreview&);
Result<ws::CommitResult> acceptSelection(ws::DocumentBridge& person, const SelectivePreview& preview,
                                         const PartialConfirmation& confirmed, std::string label);
```

Order of checks in the new overload: `cand.partial.unsafe` (as today), then `cand.partial.selection_changed`
("the selection changed since you confirmed (<confirmed key> -> <current key>); confirm the new preview"), then
`cand.partial.preview` (as today), then the commit and its service errors. Every refusal writes nothing. The
`std::string_view confirmedHash` overload is unchanged.

## Time lock (core/region_locks.h)

Unchanged. Asserted: under aspect "time", changes of velocity, articulation and controller values in range give no
violation; start, length, addition and removal give `region:<id>`, and `describeLockViolations` names "time lock" and
the reason; a song-folder commit with such a change is refused `ws.service.locked`.

## Merge recheck (workspace/merge_conflicts.h, selective_merge.h)

Unchanged. Asserted for write skew: `semanticFindings` lists the finding between the two new parts;
`commitMerge` refuses `ws.merge.semantic` without `acceptSemantic` and stores one version with it.

## Screen objectives

```text
// analysis/originality_screen.h
inline constexpr const char* kScreenObjectiveCode = "orch.revision.screen_objective";
bool isSimilarityScreenMeasure(std::string_view id);
```

- `proposeRevisions`: for each given objective, a screen measure fails with `orch.revision.screen_objective`, message
  "objective '<id>' is a similarity screen; screens are guards against copying and are never optimised", before the
  registry check; nothing is generated.
- `validateLoopOptions`: a located constraint whose kind is a screen measure returns "located constraint <kind> names a
  similarity screen; screens are guards against copying and are never optimised" (refused as `orch.auto.loop.options`).
