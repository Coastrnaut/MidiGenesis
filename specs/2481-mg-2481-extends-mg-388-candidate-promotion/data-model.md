# Data model: MG-2481

## PromotionState
ready | stale | not_candidate | name_taken | already_promoted (checked: not_candidate, stale, already_promoted, name_taken, ready)

## PromotionPreview
- candidate (revision id), candidateHash (stored), chosenHash, role (author without "agent:")
- base (first parent; the candidate itself when it has none), baseHash
- targetBranch / targetHead / targetHash (optional, when a target is named)
- state, promotedTo (branch name, already_promoted only)
- notes: NoteChange list (base -> candidate), deltaCurrent (false when stale), otherChanges (count of non-note changes)
- text()

## NoteOrigin
base | candidate | later

## LineageEntry
- note, track, origin, revision (the version credited), fields (changed fields; empty for base), alsoCandidate (later edit of a note the candidate changed)

## PromotionLineage
- branch, candidate, base, head; entries (by note id); removed (note ids the candidate removed)

## Validation
- unknown version: ws.service.revision; lineage of a branch that is not an alternative forked from a promoted candidate: ws.promote.lineage
