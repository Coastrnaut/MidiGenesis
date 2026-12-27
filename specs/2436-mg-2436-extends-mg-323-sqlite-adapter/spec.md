# Feature Specification: Unicode title survives a workspace schema migration (MG-2436, extends MG-323)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2436 (rule-8 addition to the passed MG-323 SQLite adapter; source R8-163, unit codex-wave-009:244). AC-1: Unicode title and load after schema migration (residual after MG-323). Start: owner-start.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What is the maximum title length the edge case uses? → A: The workspace title limit, 256 bytes (ids.h kMaxTitleBytes): 64 four-byte emoji, exactly 256 bytes (Edge Cases).
- Q: How is "byte-identical" compared? → A: The UTF-8 bytes of the stored title read back through the workspace service equal the bytes written; no Unicode normalization on either side (FR-001).
- Q: Which titles are checked? → A: Two: "Café 夜曲 🎹" with "é" written as e + U+0301, and the 256-byte emoji title; each through the same create, downgrade, upgrade and reopen path (SC-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An older workspace with a non-English title opens unchanged after an upgrade (Priority: P1)

A musician made a workspace with an older MidiGenesis, titled with accents, Asian script and an emoji ("Café 夜曲 🎹", with the accent stored as e + U+0301). A newer
MidiGenesis upgrades the workspace file to its schema when it opens it. The title, the song and the history must come back
exactly as they were, byte for byte.

**Why this priority**: AC-1; a migration that damages names silently loses the person's work identity.

**Independent Test**: A workspace with the Unicode title and 3 versions is created, closed, put back to the oldest schema the
upgrade supports (schema 4, as the existing upgrade test does), reopened and so upgraded, then closed and reopened again. The
title's bytes, the head and every version's content hash are equal to the originals. A planted lossy copy (the title replaced by
its Latin-1 approximation, "Caf? ?? ?") is rejected by the same comparison.

**Acceptance Scenarios**:

1. **Given** a schema 4 workspace with the title "Café 夜曲 🎹", **When** the current MidiGenesis opens it, **Then** it is upgraded to the current schema and the title is byte-identical.
2. **Given** the upgraded workspace, **When** it is closed and reopened, **Then** the title, head and version hashes are unchanged and the integrity check passes.
3. **Given** a planted copy whose title lost characters, **When** the comparison runs, **Then** it reports the difference.

### Edge Cases

- Characters outside the Basic Multilingual Plane (the emoji) and combining marks (e + U+0301) are both in the title, kept as written (no normalization).
- A title at the workspace limit of 256 bytes, made of 64 four-byte emoji, survives unchanged.
- Song text that carries Unicode (track names) is covered by the version content hashes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): A workspace title with accented letters, CJK characters, a combining mark and a 4-byte emoji MUST be byte-identical after create, close, downgrade to schema 4, upgrade on open, close and reopen.
- **FR-002** (AC-1): After the upgrade the workspace MUST be at the current schema, keep its head and the content hash of every version, and pass the integrity check.
- **FR-003**: The test MUST include a planted lossy copy that the same comparison used for the real case (title bytes, head, version hashes) rejects, naming the title as different.
- **FR-004**: The change is test-only; if the test finds a loss, the fix in the SQLite adapter is part of this feature and stored workspaces still open unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 Unicode titles (the mixed title and the 256-byte emoji title) and 3 of 3 version hashes are unchanged after the migration and a second reopen (test `backlog.r8_163.ac01_unicode_title_after_migration`).
- **SC-002**: 1 of 1 planted lossy copies is rejected (same test, its planted case).

## Assumptions

- Schema 4 is the oldest schema the in-place upgrade supports, as in MG-323's upgrade test.
- No migration step rewrites the title today; this feature proves it.
- The ledger marks MG-2436 "Start: owner-start": the spec is written ahead; implementation waits for the owner's start.
