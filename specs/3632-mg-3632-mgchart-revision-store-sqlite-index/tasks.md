# MG-3632 tasks

- [x] T001 Define the immutable JSON records (job, revision with parent and child, artifact hash, receipt) and the journal entry in the Qt-free core (src/core).
- [x] T002 [US1] Implement the write path with lease, journal, atomic pointer swap and readback; crash drills in `core.revision_store_recovery`.
- [x] T003 [US1] Implement recovery from the journal (restore last verified pair or explicit error); first selection, corrupt child and retried transaction in `core.revision_store_recovery`.
- [x] T004 [US3] Detect stale writers by pointer generation; sibling race and stale promotion after rollback in `core.revision_store_lease`.
- [x] T005 [US2] Add the rebuildable index through the MG-323 adapter (src/workspace_qt) with a failure table; `workspace_qt.revision_index_rebuild`.
- [x] T006 [US4] Rollback with digest equality and the O-S-F lineage in `cli.revision_lineage_osf`; confirm the private step leaves the trusted pointer and 9A allowance unchanged.
- [X] T007 Hash the installed reference before and after every drill; update docs/cli/README.md. (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: every drill section of revision_store_check hashes the installed reference before and after (revision_store_check.cpp:77-284); core.revision_store_recovery, core.revision_store_lease and core.revision_lineage_osf passed; docs/cli/README.md:619-620 names the store)

Notes (2026-12-16): T006 is proven by `core.revision_lineage_osf` (library check; the CLI commands come with the CLI and MCP parity work, F25). T007: the installed reference is hashed in that check; the CLI section of docs/cli/README.md names the store as a library for now.
