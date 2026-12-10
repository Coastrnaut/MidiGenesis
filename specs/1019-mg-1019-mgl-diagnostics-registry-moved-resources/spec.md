# Feature Specification: MGL diagnostics registry moved to resources/mgl (MG-1019)

**Feature Branch**: `round8/mg-1018-1022-resources` (group G5; spec folder bound by `mg_ledger bind MG-1019`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1019 (Round 8 F07-2). MGL diagnostics registry moved to resources/mgl; corpus taxonomy;
fresh checks point at resources. Acceptance R8F07-AC02. Dependency MG-1018."

Sources: round8-plan.md (MG-1019 entry), round8-master-plan.md R8F07 and R8F07-AC02, planning note
`F07-canonical-resources.md` on `round8/plan-f07-f08` §2.2/§2.3/§8 item 2 (folded in). The fold register has no row
naming MG-1019. Correction to the planning note: the `kRegistryFile` defaults in tools/evidence (registry_commands.cpp,
release.cpp, runall.cpp) name the experiment evidence registry `scripts/experiments/evidence_registry.json`, not the MGL
diagnostics registry, so they are out of scope.

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Which exit code does the taxonomy command use for a refused registry? → A: The same exit code the command already
  uses for its other corpus input errors (`corpus.source`), so callers see one input-error class.
- Q: Should the regeneration command also rewrite the manifest digest? → A: No; it prints the digest to record and the
  manifest stays hand-edited (one writer for its layout); the freshness check fails until the row is updated.
- Q: Do the generated grammar copies (EBNF, grammar JSON, schema) move to resources/mgl as well? → A: No; they are
  generated views read by no product code, kept in docs/mgl/grammar until F43 decides (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The diagnostics registry lives with the other resources (Priority: P1)

The MGL maintainer finds the generated diagnostics registry (every diagnostic code, stage, example and fix) at
`resources/mgl/diagnostics.json`, listed in the resource manifest with its digest, and no longer under docs. Regenerating
it keeps working, and a stale copy or a stale manifest digest is reported.

**Why this priority**: the research corpus taxonomy and the CLI explain command depend on this file; docs are being cut.

**Independent Test**: the freshness check passes on the moved file; planting one changed byte or a wrong manifest
digest fails it; configure validates the new manifest row.

**Acceptance Scenarios**:

1. **Given** the moved registry, **When** the freshness check runs, **Then** the committed bytes equal the registry the
   code generates and the manifest digest equals the digest of those bytes.
2. **Given** a manifest row for the registry whose digest differs from the generated registry, **When** the freshness
   check runs, **Then** it fails naming the manifest row and both digests.
3. **Given** the regeneration command (`--write`), **When** run, **Then** it writes `resources/mgl/diagnostics.json`
   and prints the digest the manifest row must carry.
4. **Given** the CLI explain test, **When** it lists and explains every code, **Then** it reads the registry from
   `resources/mgl/diagnostics.json` and every code still matches.

---

### User Story 2 - The corpus taxonomy uses the canonical registry and refuses a broken one (Priority: P1)

A researcher running `studio corpus taxonomy` without `--registry` gets the canonical registry from
`resources/mgl/diagnostics.json`. A registry that is not valid JSON, has no `codes` array, or has a code entry without a
string `code` is refused with `corpus.registry` naming the file and the reason, instead of silently producing a taxonomy
with every code unknown. (R8F07-AC02 negative.)

**Why this priority**: a silently empty registry would misclassify every failure in the corpus census.

**Independent Test**: a script test runs the taxonomy command on a small synthetic corpus fixture with three planted
malformed registries (each refused with its reason) and the canonical registry (accepted).

**Acceptance Scenarios**:

1. **Given** no `--registry`, **When** the taxonomy runs, **Then** the registry path used is
   `<root>/resources/mgl/diagnostics.json`.
2. **Given** a registry file that is not JSON, **When** the taxonomy runs, **Then** it exits with the corpus input-error exit code (as for `corpus.source`)
   and the message `corpus.registry: <file>: not valid JSON`.
3. **Given** a registry without a `codes` array, **When** run, **Then** `corpus.registry: <file>: no codes array`.
4. **Given** a registry whose entry 2 has no string `code`, **When** run, **Then**
   `corpus.registry: <file>: codes[2] has no string code`.

---

### User Story 3 - MGL compiles exactly as before (Priority: P2)

The composer's MGL samples compile to the same notes after the move, because the grammar is built in code and the
registry is not a compile input. (R8F07-AC02 positive.)

**Independent Test**: the committed sample `tests/fixtures/mgl/compile/reference.mgl` (THEME, HARMONY, PATCH and four
tracks) compiles to the SMF digest already pinned in the Linux build check, and the grammar freshness checks still pass.

**Acceptance Scenarios**:

1. **Given** reference.mgl, **When** compiled after the move, **Then** the SMF SHA-256 equals the pinned
   `9ddb17396ba18e8d2e78898054c8a4b6d0d88de53670a238fe42b777374122e6`.
2. **Given** the generated grammar copies under docs/mgl/grammar, **When** the grammar freshness checks run, **Then**
   they pass unchanged.

### Edge Cases

- The registry is LF in every checkout (`text eol=lf` rule moves with the file), so the byte freshness check works on
  Windows and Linux.
- Older run records and recorded help captures that print the old default path are history and are not rewritten.
- `--registry` given explicitly still wins over the default.
- Tests use only committed synthetic fixtures (the r7 corpus fixture copied to a scratch folder) and never read
  out/r6-holdout or the recorded corpus.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST move with its bytes unchanged from `docs/mgl/grammar/diagnostics.json` to
  `resources/mgl/diagnostics.json`, and its line-ending rule MUST move with it.
- **FR-002**: The resource manifest MUST list the registry (id `mgl.diagnostics`, kind `mgl.diagnostics`, mode `data`);
  mode `data` means listed and digest-checked at configure, neither embedded nor installed.
- **FR-003**: The registry freshness check and its regeneration command MUST use the new path; the check MUST also fail
  when the manifest digest of `mgl.diagnostics` differs from the digest of the generated registry; the regeneration
  command MUST print the digest to record.
- **FR-004**: The corpus taxonomy default registry MUST be `resources/mgl/diagnostics.json` (product constant, CLI
  schema description and the experiment script's constant).
- **FR-005**: The corpus taxonomy MUST refuse a registry that is not valid JSON, has no `codes` array, or has an entry
  without a string `code`, with error `corpus.registry` naming the file name and the reason.
- **FR-006**: Every in-repo reader of the registry (CLI explain test, comments naming the path) MUST use the new path.
- **FR-007**: The MGL grammar outputs stay where they are (generated views); no compile input changes.

### Key Entities

- **Diagnostics registry**: generated JSON object with a `codes` array; each entry has `code`, stage, message, example,
  fix data.
- **Manifest row `mgl.diagnostics`**: as MG-1018's data model, mode `data`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: the moved registry's SHA-256 equals its pre-move Git blob digest (hand-entered in the test).
- **SC-002**: 3 of 3 planted malformed registries are refused with `corpus.registry` and their reason; the canonical
  registry is accepted.
- **SC-003**: 1 planted stale manifest digest is detected by the freshness check.
- **SC-004**: reference.mgl's SMF digest equals the pinned value (0 note-event changes).

## Assumptions

- Depends on MG-1018 (resources tree, manifest and module); mode `data` and kind `mgl.diagnostics` are added to that
  module here.
- The census table generated from the registry (round6 mgl-diagnostic-quality.md) stays in docs as a generated view.
- Builds and tests only through the token wrappers; no timing measurements.
