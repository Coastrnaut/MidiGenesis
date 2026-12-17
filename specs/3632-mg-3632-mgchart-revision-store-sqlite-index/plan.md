# MG-3632 plan

Technical context: C++20. The JSON store, journal, lease and pointer logic live in the Qt-free core beside the MG-3629 controller and replace the behaviour of scripts/queue_store.py (lock and title lookup at review_queue.py:83 and queue_store.py:16, journal and prior-pointer check at queue_store.py:34-98 at 27fd91429). The SQLite index lives in the Qt-linked layer through the MG-323 adapter (include/midigenesis/workspace_qt/sqlite_store.h); no new dependency and no download.

Write path: persist immutable parent and candidate receipts; take the title lease; journal prior and proposed identifiers with the pointer generation; swap the private pointer atomically (write a new file, then rename); read the selected pair back; mark the switch verified. Each step is a durable boundary for the crash drills. Recovery replays the journal: a verified commit stays unless its evidence fails revalidation, an unverified one rolls back to the prior pair, and anything else is an explicit error with the pointer unavailable.

Index: a rebuild command scans the JSON store, verifies each record's hashes and inserts only verified ones; quarantined, partial and unverifiable items go to a failure table that active queries exclude. The index answers lineage, sibling and alias queries; it never decides a selection.

Constitution check: Principle II (core offline and Qt-free; the index is in the Qt layer), VII (provenance kept in JSON). Pass.

Tests: `core.revision_store_recovery` (crash before and after each boundary, first selection, corrupt child, retried verified transaction), `core.revision_store_lease` (sibling race, stale promotion after rollback), `workspace_qt.revision_index_rebuild` (delete and rebuild, siblings, aliases, failures), `cli.revision_lineage_osf` (O-S-F lineage, allowance unchanged), all with the installed reference hashed before and after.
