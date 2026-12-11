# Feature Specification: Docs metamodel

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1171-mg-1171-docs-metamodel`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1171 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 0; research table DV-01; no predecessors, starts on
the owner's unpark). Scope as drafted: "Minimal typed metamodel (need types, link types, three authored levels plus
optional, mandatory fields) and rule fixtures". Acceptance as drafted: "docs CI: planted missing field, bad link type and
cycle each fail; positive fixture passes". Sources: `docs/lab/engineering/backlog.md` Wave P section, DV-01 note 1 and
the DOCMOD crosswalk rows DM-002, DM-003 and DM-006 (folded into DV-01); steer.md section 11.10 (owner answers Q1, Q3,
Q4, read at 3294afcef); CLAUDE.md docs Python exception (owner 2026-12-09) and the parking amendment (owner 2026-12-10
18:11 EST); Round 8 amendment 002 (docs tooling reconciled).

**Core rule**: the metamodel describes documentation records only. It never changes product code, test registration,
CTest labels, the ledgers or any `specs/` folder, and no product build, test or runtime reads it.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What are the four verification categories a `test` record must name? → A: `automated` (a check run by a
  program, for example a CTest test or a docs check), `manual-acceptance` (a person follows written steps and records the
  result), `daw-device` (a result observed in a DAW or on a device) and `exploratory` (a research or exploratory result).
  This follows steer.md 11.8.3 at 3294afcef ("Separate automated checks, manual acceptance, DAW/device results, and
  scientific exploratory results"). An `exploratory` test alone never counts as verifying a `req` (the rule check
  reports a `req` whose only verifying tests are `exploratory` as unverified, not as a failure).
- Q: What form do record ids and aliases take? → A: A fixed prefix per type plus four digits: `NEED-0001`, `REQ-0001`,
  `DES-0001`, `TST-0001`, `EVD-0001`, `DEC-0001`, `LIM-0001`. Ids are never reused, even after a record is retired.
  Aliases take the form `MG_<feature number>_<FR or SC>_<number>` for old spec items (for example `MG_001_FR_001` for
  FR-001 of MG-001) or `DV_<nn>` for the documentation handles. The id form is checked by plain steps (prefix, dash,
  exactly four digits), never by a regular expression.
- Q: Which words may the `lifecycle` field of a `req` record hold? → A: `proposed`, `current`, `superseded`, `retired`
  (steer.md 11.8.2 DOC-V9 plus `retired` for an obligation dropped with a signed reason and no successor). A
  `superseded` record MUST be the end of at least one `supersedes` link. The ledger words (`pending`, `in_progress`,
  `pass`, `blocked`, `not_run`) are refused.
- Q: Where does the metamodel live, and does it add documents to the count? → A: One structured file,
  `manual/metamodel/metamodel.toml`, holding a version number, a change note per version, the types, links, levels,
  categories, lifecycle words, id forms, the owner role per type (DM-003), the manual chapter each type belongs to
  (DM-006) and a short reconciliation note for DOCMOD and steer 11.10 (DM-002). The fixtures live under
  `manual/metamodel/fixtures/<case>/`. The file is counted as a structured file, not as a prose document, so it does not
  use one of the 39 documents or the nine manual files (DOC-V8 counts structured files separately).
- Q: What program runs the rule check, and how can it run before the docs environment (MG-1172) and docs job (MG-1173)
  exist? → A: A small read-only adapter `manual/_env/rules.py` that uses only the Python standard library, called by
  the `rules` step of the MG-1172 docs command (`python -I manual/_env/docs.py rules`), which the MG-1173 docs job runs.
  Because it needs no locked package, it can run on its own during this feature's work
  (`python -I manual/_env/rules.py --fixtures`); that standalone call is a development aid, not a second documented
  docs command. The acceptance is recorded when the MG-1173 docs job first runs the `rules` step. The Sphinx-Needs
  settings are derived from the same metamodel file by the docs configuration (MG-1172), so the metamodel is defined
  once.

## User Scenarios & Testing *(mandatory)*

The users are the documentation authors (engineering lead, PM, research) who will write needs, requirements and design
records once the documentation system is unparked, and the docs CI job (MG-1173) that rejects malformed records.

### User Story 1 - One place says what a documentation record may be (Priority: P1)

An author opens one versioned metamodel file and finds every allowed record type, every allowed link type with its
direction and how many links of that type a record may or must have, the mandatory fields of each type, and the
authored levels.

**Why this priority**: Every later documentation feature (MG-1172..MG-1182) builds on these types; without one agreed
definition records drift and traceability cannot be checked.

**Independent Test**: read the metamodel file; each of the 7 record types, 6 link types, 3 mandatory levels, 2 optional
levels and 4 verification categories is listed exactly once with its rules.

**Acceptance Scenarios**:

1. **Given** the metamodel file, **When** an author looks up the record type `req`, **Then** the file lists its
   mandatory fields, its level, the link types it may start and end, and their counts.
2. **Given** the metamodel file, **When** an author looks for a second definition of the same type elsewhere in the
   repository, **Then** none exists (one versioned metamodel, one place).
3. **Given** the metamodel file, **When** an author reads its header, **Then** it shows a version number and a change
   note for that version.

---

### User Story 2 - Malformed records are rejected (Priority: P1)

When a record breaks the metamodel (a mandatory field missing, a link type that is not allowed between the two record
types, or a cycle in links that must not form cycles), the rule check fails and names the record, the rule and the
fixture or file.

**Why this priority**: This is the drafted acceptance; a metamodel that is not enforced is only a wish.

**Independent Test**: run the rule check over the planted fixtures; each planted negative fails with its own rule named;
the positive fixture passes.

**Acceptance Scenarios**:

1. **Given** a planted fixture with a `req` record missing its mandatory `lifecycle` field, **When** the rule check
   runs, **Then** it fails naming the record id, the field and the fixture file.
2. **Given** a planted fixture with a `verifies` link from a `need` record to a `req` record (not allowed: only `test`
   records may verify), **When** the rule check runs, **Then** it fails naming the link, both ends and the rule.
3. **Given** a planted fixture where three `req` records refine each other in a ring, **When** the rule check runs,
   **Then** it fails naming the records on the cycle.
4. **Given** the positive fixture that uses every record type and every link type correctly, **When** the rule check
   runs, **Then** it passes with zero findings.

---

### User Story 3 - Stable ids and old aliases (Priority: P2)

Each record keeps one stable product id for its whole life, and may carry aliases for the ids it came from (for example
`MG_001_FR_001` for FR-001 of MG-001's spec), so old references still resolve.

**Why this priority**: Later waves (MG-1176, MG-1177) recover legacy obligations; aliases keep the trail from the old
spec ids to the new records.

**Independent Test**: a planted fixture with two records claiming the same alias, and one with an id that changes
form, each fail; the positive fixture's aliases resolve to exactly one record each.

**Acceptance Scenarios**:

1. **Given** two records that list the same alias, **When** the rule check runs, **Then** it fails naming the alias and
   both records.
2. **Given** a record whose id does not follow the id form of its type, **When** the rule check runs, **Then** it fails
   naming the record and the expected form.

### Edge Cases

- A record of an optional level (detailed design, unit) is allowed but never required; a record with no level fails.
- A `req` record whose lifecycle is `retired` or `superseded` keeps its id and links; it is not deleted (retired
  records stay).
- A `supersedes` link joins two records of the same type only, and its end record must be `superseded` (for `req`); superseding across types fails.
- The requirement `lifecycle` field is separate from the ledger's feature state; a record that copies a ledger state
  word into `lifecycle` (for example `pass`) fails because the allowed lifecycle words are different.
- An empty fixture (no records) passes the rule check with zero findings and is reported as empty.
- The rule check reads only the files it is given (the metamodel and the fixture or manual records); it never reads
  `out/r6-holdout`, any run folder or the ledgers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold exactly one versioned metamodel file for documentation records,
  `manual/metamodel/metamodel.toml`, with a version number and a change note per version; no other file may define
  record types, link types or levels (the docs configuration derives its settings from this file).
- **FR-002**: The metamodel MUST define these 7 record types: `need`, `req`, `design`, `test`, `evidence`, `decision`,
  `limitation`.
- **FR-003**: The metamodel MUST define these 6 link types, each with an allowed start type, allowed end type and a
  count rule (how many such links a record may or must have):
  - `derives_from`: from `req` to `need` or `req`; a `req` at system level has at least one; no cycles.
  - `refines`: from `req` or `design` to `req` or `design`; no minimum; no cycles.
  - `satisfies`: from `design` to `req`; no minimum.
  - `verifies`: from `test` to `req` or `design`; every `test` has at least one.
  - `evidenced_by`: from `test` or `req` to `evidence`; no minimum.
  - `supersedes`: between two records of the same type; at most one per record; no cycles.
  A `need` with no `req` deriving from it is allowed (it is reported by MG-1176 as "none yet").
- **FR-004**: The metamodel MUST define 3 mandatory authored levels (stakeholder, system, component/interface) and 2
  optional levels (detailed design, unit), and each record MUST carry exactly one level. Allowed levels per type: `need`
  stakeholder; `req` system or component/interface; `design` component/interface, detailed design or unit; `test`,
  `evidence`, `decision` and `limitation` any level.
- **FR-005**: The metamodel MUST define 4 verification categories for `test` records: `automated`,
  `manual-acceptance`, `daw-device` and `exploratory`; each `test` record MUST carry exactly one, and a `req` verified
  only by `exploratory` tests MUST be reported as unverified.
- **FR-006**: The metamodel MUST define the mandatory fields per record type, including for every type: id, title,
  level, owner and source; extra mandatory fields per type: `test` `category`; `evidence` `revision` and `config`;
  `decision` `status`; `limitation` `scope`; `need` and `design` none; and for `req` records a `lifecycle` field with one of `proposed`, `current`, `superseded`,
  `retired` (the ledger words `pending`, `in_progress`, `pass`, `blocked`, `not_run` are refused).
- **FR-007**: Every record MUST have one stable id of the form `<PREFIX>-<four digits>` with the prefix of its type
  (`NEED`, `REQ`, `DES`, `TST`, `EVD`, `DEC`, `LIM`); ids are never reused. A record MAY list aliases of the form
  `MG_<feature number>_<FR or SC>_<number>` (for example `MG_001_FR_001`) or `DV_<two digits>` (for example `DV_01`); an
  alias MUST resolve to exactly one record.
- **FR-008**: The rule check MUST fail on: a missing mandatory field, an unknown record type, an unknown link type, a
  link between types the metamodel does not allow, a broken count rule, a cycle among `derives_from`, `refines` or
  `supersedes` links, a duplicate id or alias, and an id that does not follow its type's form.
- **FR-009**: Every failure MUST name the file, the record id (and link, if any) and the broken rule in plain words.
- **FR-010**: The feature MUST ship one positive fixture that uses all 7 record types and all 6 link types correctly,
  and 7 planted negative fixture folders: `missing-field`, `bad-link`, `cycle`, `duplicate-alias`, `bad-id`,
  `ledger-word` and `more-rules` (one record each for unknown type, unknown link, link count, level, category,
  duplicate id, alias form and supersede target). Each folder holds an `expected.txt` naming every finding it must
  produce.
- **FR-011**: The rule check (`manual/_env/rules.py`, standard library only) MUST be run by the `rules` step of the
  MG-1172 docs command and the MG-1173 docs job, and otherwise only by hand as a development aid. It checks fixture
  records (`records.toml`) and the real manual through the records export the docs build writes
  (`build/manual/html/needs.json`), so manual pages are never parsed a second way;
  it MUST NOT be a CMake target, build step, test-preset step or gate step, and no product build, test or runtime may
  read the metamodel or the manual.
- **FR-012**: The metamodel file MUST record, inside it, the reconciliation of DOCMOD with steer 11.10 (DM-002), the owner
  role of each record type (DM-003) and the manual structure the record types map to (DM-006).
- **FR-013**: The feature MUST NOT delete, move or edit any `specs/` folder, ledger, test registration or product file.
- **FR-014**: The rule check MUST exit 0 with no findings, 1 with findings (or a fixture that did not behave as
  expected) and 2 on a bad option or an unreadable or self-contradicting metamodel; it MUST print one line per finding
  (`file: record: rule: message`) and finish over all fixtures in under 5 seconds.

### Key Entities

- **Record type**: name, level rules, mandatory fields, id form.
- **Link type**: name, allowed start type, allowed end type, count rule, whether cycles are forbidden.
- **Level**: name, mandatory or optional.
- **Verification category**: name, meaning.
- **Record** (in a fixture or the manual): id, aliases, type, level, fields, links.
- **Finding**: file, record id, link (optional), rule, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The positive fixture passes with 0 findings.
- **SC-002**: Each of the 7 planted negative fixture folders fails with exactly the findings listed in its
  `expected.txt`, and every rule of FR-008 is named by at least one of them.
- **SC-003**: 7 of 7 record types, 6 of 6 link types, 5 levels (3 mandatory, 2 optional) and 4 verification categories
  are defined exactly once, in one file.
- **SC-004**: 0 product build, test or gate steps read the metamodel or its fixtures (checked by the independence test
  of MG-1173).
- **SC-005**: Every rule for a record type sits in that type's one table in the metamodel file, and 0 rules are
  defined in any second file (checked by a reviewer reading the one file).

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark; nothing here is implemented before then.
- The docs environment (MG-1172) and docs CI job (MG-1173) follow this feature; until they exist, the fixtures and the
  expected outcome of each are written down, and the acceptance is recorded when MG-1173 first runs the rule check.
- The manual lives under `manual/` (CLAUDE.md); the metamodel lives at `manual/metamodel/metamodel.toml` and is read in
  place. It is a structured file, counted apart from the 39 documents and the nine manual files.
- Spec Kit and the `specs/` folders are unchanged (steer 11.10 Q5).
