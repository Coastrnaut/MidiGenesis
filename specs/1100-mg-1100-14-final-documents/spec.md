# Feature Specification: The final documents (manual volumes)

**Feature Branch**: `specs/r8-next2` (doc-only Spec Kit branch; spec folder `specs/1100-mg-1100-14-final-documents`,
the ledger `spec_path`; the slug keeps the plan's original "14" although this spec caps the new files at 9, see
FR-002)

**Created**: 2026-12-11

**Status**: Draft (parked: specified now, implemented only after the next release candidate and the X06 closeout)

**Input**: MG-1100 (Round 8, handle F43-b, group G22, wave 5, start X06). Plan entry "MG-1100 — F43-b The 14 final
documents" in `docs/lab/engineering/rounds/round8/round8-plan.md`; planning note
`docs/lab/engineering/rounds/round8/planning/F43-final-documentation.md` (content list, proposed final set, oracle);
MG-1099 count record `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 9 (the cap
of 39 is reachable only if MG-1100 writes at most 9 manual files). Acceptance: R8F43-AC01 first song, AC02 composer,
AC03 reference, AC04 engineering, AC05 research. Predecessors: MG-1099 (dispositions and count), MG-1097 (qualified
candidate). Owner 2026-12-10 (CLAUDE.md): the documentation system is parked until after the next release candidate;
its features are specified now, never deleted, and this spec folder is a protected parked source (MG-1099 amendment
002). Files: the new manual volumes, README.md text, and the test READMEs folded into the testing volume.

## Clarifications

### Session 2026-12-11

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Where do the new volumes live? → A: Flat under `docs/`: `user-guide.md`, `composer-guide.md`, `reference.md`,
  `engineering.md`, `testing.md`, `history.md`, `samples.md`, `research-guide.md`; the reserve slot, if used, also sits
  in `docs/`.
- Q: How does the check know which code blocks are commands? → A: Fenced blocks tagged `sh` or `powershell` are
  commands and are run; example output uses `text` and is never run; MGL examples use `mgl` and are validated, not run.
- Q: How many volumes are planned against the cap of 9? → A: 8 named volumes plus 1 reserve slot (MG-1099 planning
  case range 8-11 trimmed to the cap); the reserve is used only with a recorded lead reason.
- Q: What happens to the volumes if the parked documentation system (manual) is later approved? → A: Nothing in this
  feature: the volumes are plain Markdown that a later owner-approved manual can read in place; no generator, needs or
  MyST markup is added now.
- Q: Which offline environment runs the command blocks? → A: The qualified candidate's Release binaries under the
  offline probe (`mg_repo_check offline-probe watch`), on a temporary clean profile, with no key and no network.

## User Scenarios & Testing *(mandatory)*

The users are: a first-time musician who wants an offline song and a MIDI file; a composer who wants recipes and
scope controls that actually work; a person scripting the CLI, MGL or MCP; a contributor who builds and tests; and a
research reader who needs the internal paper and study protocol located but not published.

### User Story 1 - First song from the README and user guide (Priority: P1)

A newcomer follows the README and the user guide on the qualified candidate: install, offline first song, listen,
export MIDI, open in a DAW. Every command and step in them works on that candidate; a stale command is caught by the
documentation check before release (R8F43-AC01).

**Why this priority**: the first song is the product's first promise and the most-read text.

**Independent Test**: every command block in README.md and the user guide is run offline against the candidate's
binaries; a planted stale command fails.

**Acceptance Scenarios**:

1. **Given** the qualified candidate, **When** each command block of README.md and the user guide is run offline,
   **Then** each exits as the text says and the export step yields a MIDI file.
2. **Given** a planted command that no longer exists, **When** the check runs, **Then** it fails naming the file and
   line.
3. **Given** the user guide, **When** it mentions AI providers, **Then** it states the offline default, consent and the
   announced fallback, matching the product.

---

### User Story 2 - Composer volume with reproducible examples (Priority: P2)

The composer volume gives recipes, scope controls, theory and song/album strategy; every example reproduces real MIDI
on the candidate (version, seed, steps), and no quality label appears unless MG-1097's qualification backs it
(R8F43-AC02).

**Why this priority**: unverified quality claims are the main risk of composer-facing text.

**Independent Test**: each example's steps produce a MIDI file whose digest matches the one printed; a planted
"verified quality" label with no qualification row fails.

**Acceptance Scenarios**:

1. **Given** an example with version, seed and steps, **When** reproduced, **Then** the MIDI digest matches.
2. **Given** an unbacked quality label, **When** checked, **Then** it is rejected.

---

### User Story 3 - Reference checked against the real tools (Priority: P2)

The reference volume covers MGL, CLI, MCP and file formats in prose; every example is checked against the real
executables or schemas on the candidate; an invented command or tool fails (R8F43-AC03). Generated catalogs stay build
outputs, not committed prose.

**Independent Test**: each CLI example is run, each MGL example validated, each MCP tool name looked up in the
registry; a planted invented command fails.

**Acceptance Scenarios**:

1. **Given** a CLI example, **When** run, **Then** it is accepted by the executable.
2. **Given** an MCP tool named in prose, **When** looked up, **Then** it exists in the tool registry.
3. **Given** an invented command, **When** checked, **Then** it fails.

---

### User Story 4 - Engineering and testing volumes a contributor can follow (Priority: P2)

A contributor follows the engineering volume (architecture, build, platforms, experiment kit, release, security) and
the testing volume (test layout and the folded test READMEs); the build and test steps work; no product build, test or
runtime reads these documents (R8F43-AC04).

**Independent Test**: the build/test commands run on a clean checkout; a stale path or flag fails; a read trace of a
build and test run shows no read of the volumes.

**Acceptance Scenarios**:

1. **Given** the engineering volume, **When** its build and test commands run, **Then** they succeed as written.
2. **Given** a planted stale preset name, **When** checked, **Then** it fails.
3. **Given** a planted product read of a volume, **When** the native-independence check runs, **Then** it fails.

---

### User Story 5 - Research guide pointing to internal material (Priority: P3)

The research guide locates the internal paper, the AssertionOutline, the study protocol and the evidence register
(research's own files, written by research), states that the RC1 material and the paper are internal, and that nothing
is published without the owner's authorization (R8F43-AC05).

**Independent Test**: every link in the research guide resolves locally; no research file is rewritten by this
feature; a planted publication claim fails.

**Acceptance Scenarios**:

1. **Given** the research guide, **When** its links are checked offline, **Then** all resolve.
2. **Given** the guide, **When** read, **Then** it states internal status and the need for owner authorization to
   publish.

### Edge Cases

- A document needed by a volume is still protected or live-pinned at X06: its content is referenced, not merged, and
  the count reports it on its own line.
- A command changes between qualification and writing: the documentation is written on the qualified candidate only;
  any later source change reopens the documentation check (MG-1098).
- A tenth volume seems needed: content is merged into an existing volume instead; the count would otherwise exceed 39.
- Research has not delivered its files: the research guide lists them as pending; MG-1100 never writes research's
  text.
- A test README is read by a test: it stays as data with a named reader, and only its prose is folded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The volumes MUST be plain Markdown, written on the qualified candidate (after MG-1097 and X06), and MUST
  NOT start before the next release candidate (owner parking, 2026-12-10).
- **FR-002**: MG-1100 MUST add at most 9 new documentation files (MG-1099 count record section 9), so that the total
  stays at most 39; README.md, CONTRIBUTING.md, THIRD_PARTY_NOTICES.md and research's own files are edited or
  referenced, not added.
- **FR-003**: The new volumes MUST be `docs/user-guide.md`, `docs/composer-guide.md`, `docs/reference.md`,
  `docs/engineering.md`, `docs/testing.md`, `docs/history.md`, `docs/samples.md` and `docs/research-guide.md`, plus one
  reserve slot in `docs/` used only when another volume would exceed a readable
  size; the reserve stays unused unless the lead records why.
- **FR-004**: Every fenced block tagged `sh` or `powershell` (`text` blocks are output and never run; `mgl` blocks
  are validated) in README.md, the user guide, the composer guide, the reference and the engineering
  guide MUST be runnable offline (offline probe, clean profile, no key) against the qualified candidate's Release
  binaries and MUST be checked by the documentation check
  (MG-1053 count and link checks plus the command checks of this feature).
- **FR-005**: Every composer example MUST state MidiGenesis version, seed and steps and print the resulting MIDI
  digest; a quality label MUST cite a MG-1097 qualification row or be removed.
- **FR-006**: Every CLI, MGL and MCP name in the reference MUST exist in the candidate's executables, grammar or tool
  registry; generated catalogs MUST stay build outputs.
- **FR-007**: No product build, test or runtime MUST read any of the volumes; machine inputs stay under resources.
- **FR-008**: The test READMEs MUST be folded into the testing volume and deleted only after their readers are gone;
  fixtures read by tests stay as data.
- **FR-009**: Each volume MUST list, in a closing "Sources" section, the retired or merged documents its content came
  from (from MG-1099's disposition list), so the AC06 map of MG-1099 stays complete.
- **FR-010**: The research guide MUST only point to research's files and state their internal status; MG-1100 MUST NOT
  write or edit the paper, the AssertionOutline or the study protocol.
- **FR-011**: The volumes and their command check MUST NOT be a CMake target, build step, CTest, test-preset step or
  gate step (the check runs by hand or in the separate docs CI job), and no Sphinx or other generator is
  used (the documentation system stays parked).
- **FR-012**: The parked documentation plan and this spec folder MUST NOT be deleted or archived by any wave
  (MG-1099 amendment 002).

### Key Entities

- **Manual volume**: path, audience, sections, sources list, command blocks.
- **Command block**: file, line, command, expected outcome, candidate it was checked on.
- **Composer example**: version, seed, steps, MIDI digest.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of command blocks in the five checked documents run as written on the qualified candidate.
- **SC-002**: The repository documentation count after MG-1100 is at most 39 with at most 9 files added by MG-1100.
- **SC-003**: 100% of composer examples reproduce their printed MIDI digest.
- **SC-004**: 0 product reads of the volumes in a build and test trace.
- **SC-005**: Every planted stale command, invented name, unbacked quality label and publication claim is caught.

## Assumptions

- MG-1053 (count and link checks), MG-1052 (docs-absent disposable candidate and its read trace, the proof for
  FR-007) and MG-1099's dispositions are in place before implement.
- The F43 planning note's 14-file list is superseded by the MG-1099 cap: README, CONTRIBUTING, licence notices and the
  four research files are counted elsewhere (governance, legal, research's 19), leaving the volumes above.
- Owner decisions about CLAUDE.md, specs/ deletion and registration files belong to MG-1099/MG-1086, not here.
