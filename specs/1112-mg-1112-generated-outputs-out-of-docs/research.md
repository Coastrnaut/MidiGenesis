# Research: MG-1112

## R1 Writer search
- Decision: find each R15 file's writer by (a) the generator marker in its header, (b) `git grep` for the path in
  `cmake/`, `tools/`, `tests/`, `scripts/`, `src/`, (c) the MG-1018 read trace. Known writers at the design base:
  `cmake/regen_generated.cmake` / `cmake/goldens_update.cmake` (cli catalogs, action audit, parity map, evidence-release
  `cli.md`), `tools/evidence/cards.cpp` (124 metric cards), `tools/ledger/generated.cpp` (2 ledger views).
- Rationale: the marker names the tool; grep finds readers and writers the marker omits.
- Alternatives: trust the marker alone (rejected: orphans and unmarked byte-written files would be missed).

## R2 New locations
- Decision: read outputs under `tests/resources/generated/<area>/`; unread outputs in `<build>/generated/`.
- Rationale: R8F44-AC02 negative: no generated prose re-tracked under a data folder without a machine reader.
- Alternatives: a top-level `generated/` folder (rejected: would hold unread prose and still count).

## R3 Ledger views
- Decision: unchanged unless amendment (b) is recorded verbatim in CLAUDE.md; then the path the amendment names.
- Rationale: CLAUDE.md is the owner's instruction text; count-record section 11 b.

## R4 Byte identity
- Decision: compare `git show <base>:<old>` sha256 with the regenerated file's sha256; list self-path differences.
- Rationale: git objects only, no working-tree walk; reproducible.
