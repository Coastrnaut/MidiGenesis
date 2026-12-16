# MG-3632 · MGChart revision store, recovery and SQLite index (F23)

Programme row F23. Owner decision 115, 2026-12-16.

## Scenarios

1. (P1) The machine crashes before or after a selection is published. On restart the store restores the last verified pair or reports an explicit error with the pointer unavailable. It never picks a sibling by timestamp.
2. (P1) The index is deleted or damaged. It is rebuilt from the verified JSON records alone and gives the same answers.
3. (P2) Two workspaces race to promote siblings from one parent. Only the current title owner under the lease can select; the stale promotion is refused, even if the pointer has returned to the same bytes after a rollback.
4. (P2) A reviewer rolls back a selection. The prior pair is restored with digest equality.

Edge cases: the first selection with no previous private pointer; a corrupt child receipt; a retry of an already verified transaction; a quarantined, partial or unverifiable record; the O-S-F lineage (original, private step, final).

## Requirements

- FR-1. Immutable JSON records (jobs, revisions with parent and child links, artifact hashes, receipts) are the source of truth. The SQLite index is derived and can be deleted and rebuilt at any time.
- FR-2. The index takes only verified JSON. Quarantined, partial and unverifiable items never appear in active selections; their failure records are kept and visible.
- FR-3. A selection changes one private pointer atomically after checking the expected parent revision, both file hashes and the pointer generation under the title lease. The prior and proposed identifiers are journaled first; the selected pair is read back before the switch is marked verified.
- FR-4. A stale writer is detected by generation, not by bytes. A retry of a verified transaction never creates a second promotion.
- FR-5. Recovery restores the last verified pair or reports an explicit error; an already verified commit survives restart unless its evidence fails revalidation.
- FR-6. The private step alone never advances the trusted pointer or increases the 9A follow-up allowance.
- FR-7. The installed reference is never modified. A client-provided path never chooses the trusted store.
- FR-8. The core stays Qt-free. SQLite is reached only through the existing MG-323 adapter in the Qt-linked layer; nothing is downloaded.

## Success criteria

- SC-1. Crash drills before and after each durable boundary end in the last verified pair or an explicit error, never a silent sibling.
- SC-2. Deleting the test index and rebuilding it gives identical query results, including both sibling histories, aliases and failure reasons.
- SC-3. A concurrent stale promotion is refused in 100% of race runs; rollback restores the prior pair with equal digests.
- SC-4. The O-S-F lineage is recovered and the trusted pointer and follow-up allowance are unchanged by the private step.
- SC-5. The installed reference stays byte-identical across all drills.

## Assumptions

Dependencies: MG-3629 (controller) and MG-3631 (replay cache). The current pointer and journal logic of scripts/queue_store.py is the starting behaviour; MG-3618 moves that file under scripts/experiments.
