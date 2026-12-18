# Research: MG-3617

## R1 One authority
- Decision: derive from the live registry plus the audited tables; never hand-maintain a copy.
- Alternatives: a hand-written JSON catalogue (rejected: drifts).

## R2 Versioning and unknown fields
- Decision: schema name + integer major version 1; readers refuse another name or major, ignore unknown fields;
  additions never break.
- Rationale: lets later fields (for example MG-3616's matrix pattern) be added without breaking readers.

## R3 "Two clean builds produce identical metadata" (programme F10)
- Decision: the committed snapshot is compared byte-for-byte with a fresh derivation in every clean build: the gate
  and the Windows, Linux and macOS CI jobs each build from scratch and run catalog.f10_metadata, so two clean builds
  that both pass produce identical metadata. In-process, two derivations are compared as well (SC-1).
- Alternatives: a dedicated double-build job (rejected: duplicates CI cost for no new evidence).

## R4 Migrations
- Decision: a removed id, removed parameter, changed unit, bounds, default, integer flag, lost surface or changed class
  needs a row {id, param?, kind, reason}; empty reason does not count.

## R5 CLI view check (gap found while writing this plan)
- Decision: a CMake script test runs `midigenesis catalog --metadata`, strips CR (text-mode stdout on Windows) and
  compares with tests/catalog/metadata.json; it also requires that `catalog --metadata ID` is refused.
- Alternatives: a C++ test linking the CLI (rejected: the CLI is an executable, a script test exercises the real view).
