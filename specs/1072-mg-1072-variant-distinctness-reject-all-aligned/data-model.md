# Data model: MG-1072

## DistinctKey (text)
`ev1:` + 64 lowercase hex. Computed from canonical event lines (see contracts/distinctness-and-reject-all.md).
Equal keys = equal canonical events within the compared scope.

## TrackKeying (enum)
`StableId` (candidates of one song) | `Order` (free compositions).

## VariantResult (extended, record `mg.variant.result/1`)
| Field | Type | Rule |
|-------|------|------|
| distinctKey | optional text (JSON `distinct`) | stored results only, new records only |
| distinctAs | optional int (JSON `distinctAs`) | earliest earlier stored index of the job with the same key; absent when first of its group |
Existing fields unchanged; `sameAs` (equal record hash) unchanged. Records without the members parse and re-serialize
to identical bytes.

## DistinctGroup (view only)
| Field | Type |
|-------|------|
| key | DistinctKey |
| members | indices, ascending; first = representative |
`VariantJobView::distinctGroups()`, `distinctCount()` = groups.size(), `unknownKeys` = stored rows without a key.

## RejectAllResult
| Field | Type | Rule |
|-------|------|------|
| rejected | record hashes, storage order | each got one `candidate.rejected` event in the one transaction |
| skipped | (record hash, reason) | reason: `approved`, `revise`, `rejected`, `already_rejected` |
| nothingToReject | bool | true when `rejected` is empty; nothing written |

## AlignedAudition
| Field | Type | Rule |
|-------|------|------|
| bar | int | 1-based selected bar |
| originTick | per variant Tick | `timeMap.barToTick(bar - 1)` |
| originSeconds | per variant double | `timeMap.tickToSeconds(originTick)` |

## NoteRelease
`{ variant, channel, pitch }`, sorted by (channel, pitch), unique.

## AlignedSwitch
`{ toSeconds, resume, text, release }`; `toSeconds` never before the target's origin.

## AlignedStop
`{ release, allNotesOff (channels ascending), cleared = true, resetSeconds = current variant's originSeconds }`.

State of an audition (held by the caller, MG-1073 panels): idle → playing(i) → (switch) playing(j) → stop/cancel → idle
(cleared). Nothing in the state touches the workspace.
