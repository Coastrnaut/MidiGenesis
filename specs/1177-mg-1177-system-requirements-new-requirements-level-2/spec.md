# Feature Specification: System requirements (new requirements, level 2)

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1177-mg-1177-system-requirements-new-requirements-level-2`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1177 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 1; research table DV-07). Predecessors: MG-1176 and
research's RP-230. Scope as drafted: "System requirements with independent acceptance and a disposition for every
legacy obligation (FR/SC across specs/)". Acceptance as drafted: "100% of legacy obligations in the pilot subsystem have
a disposition; needs check finds 0 orphans". Sources: steer.md 11.8.2 DOC-V3, 11.8.3 reverse-V method, 11.10 Q3 (read at
3294afcef); `docs/lab/engineering/backlog.md` DV-07 note 7 and DOCMOD AC-021.

**Core rule**: every still-binding legacy obligation (each FR and SC of the pilot subsystem's spec folders) gets its own
written disposition; nothing is dropped silently, and `specs/` is only read, never changed.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How are the pilot's spec folders chosen and their obligations listed without touching `specs/`? → A: The full folder
  names are listed by hand, one per line, in `manual/requirements/pilot-folders.txt` and reviewed by the lead. A read-only
  `obligations` step of the MG-1172 docs command (`python -I manual/_env/docs.py obligations`) reads each folder's
  `spec.md` and every `amendments/*.md` through git at the pinned commit, keeps each line that starts with `- **FR-` or
  `- **SC-` (plain string check, no regular expressions), and writes `build/docs-inputs/obligations.tsv`
  (`folder<TAB>id<TAB>text<TAB>commit`). The pinned commit is the first line of the disposition table (`# pinned <sha>`).
- Q: Where is the disposition table and what are its columns? → A: `manual/requirements/obligation-dispositions.tsv`,
  columns `folder`, `id`, `alias`, `disposition`, `targets` (comma-separated record ids, or empty), `reason`, `signer`,
  `date`. A structured file, counted apart from the 39 documents and the nine manual files.
- Q: Who may sign a `retired` row? → A: `owner` or `lead`, with the date. A row whose obligation is about privacy,
  security, consent, credentials or spend needs `owner` as signer (with the owner's words in `reason`); the check refuses
  `lead` there by reading a `protected` marker the author sets on such rows.
- Q: When is an acceptance statement "the same text" as the obligation? → A: When the two texts are equal after
  lower-casing and joining runs of spaces into one space. Near-copies are left to review; the check does not guess.
- Q: How does the metamodel change? → A: Version 3 with a change note naming MG-1177: `req` gains mandatory fields
  `acceptance` and `verification` (one of the four categories); the `derives_from` minimum for system-level `req` is
  reported under the name `orphan`; new rules `disposition-row` and `copied-acceptance`; the one rule check gains
  `--obligations FILE` and `--dispositions FILE`, passed by the docs command's `rules` step.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and research, who write system requirements and dispose of legacy obligations; the
owner, who must see that no promise made in an old spec has been lost; and the docs CI job (MG-1173), which rejects
gaps.

### User Story 1 - System requirements derived from needs, each with its own acceptance (Priority: P1)

An author writes system-level `req` records for the pilot subsystem. Each derives from at least one stakeholder need
(MG-1176) and carries an acceptance statement written for the requirement itself (not copied from an old spec), plus the
verification category it will use.

**Why this priority**: system requirements are the middle of the V; without them needs cannot be verified.

**Independent Test**: the rule check finds 0 system `req` records without a `derives_from` link to a need, an
acceptance statement or a planned verification category.

**Acceptance Scenarios**:

1. **Given** a system `req` with a `derives_from` link to a need and an acceptance statement, **When** the rule check
   runs, **Then** it passes.
2. **Given** a planted system `req` with no `derives_from` link, **When** the rule check runs, **Then** it fails with an
   `orphan` finding naming the record.
3. **Given** a `req` whose acceptance text is the same as the legacy FR text it disposes of, **When** the rule check
   runs, **Then** it reports a `copied-acceptance` finding.

---

### User Story 2 - Every legacy obligation of the pilot has a disposition (Priority: P1)

Each FR and SC in the pilot subsystem's spec folders appears once in a disposition table with one disposition: carried
into a `req`, merged into a `req`, turned into a `limitation`, or retired with a signed reason. A missing row or an
unknown disposition fails.

**Why this priority**: this is the drafted acceptance; it is the proof that nothing was lost (DOCMOD AC-021).

**Independent Test**: remove one row from a planted disposition table; the check fails naming the obligation.

**Acceptance Scenarios**:

1. **Given** the list of legacy obligations read from the pilot folders, **When** the disposition check runs, **Then**
   every obligation has exactly one row and the check passes.
2. **Given** a planted table missing one obligation, **When** the check runs, **Then** it fails naming the spec folder
   and the FR or SC id.
3. **Given** a row with disposition `retired` and no reason or signer, **When** the check runs, **Then** it fails.
4. **Given** a row with disposition `carried` naming a `req` id that does not exist, **When** the check runs, **Then** it
   fails.

---

### User Story 3 - Retired and superseded obligations stay findable (Priority: P2)

Every obligation that is retired or merged stays in the provenance table with its original folder, id, alias and
source commit, so a reader can always trace an old FR to its new home or the reason it was dropped.

**Why this priority**: later spec-folder retirement (MG-1180, MG-1181) depends on this trail.

**Independent Test**: look up an old alias (for example `MG_001_FR_001`); it resolves to exactly one row and, if
carried or merged, to one `req`.

**Acceptance Scenarios**:

1. **Given** any alias in the table, **When** a reader looks it up, **Then** it resolves to one row with folder, id,
   commit and disposition.
2. **Given** a `req` that carries an obligation, **When** a reader opens the `req`, **Then** it lists the alias.

### Edge Cases

- An obligation that was never implemented, is blocked, is negative ("must not"), or is about privacy, performance or a
  limitation gets a disposition like any other; none is skipped because it is awkward.
- An SC that is a business outcome with no buildable work is disposed of as `limitation` or `retired` with a reason, not
  forced into a `req`.
- One obligation split across two `req` records: one row, disposition `carried`, listing both `req` ids.
- Two obligations saying the same thing: two rows, both `merged` into the same `req`.
- Recovered behaviour from the MG-1176 inventory that no obligation asks for becomes a `req` only as `proposed` and only
  with owner or lead review; it is never `current` just because it exists.
- A folder whose spec is amended (`amendments/NNN.md`): obligations are read from the spec and every amendment at the
  pinned commit.
- Nothing reads `out/r6-holdout` or run folders.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The manual MUST hold system-level `req` records for the pilot subsystem, each with a `derives_from` link to
  at least one need, an acceptance statement, a planned verification category (one of the four MG-1171 categories) and
  a lifecycle word.
- **FR-002**: The feature MUST list every legacy obligation (each FR and SC, including amendments) of the pilot
  subsystem's spec folders (named in `manual/requirements/pilot-folders.txt`), read in place through git at one pinned
  commit by the docs command's `obligations` step, without changing `specs/`.
- **FR-003**: The feature MUST hold one disposition table, `manual/requirements/obligation-dispositions.tsv`, with
  exactly one row per listed obligation, giving folder, obligation id, alias (MG-1171 alias form), pinned commit,
  disposition and target or reason. Obligations are keyed by folder and id: when an amendment restates an id of its
  spec, the amendment's text replaces the spec's text and it stays one obligation (the row notes the amendment); an id
  that appears only in an amendment is its own obligation. So every alias stays in the form
  `MG_<feature number>_<FR or SC>_<number>`.
- **FR-004**: The allowed dispositions MUST be `carried` (to one or more `req` ids), `merged` (to one `req` id),
  `limitation` (to one `limitation` id) and `retired` (with a reason, a signer `owner` or `lead`, and a date; rows marked
  `protected` for privacy, security, consent, credentials or spend need signer `owner`); any other word fails.
- **FR-005**: The check MUST fail (finding `disposition-row`) on a missing obligation row, a duplicate row, an unknown
  disposition, a target id that does not exist, a `retired` row without reason, signer or date, a `protected` row signed
  by `lead`, or a pinned commit in the table that differs from the commit the obligations were read at.
- **FR-006**: The rule check MUST report as `orphan` any `req` without a `derives_from` link and any `need` that neither
  has a deriving `req` nor carries "none yet" (MG-1176), and the pilot MUST end with 0 orphans.
- **FR-007**: A `req`'s acceptance statement MUST NOT equal the text of the obligation it carries after lower-casing and
  joining runs of spaces (finding `copied-acceptance`); it is written for the requirement.
- **FR-008**: Every `req` that carries or merges an obligation MUST list that obligation's alias.
- **FR-009**: The check MUST report counts: obligations listed, rows, per disposition, `req` records, orphans; the
  obligations step and the rule check together MUST finish in under 10 seconds for the pilot.
- **FR-010**: The feature MUST NOT edit, move or delete any `specs/` folder, ledger, product file or test; `specs/` is
  read only through git; any path holding `holdout` is refused; no product build, test or runtime reads the new records.
- **FR-011**: The feature MUST ship 6 planted fixtures, each failing with one named finding: a missing row, an unknown
  disposition, a retired row without signer and a target that does not exist (each `disposition-row`), an orphan `req`
  (`orphan`) and a copied acceptance (`copied-acceptance`).
- **FR-012**: The feature MUST raise the MG-1171 metamodel to version 3 (mandatory `req` fields `acceptance` and
  `verification`; rules `orphan`, `disposition-row`, `copied-acceptance`) and extend the one rule check with
  `--obligations FILE` and `--dispositions FILE`; no second checker is written.

### Key Entities

- **System requirement**: `req` at level `system`; id, title, statement, acceptance, verification category, lifecycle,
  owner, source, aliases, links.
- **Legacy obligation**: spec folder, FR or SC id (or amendment item), text, pinned commit.
- **Disposition row**: obligation, alias, disposition, target ids or reason, signer (for `retired`).
- **Count report**: obligations, per disposition, requirements, orphans.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the pilot subsystem's legacy obligations have exactly one disposition row.
- **SC-002**: 0 orphans in the pilot (every system `req` derives from a need; every need is linked or "none yet").
- **SC-003**: 0 `copied-acceptance` findings.
- **SC-004**: Each of the 6 planted fixtures fails with its named finding.
- **SC-005**: 100% of aliases resolve to exactly one row.

## Assumptions

- Parked: starts after rc.2, the owner's unpark and MG-1176.
- The pilot subsystem is the one chosen in MG-1176 (MIDI input and output by default).
- Research's RP-230 gives per-obligation dispositions for research-backed items; research originals stay in place.
- Spec Kit and `specs/` stay unchanged (steer 11.10 Q5); retirement of folders is later and separate (MG-1180,
  MG-1181).
