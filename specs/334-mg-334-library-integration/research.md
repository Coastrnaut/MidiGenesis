# Research: MG-334 Library integration

## R1 - Identity, not path

- **Decision**: Entries are keyed by the MG-318 workspace UUID (version 7), minted once and never derived from names
  or paths (S367 in the register). S593: path references break on rename or move; Windows link tracking resolves
  moved files by a volume object identifier, which copies do not keep, and its heuristic search looks four directory
  levels down. A copied workspace keeps its identity, so two locations with one identity are reported ambiguous.
- **Rationale**: A path changes on move; a title is not unique; copies share the identity, so a copy is detected as
  ambiguous rather than silently chosen.
- **Alternatives**: path keys (rejected: move breaks them); content hash (rejected: changes every edit).

## R2 - Rebuildable index

- **Decision**: The library file holds only derived data plus last-opened times; it can be deleted at any time.
  Atomic write (temporary sibling + rename, as MG-332 exports).
- **Rationale**: autocreator.md section 5 "Library is rebuildable index only".

## R3 - Scan safety

- **Decision**: Read-only database opens; no symlink/junction following; depth 4 by default (as the S593 heuristic) and
  entry bounds; the lock is only
  probed (MG-332 probeLock never writes).
- **Rationale**: Scanning must not change songs or take locks the studio needs.

## R4 - Interrupted sessions

- **Decision**: Crash = lock description still says "held" while no process holds the lock (MG-325 diagnosis);
  unfinished composer work = MG-330 session record with tasks queued/running/interrupted or proposals
  staged/restaged.
- **Rationale**: Both are stored facts; nothing is inferred from timing.

## Sources

S593 Microsoft Learn, Distributed Link Tracking and Object Identifiers. Note:
docs/round3/research/mg-334-library-integration.md.
