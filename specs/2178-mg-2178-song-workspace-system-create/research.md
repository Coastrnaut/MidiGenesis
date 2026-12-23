# Research: MG-2178

## R1 Stored chain, not read-time recompute
- Decision: store `recordHash` at save time and compare on validate.
- Rationale: the AC's fail case "re-hashes edits on read and accepts them" is exactly a read-time recompute with no
  stored value. A stored value detects any single altered field; a writer who rewrites every later hash too is not
  detected (trusting-reader limit, documented).
- Alternatives: external anchor (signature, published head hash) - needs keys and a place to publish; out of scope.

## R2 Where the hash is computed
- Decision: in WorkspaceService before `insertRevision` (service.cpp:471 root, :832 commit), reading parents' stored
  hashes in the same write transaction; the stores only persist the value.
- Rationale: both stores share one rule; only the service writes versions (grep: no other insertRevision caller).
- Alternative: compute in SqliteWorkspaceStore like the audit chain (sqlite_store.cpp:1463) - would need a second copy
  in MemoryWorkspaceStore.

## R3 Field layout
- Decision: SHA-256 over a fixed-order, length-prefixed list: id, sequence, branch, envelopeHash, scoreHash, planState,
  planHash or "-", constraintHash, lockHash, author, reason, scope, createdAt (canonical UTC text), engineVersion or "-",
  buildCompiler, buildFpMode, buildType, then each parent's id and recordHash or "-" (unchained parent).
- Rationale: every field the AC calls revision or provenance (MG-645 build record, engine version) is covered.

## R4 Restore and archives
- Decision: restore copies the database (restoreBackupAsNewWorkspace / restoreCopyAsNewWorkspace), so record_hash
  travels unchanged; no code computes hashes for old versions (FR-009). A test opens a restored copy and validates.

## R5 Report shape
- Decision: `revisionChain {status, chained, unchained, brokenAt, broken:[{revision, reason}] (<= 20), moreBroken}`,
  reasons `fields_changed | parent_link_changed | hash_damaged | parent_missing`; problems line
  `revision_chain_broken: version <id>: <reason>`; exit code unchanged (existing problem exit).
