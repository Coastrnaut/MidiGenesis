# Feature Specification: Plan replay and reproduce for MGL songs

**Feature Branch**: `feat/mg-690-branch-commands` (slot-2 group branch: MG-690, MG-686, MG-689, MG-670, MG-694)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-670 (R6-009) Plan replay and reproduce for MGL songs. Why: theme T6 (Reproducibility); informs paper reasons C20-R4, C03-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4). Acceptance scenarios: Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track. Failure that must be detectable: Any stored offline plan fails to reproduce on the build that recorded it. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Different build? → A: Report build mismatch from R6-003 provenance; compare anyway and label. (FR-005; US2 sc. 3.)
- Q: Scope of `recorded`? → A: Plan text and output hashes; transcripts stay opt-in and are not needed. (FR-003; Assumptions.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (FR-010.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reproduce a recorded MGL plan file (Priority: P1)

An experiment runner holds an MGL plan file (hand-written or LLM-written), the seed it was realised with and the SMF
it produced (or that SMF's sha256). They run `midigenesis_ws studio reproduce --mgl FILE --seed S` and learn whether
the plan re-realises to the same SMF bytes on this build, and if not, which tracks differ.

**Why this priority**: the reproducibility claim (C20-R4) is that the deterministic path from a recorded plan is
re-executable; without a replay command it cannot be checked.

**Independent Test**: realise R6-004 songs with `midigenesis mgl compile --seed S --out x.mid` (the recorded output),
then reproduce each with the studio command against the recorded file and its sha256.

**Acceptance Scenarios**:

1. **Given** an MGL plan, its seed and the SMF recorded from it on this build, **When** `studio reproduce --mgl FILE
   --seed S --recorded x.mid --json` runs, **Then** it exits 0 with `result.outcome` `reproduced`, the replayed SMF
   sha256 equal to the recorded file's sha256, and one entry per SMF track with its sha256.
2. **Given** the recorded sha256 only, **When** `--expect-sha256 H` is given, **Then** `outcome` is `reproduced` when
   the replayed SMF sha256 equals H and `not_reproduced` otherwise.
3. **Given** a recorded SMF from another seed (a planted mismatch), **When** the runner reproduces, **Then** it exits
   0 with `outcome` `not_reproduced` and `mismatches` lists every differing track (index, name, recorded and replayed
   sha256, kind `differs`, `missing` or `extra`).
4. **Given** the same plan and seed, **When** it is reproduced twice in fresh processes, **Then** both reports are
   byte-identical (`--clock` fixed).
5. **Given** no recorded output, **When** the runner reproduces, **Then** `outcome` is `not_compared` and the replayed
   hashes are printed for recording.
6. **Given** an invalid plan, **When** the runner reproduces, **Then** it exits 4 or 5 with located diagnostics.

---

### User Story 2 - Reproduce the stored plan of a song workspace (Priority: P2)

A runner holds a song workspace whose head was compiled from an attached plan. `studio reproduce --project DIR` re-
realises the stored plan with the stored seed and compares the SMF with the SMF of the stored music.

**Why this priority**: stored offline plans (C03-R4) must reproduce on the build that recorded them.

**Independent Test**: import an R6-004 song into a workspace with a seed, then reproduce it.

**Acceptance Scenarios**:

1. **Given** a workspace whose head holds an attached plan compiled with seed S on this build, **When** `studio
   reproduce --project DIR --json` runs, **Then** it exits 0 with `outcome` `reproduced`, `seed` S and `build_match`
   `same`.
2. **Given** a song without an attached plan, **When** the runner reproduces it, **Then** it exits 2
   (`studio.usage.plan`, nothing to replay).
3. **Given** a revision written by a different build (compiler, /fp mode, build type or engine version differ),
   **When** the runner reproduces it, **Then** the comparison still runs and `build_match` is `different` with both
   builds listed.

---

### User Story 3 - Replay through MCP (Priority: P3)

An agent calls the read-only MCP tool `plan.replay` with MGL source, a seed and optionally an expected sha256 and gets
the same replay report.

**Acceptance Scenarios**:

1. **Given** MGL source and a seed, **When** `plan.replay` is called, **Then** it returns the SMF sha256 and the track
   hashes equal to the studio command's, reads no files and changes nothing.
2. **Given** an expected sha256, **When** it differs, **Then** `outcome` is `not_reproduced`.
3. **Given** invalid source, **Then** the result has `ok: false` with diagnostics.

### Edge Cases

- A recorded SMF that cannot be read or is not a valid SMF: exit 3 (`studio.io.recorded`) or 4 (`studio.parse.recorded`).
- `--expect-sha256` that is not 64 hex characters: exit 2 (`studio.usage.expect_sha256`).
- Plan file larger than 1 MiB: exit 2; missing: exit 3.
- `--revision` with a malformed id: exit 2 (`ws.service.revision`).
- Both `--recorded` and `--expect-sha256`: both are checked; `reproduced` needs both to match.
- The legacy `midigenesis reproduce generation_settings.json` is unchanged and gains no MGL input.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws studio reproduce` MUST re-realise an MGL plan (`--mgl FILE`, text or JSON, at most 1 MiB)
  with `--seed` (default 1) through the same compiler and SMF export as `midigenesis mgl compile --out`, so the replayed
  bytes equal that command's output for the same plan and seed.
- **FR-002**: The report MUST give the plan sha256, the seed, the SMF sha256, and per SMF track its index, name and
  sha256.
- **FR-003**: Given `--recorded FILE.mid` and/or `--expect-sha256 H`, the command MUST compare and report `outcome`
  `reproduced` or `not_reproduced` (exit 0; the verdict is in `result.outcome`), and list per-track mismatches when a
  recorded SMF is given.
- **FR-004**: Without `--mgl`, the command MUST replay the head's (or `--revision`'s) attached plan with the seed stored
  with its compile (`--seed` overrides) and compare against the SMF of the stored music.
- **FR-005**: The report MUST state this build's provenance (R6-003) and, for a stored revision, the recorded build and
  `build_match` `same`, `different` or `unknown`; a different build is compared anyway and labelled.
- **FR-006**: The Qt-free core MUST offer the replay (plan source and seed in, SMF bytes, hashes and track hashes out)
  and the per-track comparison, with no I/O beyond the caller's buffers.
- **FR-007**: The read-only MCP tool `plan.replay` MUST return the same report for source text and a seed.
- **FR-008**: The legacy `midigenesis reproduce` MUST stay unchanged.
- **FR-009**: Errors MUST use only the existing exit-code table; no new exit code; the command is listed in the
  catalog with its outcomes.
- **FR-010**: Offline only: no provider, no network, no spend; outputs contain file names only, no paths.

### Key Entities

- **Replay report**: plan sha256, seed, SMF sha256, track hashes, build, expected values, outcome, mismatches.
- **Track mismatch**: index, name, recorded sha256, replayed sha256, kind (differs, missing, extra).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the R6-004 songs used by the test (at least 3, seed 20261203) reproduce their recorded SMF hash
  (recorded with `midigenesis mgl compile`) on the same build, twice.
- **SC-002**: A planted mismatch (recorded SMF of another seed) is reported `not_reproduced` with at least one track
  listed, and 100% of listed tracks really differ.
- **SC-003**: A stored workspace plan reproduces with `build_match` `same`.
- **SC-004**: The named tests `cli.r6_studio_reproduce_mgl` and `mcp.r6_plan_replay` pass.

## Assumptions

- "Recorded" means the plan text, its seed and the output hashes (or the SMF); transcripts are not needed.
- The MG-286 accepted plans live in local evidence (not in the repository); the tests use the R6-004 songs and
  workspace fixtures; the command works the same on any stored plan file.
- Out of scope: replaying provider calls, re-recording, MusicXML or audio comparison.
