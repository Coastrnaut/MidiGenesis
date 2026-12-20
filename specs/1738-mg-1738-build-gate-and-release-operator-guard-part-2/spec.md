# Feature Specification: Licence register cites primary sources for FluidSynth and the SoundFont (MG-1738)

**Feature Branch**: `feat/g-build-release` (group branch; spec folder `specs/1738-mg-1738-build-gate-and-release-operator-guard-part-2`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1738, source CAP-0271 AC-2 (actor operator, artifact build, gate and release): "The licence register
entries for FluidSynth and the SoundFont cite the primary licence sources (the projects' own licence files or pages).
Test backlog.cap_0271.ac02_licence_register_primary_sources [fail: An entry cites a third-party summary page.]"

## Context

FluidSynth (optional sampled backend, MG-294) and the FluidR3_GM SoundFont are user-installed, never shipped. The
licence review register (`docs/lab/engineering/licenses-review/review-register.md`) describes them in rows 11, 14 and
15; the machine-checked claim register (`distribution-claims.json`, claims DC-07 FluidSynth and DC-08 SoundFonts) is
read by the `distribution` check (governance.distribution).

- Row 14 (FluidSynth) cites the project's own LICENSE at tag v2.6.3 with its SHA-256: primary.
- Row 15 (FluidR3_GM) rests on the Debian packaging's copyright file (a packager's summary) and an "upstream README"
  without its hash or location.
- Row 11 states the two licences with no source.
- The claim register records no licence source at all, so nothing can fail when a source is a summary page.

## Clarifications

### Session 2026-12-20

- Q: Which claims are in scope for the licence-source rule? → A: Claims whose `dependencies` list contains exactly
  `FluidSynth` or `SoundFonts` (the names used in dependencies.json), compared exactly; today DC-07 and DC-08.
- Q: Is an unknown source kind a planted case of its own? → A: Yes; the self-test plants four defects (summary source,
  no sources, bad hash, unknown kind), matching SC-002.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each FluidSynth and SoundFont claim names its primary licence source (Priority: P1)

An operator preparing a package review reads the claim register and finds, for FluidSynth and for the SoundFont, the
licence source each relies on: what kind of source it is (the project's own licence file, or the author's own licence
statement), where it comes from, the file name and its SHA-256. The distribution check refuses the register when either
claim has no primary source or relies on a third-party summary.

**Why this priority**: It is the whole acceptance (AC-2).

**Independent Test**: Run `backlog.cap_0271.ac02_licence_register_primary_sources`: the live register passes, and the
planted cases (a summary source, a missing source list, a malformed hash) fail with their named problem.

**Acceptance Scenarios**:

1. **Given** the live claim register, **When** the distribution check runs, **Then** DC-07 and DC-08 each carry at
   least one primary licence source and the check reports no problem.
2. **Given** a planted register where a FluidSynth or SoundFont claim's only licence source has kind
   `third-party-summary`, **When** the check runs, **Then** it fails naming the claim and "third-party summary".
3. **Given** a planted register where the SoundFont claim has no licence sources, **When** the check runs, **Then** it
   fails naming the claim and "primary licence source".
4. **Given** a planted source whose SHA-256 is not 64 lowercase hex characters, or whose origin or file is empty,
   **When** the check runs, **Then** it fails naming the claim and the field.
5. **Given** a planted source of an unknown kind, **When** the check runs, **Then** it fails naming the claim and
   "unknown licence source kind".

---

### User Story 2 - The human-readable register agrees (Priority: P2)

A reader of the review register sees in rows 11 and 15 the same primary sources (FluidSynth: project LICENSE at
v2.6.3; FluidR3_GM: the author's own README statement with its SHA-256), with the Debian copyright file named only as
secondary context.

**Why this priority**: The register is what people read; the claims are what the check reads.

**Independent Test**: Review rows 11, 14 and 15: each names the primary source and its SHA-256; no row relies on a
summary as its licence source.

**Acceptance Scenarios**:

1. **Given** the updated register, **When** row 15 is read, **Then** its licence source is the author's README
   statement (SHA-256 `2f92d462684629f207e43815115b79d7f1ce130d30ca8792b7d82b398a8306f9`) and the Debian copyright
   file is labelled secondary.

### Edge Cases

- A claim that does not name FluidSynth or SoundFonts needs no licence sources (scope is these two components).
- A claim may list several sources; at least one must be primary and none may be a third-party summary.
- An unknown source kind is refused (only `project-licence-file`, `project-licence-page`, `upstream-author-statement`
  count as primary; `third-party-summary` is named and refused).
- The source files themselves are not on CI machines; the check verifies the recorded fields, not the files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every claim whose dependencies list contains exactly `FluidSynth` or `SoundFonts` MUST list `licence_sources`, each with
  `kind`, `origin`, `file` and `sha256` (64 lowercase hex characters).
- **FR-002**: A licence source kind MUST be one of `project-licence-file`, `project-licence-page`,
  `upstream-author-statement`; a source of kind `third-party-summary` MUST be refused with a problem naming the claim and
  "third-party summary"; any other kind MUST be refused with "unknown licence source kind".
- **FR-003**: A claim in scope without at least one primary source MUST be refused with a problem naming the claim and
  "primary licence source".
- **FR-004**: The live register MUST record: DC-07 FluidSynth `project-licence-file`, origin the official FluidSynth
  repository at tag v2.6.3, file `LICENSE`, SHA-256 `20e50fe7aae3e56378ebf0417d9de904f55a0e61e4df315333e632a4d3555d95`;
  DC-08 SoundFonts `upstream-author-statement`, origin the upstream fluid-soundfont files by Frank Wen (as carried in
  the Debian package `fluid-soundfont-gm_3.1-5.3`), file `README`, SHA-256
  `2f92d462684629f207e43815115b79d7f1ce130d30ca8792b7d82b398a8306f9`.
- **FR-005**: The check's planted self-test MUST include the cases of User Story 1 scenarios 2-5, each failing with its
  named problem, and the live register MUST pass.
- **FR-006**: Review register rows 11 and 15 MUST name the same primary sources; the Debian copyright file is named
  only as secondary context.
- **FR-007**: A test named `backlog.cap_0271.ac02_licence_register_primary_sources` MUST run the distribution check's
  self-test (live register plus planted cases) and pass only on its OK line.
- **FR-008**: No download, no new dependency, no change to what is shipped or to any package check.

### Key Entities

- **Claim**: a distribution claim (DC-NN) with status, dependencies and now, for FluidSynth and SoundFonts, licence
  sources.
- **Licence source**: kind, origin, file, SHA-256 of the file as reviewed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The live register passes with 2 of 2 in-scope claims citing a primary source.
- **SC-002**: 4 planted defects (summary source, no sources, bad hash, unknown kind) each fail with their named problem.
- **SC-003**: Rows 11, 14 and 15 of the review register each name a primary source with its SHA-256.

## Assumptions

- The SHA-256 values are those of the files reviewed in MG-294 and still present in the user-local install folder;
  the check does not re-read them (they are not in the repository and not on CI).
- FluidR3_GM's README is the author's own licence statement ("release Fluid under the MIT license"); the COPYING file it
  refers to is not in the reviewed package, so the README is the primary statement on record.
- No owner HOLD applies: backlog row 33 (FluidSynth rights feasibility for bundling, after X06) concerns shipping
  FluidSynth, which this feature does not do.
