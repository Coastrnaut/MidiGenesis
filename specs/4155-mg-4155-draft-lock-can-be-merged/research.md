# Research: MG-4155

## R1 Which outcome of AC-2
- Decision: name the lock as left out (`lock_not_merged`) and merge the rest.
- Rationale:
  - The MG-385 contract (merge_conflicts.h:8-9) already says "locks are changed only by unlocking first".
  - MG-3563 names region locks the same way (selective_merge.cpp:770).
  - The service rule (service.cpp:613) needs kind `lock_change` and would have to change inside a merge commit to
    take the lock, and service.cpp approvals belong to another slot.
- Alternatives:
  - Merge the lock after a yes: this needs a merge commit of kind lock_change. It is left for a later id.

## R2 Where to cut
- Decision: on the incoming side, before decisions.
- Rationale: one place covers the direct decisions, the conflict answers, the whole-track answers and every door.
- Alternatives:
  - Strip the locks from `proposed` at the end. Then conflict answers applied later (resolveConflicts) would still bring
    the lock back.

## R3 Matching items
- Decision: tracks and notes by number (equal numbers mean the same item after MG-3559, :565), chords by start tick and
  sections by start bar, the same keys the merge uses (:705-719).
