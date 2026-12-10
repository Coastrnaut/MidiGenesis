# Research: MG-1035

## R1 How the entry tests consume recorded inputs
- Decision: drive the unchanged E07 program with `--recorded <native folder>`.
- Rationale: `Entry::verifyFixtures` checks `manifest.json` (entry, class, sha256 of every file, count) and each case
  row's blob sha256; `Entry::run` reads cases and blobs from that folder only. E07 names no file of another entry
  (`srcFile` rows absent), so a self-contained folder is complete.
- Alternatives: patch the test to read embedded data directly (rejected: changes the program under test, FR-004).

## R2 Native form of the pilot fixtures
- Decision: embed the 25 E07 files byte for byte as raw string data in a `.inc` generated once by a CMake `-P` script
  from the extracted archive; the writer writes them in binary mode.
- Rationale: byte identity gives the strongest equivalence (same paths and sha256, same verdict) and keeps the hand
  expected values meaningful; structural generation of studio replies would be a new oracle with its own risk.
- Alternatives: structural builder of each reply (deferred: larger change, its own equivalence proof); keep archives
  (status quo, the baseline of the cost comparison).

## R3 Planted behaviour mutant
- Decision: mutant `lost-note` rewrites the `lost-reported` case's call-0004 reply (blob `35caa15358867af0.json`) so the
  lost note appears as unreported instead of reported, then replaces the old blob sha256 with the new one in the case
  file and manifest, and the case file's sha256 in the manifest.
- Rationale: all hash checks pass, so only the hand-written behaviour check (E07-212) can catch it.

## R4 History proof without hashing 14,784 files in CMake
- Decision: per entry: archive blob at `906c105f8` (sha256 and size via `git cat-file`), path set of the archive
  (`cmake -E tar tf`) equals the parent's `recorded/` tree minus `manifest.json` (`git ls-tree -r --name-only`), and the
  parent's manifest object id equals the tracked manifest's (`git rev-parse`).
- Rationale: the entry tests already check every extracted file's sha256 against that same manifest, so the chain
  binds the parent's files without re-hashing them; the check stays fast.
- Alternatives: `git archive` of every parent folder and re-hash (slow, line-ending filters add noise).

## R5 Skip without history
- Decision: when `git rev-parse --is-shallow-repository` is true or the commit is absent, print
  `recorded history: SKIP history not available` and the test uses `SKIP_REGULAR_EXPRESSION` (CTest "Not Run").
- Rationale: never a silent pass; CI checkouts use `fetch-depth: 0`.

## R6 Cost measurement
- Decision: five samples each of (a) `cmake -E tar xzf` of the E07 archive into a fresh folder and (b) the native
  writer into a fresh folder, wall time by `cmake -E` timestamps in a `-P` driver, bytes on disk and in source, and
  the E07 verdict on each form; recorded in `evidence/cost-samples.tsv`.
