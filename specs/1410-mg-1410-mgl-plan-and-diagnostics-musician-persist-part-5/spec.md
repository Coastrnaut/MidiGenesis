# Feature Specification: MGL loader version migration (MG-1410)

**Feature Branch**: `feat/r7-g047-mgl` (group branch; no feature branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1410, "MGL plan and diagnostics, musician: persist (part 5: MGL loader version migration)", split from
CAP-0110; source NA-0031 ("MGL version migration path (only version 1 today, refuses to migrate)"). Acceptance AC-5:
when an MGL version 2 exists, a version 1 plan loads through a documented migration that keeps every note, and a plan
with an unknown version is refused with the supported versions named. Test `mgl.load.version_migration`; it fails
when a version 1 plan fails to load or an unknown version is read as version 1.

## Scope

Only MGL 1 exists today. The migration path itself was built by MG-156 (the formatter's version migration: a registry
of single-step migrations from one version to the next, a target version, and refusals for a newer version, a version
that was never released and a missing step). This feature is a residual proved by one named test: it shows that the
path loads version 1 plans unchanged today, that it carries a version 1 plan through a registered step to a version 2
with every note kept, and that it refuses unknown versions with the supported versions named. No product behaviour,
diagnostic code, message, MGL file or corpus file changes.

## Clarifications

### Session 2026-12-22

- Q: How is "every note kept" compared after the synthetic version 2 step? → A: On the plan's written notes: every
  PATCH NOTE operation of the version 1 document (track, pitch, start, length, velocity) must appear unchanged and in
  order in the migrated document; for today's identity migration, the migrated document must load and print the same
  canonical text as the plan itself (plan-time fix: a patch-only plan needs a base composition to compile, so canonical
  text replaces the compile comparison).
- Q: Which test plan is used? → A: The existing PATCH fixture tests/fixtures/mgl/patch/patches.mgl (3 written notes),
  read unchanged; no new MGL file is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My version 1 plans keep loading (Priority: P1)

A musician has saved MGL 1 plans (text and JSON). After any future version bump they must still open, with every note
they wrote.

**Why this priority**: losing a saved plan or a note is the worst outcome of a format change.

**Independent Test**: load a version 1 text plan and its JSON form with today's build; the migration reports "from
version 1", returns the same document, and the migrated document prints the same canonical text.

**Acceptance Scenarios**:

1. **Given** a version 1 plan with written notes (PATCH notes), **When** it is loaded today, **Then** it loads with no
   error and its migration is the identity (from version 1, the same document).
2. **Given** a migration path with a registered step from version 1 to version 2 and version 2 as the target, **When**
   the same version 1 plan is migrated, **Then** the result is version 2 and every written note (pitch, start,
   length, velocity, track) is still present.

---

### User Story 2 - An unknown version is refused, never guessed (Priority: P1)

A plan written by a newer build, or with a version that was never released, must be refused with the supported
versions named, never read as version 1.

**Why this priority**: reading a future format as version 1 would silently change or drop music.

**Independent Test**: load plans with version 2 (today's build), 3 (a path whose target is 2), 0 and a non-integer
version; each is refused with a stable code and a message that names the supported version(s).

**Acceptance Scenarios**:

1. **Given** today's build (supports MGL 1), **When** a plan says version 2 (text `MGL 2` or JSON `"mgl_version": 2`),
   **Then** it is refused (text: `mgl.parse.unsupported_version`; JSON loader: `mgl.schema.unsupported_version`;
   migration: `mgl.migrate.newer_version`) and the message names "MGL 1".
2. **Given** a path whose target is version 2, **When** a plan says version 3, **Then** it is refused with
   `mgl.migrate.newer_version` naming "up to MGL 2", and nothing is down-converted.
3. **Given** a plan with version 0 or a non-integer version, **Then** it is refused (`mgl.migrate.unsupported_version`,
   `mgl.migrate.bad_version`).

### Edge Cases

- A target version with no registered step from the plan's version: refused with `mgl.migrate.no_path`, no partial
  document returned.
- A migration step that drops a note: the test's note comparison must catch it (planted fault).
- A loader that reads version 2 as version 1: the test must catch it (planted fault).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A version 1 MGL plan (text and JSON) MUST load with today's build; its migration MUST report from
  version 1 and return the document unchanged, and the migrated document MUST load and print the same canonical text.
- **FR-002**: With a registered version 1 to version 2 step and target 2, a version 1 plan MUST migrate to version 2
  with every written note kept: every PATCH NOTE operation (track, pitch, start, length, velocity) present unchanged
  and in the same order.
- **FR-003**: A plan whose version is newer than the supported version MUST be refused with a stable code and a
  message that names the supported version(s); it MUST NOT be read as version 1 or down-converted, and no refused input returns a document.
- **FR-004**: Version 0 and non-integer versions MUST be refused with their stable codes.
- **FR-005**: The test `mgl.load.version_migration` MUST fail on two planted faults: a step that drops a note, and a
  version check that accepts version 2 as version 1.
- **FR-006**: Diagnostic codes, messages, MGL files and the corpus MUST stay byte-identical (no product change).

### Key Entities

- **Migration path**: the ordered single steps (from version N to N+1) and the target version.
- **Written note**: a note stated in a plan's PATCH block (track, pitch, start, length, velocity).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the written notes of the version 1 test plan survive the version 2 migration.
- **SC-002**: Every unknown version in the test (2 today, 3 for target 2, 0, a string) is refused; 0 are read as
  version 1.
- **SC-003**: Both planted faults make the test fail; the test passes on the unchanged product.

## Assumptions

- The version 2 step in the test is synthetic (a registered step that only changes the version number); no real MGL 2
  is defined here.
- The documented migration is the MG-156 contract (specs/156-mg-156-canonical-formatter/contracts/) and the comment in
  include/midigenesis/mgl/format.h; this feature adds no new document.
- Text plans are migrated by their JSON form (the formatter route); the text parser refuses any version other than 1.
