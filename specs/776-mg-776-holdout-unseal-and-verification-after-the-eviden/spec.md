# Feature Specification: Holdout unseal and verification after the evidence build freeze

**Feature Branch**: `feat/mg-776-786-evidence-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-776 (R6-235), theme T31 (Recorded LLM plans); kind research-only; cost offline; paper reasons none.

## Divergence note

Pre-built before MG-769 (evidence build freeze) under the owner's schedule rule 1 (2026-12-05); MG-769 is the only
predecessor that has not passed. Specify..implement ran and the named tests pass on a synthetic stand-in holdout created
by the tests in temporary folders. The real sealed set ({main}/out/r6-holdout/ and its backup) was never opened, listed,
read, hashed or compared by this work. Pass needs the frozen-build run after MG-769 (the real unseal, its commit and
`.autonomy/evidence/MG-776/holdout-unseal.json`), in bulk through MG-786 where possible.

## Why

The sealed holdout written by R6-245 (30 briefs with target sidecars and 12 MGL songs; 72 files listed in
tests/fixtures/r6/holdout/sealed.sha256) holds the only new LLM-written units of the round. They may reach the
experiment entries only after the evidence build is frozen, so no instrument was tuned on them, and they must arrive
byte-for-byte as sealed.

**Who**: the engineering lead, feature agents and the research lead.

## Clarifications

### Session 2026-12-05

- Q: Who unseals? → A: A feature agent, after R6-230, reading {main}/out/r6-holdout/ of the main checkout and checking each MGL song with `midigenesis mgl check` (an invalid song is excluded and listed, never repaired).
- Q: Missing files? → A: The entries that use the set record not_estimable with the reason; nothing else blocks.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unseal only after the freeze, verify every file (Priority: P1)

After R6-230 (MG-769) has recorded the evidence build, an agent unseals the set: every file is copied from the sealed
folder into tests/fixtures/r6/holdout/, verified against sealed.sha256 file by file and as a set, each MGL song is
checked with `midigenesis mgl validate` (the shipped MGL check; the clarification wording `mgl check` names it), and an unseal record names the evidence build it follows.

**Why this priority**: the whole value of the holdout is that it is unseen until the freeze and unchanged.

**Independent Test**: `governance.r6_holdout_unsealed` runs the unseal on a synthetic stand-in set (temporary folder,
its own hash file) and, once an unseal record is committed, verifies the committed files against the committed
sealed.sha256.

**Acceptance Scenarios**:

1. **Given** an evidence-build record and a sealed folder whose 72 files match the hash file, **When** the unseal runs,
   **Then** every file is copied, every file hash and the set hash match, the unseal record lists the count, set hash,
   evidence source commit and any excluded song, and the command exits 0 with outcome `unsealed`.
2. **Given** a sealed folder where one file's bytes differ from its listed hash, **When** the unseal runs, **Then** no
   file is copied or repaired, the outcome is `holdout_hash_mismatch` naming the file, and the entries that use the set
   are to record `not_estimable: holdout_hash_mismatch`.
3. **Given** a sealed folder with a listed file missing, **When** the unseal runs, **Then** nothing is copied and the
   outcome is `holdout_files_missing` naming the files.
4. **Given** an MGL song that fails `midigenesis mgl validate`, **When** the unseal runs, **Then** the song is copied
   unchanged but listed as excluded with the check's diagnostic; it is never repaired.
5. **Given** a repository with an unseal record, **When** the verification runs, **Then** every committed holdout file
   matches sealed.sha256; a planted one-byte change is reported as `holdout_hash_mismatch`.

---

### User Story 2 - Never before the freeze (Priority: P1)

**Why this priority**: an unseal before the build is frozen defeats the seal.

**Independent Test**: `governance.r6_holdout_after_freeze`.

**Acceptance Scenarios**:

1. **Given** no evidence-build record, **When** the unseal is started, **Then** it is refused (exit 7) and touches
   nothing.
2. **Given** a committed unseal record, **When** the check runs, **Then** the commit that added the record descends
   from the evidence build's source commit and the record's evidence source commit equals the evidence-build record's;
   a planted record naming another commit, or an unseal commit that does not descend from it, is reported.
3. **Given** the ledger, **When** the check runs, **Then** no product or instrument feature lists MG-776 as a
   predecessor; only experiment features (today E43 = R6-148/MG-800 and E63 = R6-226/MG-817) and the Round 6
   integration feature (R6-060) may.
4. **Given** no unseal record yet (before MG-769), **When** the checks run, **Then** they report the set as still
   sealed and require that no holdout file other than sealed.sha256 is in tests/fixtures/r6/holdout/.

### Edge Cases

- The source folder is never defaulted: the sealed folder must be named explicitly, so no tool reads it by accident.
- A partially copied target (a previous interrupted unseal) is refused: the target must hold only sealed.sha256.
- The MG-649 seal check keeps refusing holdout files in the repository until an unseal record exists; afterwards it
  accepts exactly the listed files and the record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The unseal MUST refuse (exit 7) without an evidence-build record (MG-769) and MUST need the sealed folder
  named explicitly.
- **FR-002**: The unseal MUST verify every listed file and the set hash before copying anything; any mismatch or missing
  file MUST copy nothing and report `holdout_hash_mismatch` or `holdout_files_missing` (exit 0, verdict in `outcome`).
- **FR-003**: A hash-mismatched file MUST never be repaired; the set is then unusable for its entries
  (`not_estimable: holdout_hash_mismatch`).
- **FR-004**: Each MGL song MUST be checked with `midigenesis mgl validate`; an invalid song is excluded and listed, never
  repaired.
- **FR-005**: The unseal record MUST name the file count, set hash, evidence source commit, evidence-build record
  sha256, the checks run and the excluded songs; no file content, prompt text or home-directory path.
- **FR-006**: `governance.r6_holdout_after_freeze` MUST check that the commit adding the unseal record descends from the
  evidence source commit and that only experiment features and the Round 6 integration feature depend on MG-776.
- **FR-007**: Exit codes MUST be the R6-061 classes (0, 2 usage, 3 io, 5 validation, 7 refused); verdicts go in
  `outcome`.
- **FR-008**: Offline, 0 USD, no provider; mg_core untouched (no C++ change).

### Key Entities

- **Sealed hash file**: 72 `<sha256>  <path>` lines and a `set <sha256>` line.
- **Unseal record** (tests/fixtures/r6/holdout/unseal.json): counts, hashes, commits, exclusions.

## Success Criteria *(mandatory)*

- **SC-001**: 72 of 72 unsealed files match their sealed hash (synthetic stand-in now; real set after MG-769).
- **SC-002**: 100% of planted hash mismatches and missing files are refused with nothing copied.
- **SC-003**: 0 unseal runs succeed without an evidence-build record.
- **SC-004**: `governance.r6_holdout_unsealed` and `governance.r6_holdout_after_freeze` pass.

## Assumptions

- The real unseal reads {main}/out/r6-holdout/ only after MG-769; before that no code or test of this feature reads it.
- Users of the set: E43 (R6-148) and E63 (R6-226); no instrument or engine feature depends on this feature (the Round 6
  integration feature R6-060 lists every feature and is allowed).
