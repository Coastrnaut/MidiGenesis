# Research: 42-entry crosswalk (MG-1015)

## R1 Where the crosswalk lives
- Decision: `tests/evidence/entries/crosswalk/entries.tsv`.
- Rationale: S8 names the entry catalog as MG-1015's first write; a new folder beside the entry tests is disjoint
  from MG-1016 (`m*`), from entry code and from registration files, and is not a frozen or registration input
  (`tools/ledger/repath.cpp` registration paths and `scripts/experiments/**` untouched).
- Alternatives: a row block inside `evidence_registry.json` (registration file, frozen until X06: rejected);
  `tools/evidence/entries/` (RC1 binary source tree: rejected); a census CSV of MG-1007 (per test, not per entry,
  different owner: rejected).

## R2 File format
- Decision: UTF-8 tab-separated text, one header line, 16 columns, no quoting; `-` marks an empty optional field.
- Rationale: readable and diffable by a reviewer; `file(STRINGS)` reads it; forbidding `;`, tab and brackets inside
  fields keeps CMake list handling exact (FR-015).
- Alternatives: JSON (harder to review row by row), CSV with quoting (needs a parser).

## R3 Check language
- Decision: CMake script (`cmake -P`), `string(JSON)` for the registry and frozen files.
- Rationale: CLAUDE.md tooling rule (C++/CMake, no new Python); no build is needed, so the check runs in every
  configure (core, Linux, macOS) and in the governance/docs-free evidence label. Precedent: many governance checks
  are CMake scripts (for example `tests/evidence/entries/oracle_export.cmake`).
- Alternatives: a new `mg_evidence` verb (touches S9 `tools/evidence/**` owned by MG-1023..MG-1046 order and an RC1
  binary: rejected); a `mg_repo_check` check (S1 owned by G1, wave-1 conflict: rejected).

## R4 Historical commit
- Decision: the MG-769 frozen commit `3190b5597e03c27e7654af6060f7b9c455e4675c` for every row.
- Rationale: CLAUDE.md and the latest main commits name it as the frozen commit; it is an ancestor of round8/integ
  (verified `git merge-base --is-ancestor`), and `frozen.json` and `evidence_registry.json` are byte-equal in Git
  between it and the branch base (`git diff --stat` empty), so every entry's step list, native analysis and harness
  are reachable there together.
- Reachability: `git cat-file -e <sha>^{commit}`; CI checkouts use `fetch-depth: 0`; a shallow or Git-less checkout
  gives "not verified" (FR-008) and the retirement query refuses.

## R5 Call-provenance test level
- Decision: unit test of `mgevidence::entries::callLogDifference` (tools/evidence/entries/recorded.h), the
  comparison behind `mg_evidence run step call-log`, with hand-written expected outcomes.
- Rationale: AC03 asks that a recorded config/program mismatch is refused and a mutation is caught; the comparison
  keys on {program, config, argv}. No studio, run folder or recorded paid output is needed (planted synthetic lists).
- Mutation: one local build with `"config"` removed from the comparison key must fail the config-only case; the
  run log goes to `specs/.../evidence/mutation-config-blind.log`; the mutant is reverted and never committed.
- Note: today no entry step list calls `call-log` itself (E17/E43 analyses read recorded calls by number and
  hash). Wiring the call-log refusal into the retained E17/E43 behaviour is recorded in the E17 and E43 rows as a
  kept invariant for their successors (MG-1016 / MG-1085); this feature changes no entry code.

## R6 Dispositions
- Decision: the planning defaults (6 / 18 / 15 / 3) as proposals with approval `pending`.
- Rationale: R8F31 makes research the approver; the agent never approves. Research edits rows later as data.
