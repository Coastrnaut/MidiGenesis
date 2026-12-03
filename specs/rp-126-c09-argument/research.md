# Research decisions: RP-126 (C09 node)

## D1 Final wording
- **Decision**: "Transactional, versioned workspace persistence can improve recovery to the last committed state and
  the reconstruction of earlier states, provided the storage stack honours its durability and ordering assumptions,
  which must be verified by fault injection; it records the provenance only of changes made through the workspace."
  Adjusted to the final reason texts after RP-070..RP-073.
- **Alternatives**: keep the paragraph-length revised claim (rejected: node budget).

## D2 Warrant
- **Decision**: "C09, because logged transactions return storage to the last consistent state if the stack honours
  them (R1), a kept history rebuilds any earlier version (R2), branches keep alternatives apart (R3), and self-contained
  archives with metadata carry a captured state to another machine (R4). Together: a committed state survives
  interruption, earlier states can be rebuilt and compared, and states can be moved, which is what recoverability and
  change provenance require."

## D3 Counterargument and response
- **Decision**: register entry C09 (recoverability from the engine, not versioning; Git/Mercurial crash
  vulnerabilities; provenance only of in-workspace changes). Response: concede that crash recovery comes from the
  engine and must be tested (Zheng et al.; Pillai et al.); answer that reconstruction and isolation (R2, R3) are
  properties of the version history that the engine alone does not give; concede the provenance scope.

## D4 Experiments
- **Decision**: "No X experiment tests crash recovery, reconstruction, branching or archive transfer (X4 scope). X4:
  stale-revision edits refused with state unchanged, 80/80 (a C07 property that keeps the committed revision intact).
  X1: byte-identical regeneration, 72/72 and 60/60 (reproducing a state from a recorded plan and seed, C20)."

## D5 Edges
- **Decision**: supports C06 (rollback of a damaging round); depends on C07 (commits produce the versions; shared
  Gray / Haerder-Reuter / Pillai sources, not independent); supports C20 (recorded, reconstructable state); supports C19
  (change history as provenance). All "proposed, for the lead's thesis step".

## D6 Pending re-review
- **Decision**: any R1/R4 statement using merged items (Rebello, Mohan, Hentschel, Polfreman, Boutard) is marked
  "(pending re-review)" and also rests on a counted link.
