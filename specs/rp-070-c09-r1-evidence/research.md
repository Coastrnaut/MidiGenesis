# Research decisions: RP-070 (C09-R1)

## D1 Verification order
- **Decision**: identity (OpenAlex by arXiv ID / title; USENIX proceedings page for Rebello et al., no DOI) → cached
  PDF in `docs/pdf/` and sha256 compare (fallback `out/paper-cache`) → read the locator in extracted text → merge.
- **Rationale**: cheapest failure first; the brief requires all three before merging.
- **Alternatives**: trusting the scout's verification (rejected: brief demands own check).

## D2 Placement of Mohan et al. (CrashMonkey)
- **Decision**: `contrary`, bearing: file systems (including the verified FSCQ) violated crash-consistency guarantees
  that application recovery protocols rely on, so recovery to the last committed state holds only under the proviso.
- **Rationale**: spec clarification 1; the finding answers "why the proviso?", not "why believe recovery works?".
- **Alternatives**: `links` as qualifier support (rejected: fails the "why" test; would pad R1).

## D3 Version of Mohan et al.
- **Decision**: one study; arXiv 1810.02904 (cached) is read; OSDI 2018 recorded as the published venue in
  `limitations`/`venue`; no second fetch unless the hash fails.

## D4 Placement of Rebello et al.
- **Decision**: `contrary` (scout-contra verdict), bearing: under injected fsync failures, none of five stores including
  SQLite handled the failure correctly (to be confirmed at Sec 4.3, Table 2).

## D5 Argument note (<= 4 sentences)
- (1) Haerder-Reuter and Gray: write-ahead log with undo/redo returns storage to the last transaction-consistent state.
- (2) Pillai et al.: applications including Git and Mercurial break this when they mis-handle file-system ordering.
- (3) Strongest contrary Zheng et al. (12/15 combinations violated ACID under power faults; SQLite rollback-journal mode
  lost committed transactions on ext3/XFS; a commercial database on Windows NTFS violated durability; WAL atomicity
  error without a power fault) and Rebello et al. (fsync-failure mishandling, pending re-review), conceded via the
  proviso and the fault-injection requirement.
- (4) No music-domain crash-recovery study; all R1 links indirect.

## D6 No-direct search trail
- **Decision**: >= 6 queries over >= 2 sources (OpenAlex works search, Crossref query), e.g. "crash recovery music
  notation editor", "digital audio workstation project file corruption", "music software crash consistency",
  "symbolic music editor transaction log", "DAW autosave recovery study", "music composition software data loss",
  plus one chaining step (OpenAlex `cites:` Pillai et al. filtered for music). Each line notes tag `RP-070 no-direct`;
  any hit screened at title/abstract.
- **Rationale**: umbrella closure rule (>= 6 queries, >= 2 sources).
