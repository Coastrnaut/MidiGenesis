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
- A `req` record whose lifecycle says "retired" keeps its id and links; it is not deleted (retired records stay).
- A `supersedes` link may point to a retired record of the same type only; superseding across types fails.
- The requirement `lifecycle` field is separate from the ledger's feature state; a record that copies a ledger state
  word into `lifecycle` (for example `pass`) fails because the allowed lifecycle words are different.
- An empty fixture (no records) passes the rule check with zero findings and is reported as empty.
- The rule check reads only the files it is given (the metamodel and the fixture or manual records); it never reads
  `out/r6-holdout`, any run folder or the ledgers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold exactly one versioned metamodel file for documentation records, with a version
  number and a change note per version; no other file may define record types, link types or levels.
- **FR-002**: The metamodel MUST define these 7 record types: `need`, `req`, `design`, `test`, `evidence`, `decision`,
  `limitation`.
- **FR-003**: The metamodel MUST define these 6 link types, each with an allowed start type, allowed end type and a
  count rule (how many such links a record may or must have): `derives_from`, `refines`, `satisfies`, `verifies`,
  `evidenced_by`, `supersedes`.
- **FR-004**: The metamodel MUST define 3 mandatory authored levels (stakeholder, system, component/interface) and 2
  optional levels (detailed design, unit), and each record MUST carry exactly one level.
- **FR-005**: The metamodel MUST define 4 verification categories for `test` records (from steer.md 11.10 Q3, named in
  the clarifications) and each `test` record MUST carry exactly one.
- **FR-006**: The metamodel MUST define the mandatory fields per record type, including for every type: id, title,
  level, owner and source; and for `req` records a `lifecycle` field whose allowed words are distinct from the ledger's
  feature states.
- **FR-007**: Every record MUST have one stable id of the form defined per type, and MAY list aliases; an alias MUST
  resolve to exactly one record.
- **FR-008**: The rule check MUST fail on: a missing mandatory field, an unknown record type, an unknown link type, a
  link between types the metamodel does not allow, a broken count rule, a cycle among `derives_from`, `refines` or
  `supersedes` links, a duplicate id or alias, and an id that does not follow its type's form.
- **FR-009**: Every failure MUST name the file, the record id (and link, if any) and the broken rule in plain words.
- **FR-010**: The feature MUST ship one positive fixture that uses all 7 record types and all 6 link types correctly,
  and planted negative fixtures for at least: missing field, bad link type, cycle, duplicate alias.
- **FR-011**: The rule check MUST run only inside the locked docs environment (MG-1172) and the docs CI job (MG-1173);
  it MUST NOT be a CMake target, build step, test-preset step or gate step, and no product build, test or runtime may
  read the metamodel or the manual.
- **FR-012**: The metamodel MUST record, beside it, the reconciliation of DOCMOD with steer 11.10 (DM-002), the owner
  role of each record type (DM-003) and the manual structure the record types map to (DM-006).
- **FR-013**: The feature MUST NOT delete, move or edit any `specs/` folder, ledger, test registration or product file.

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
- **SC-002**: Each planted negative fixture (at least 4) fails, and each failure names its planted rule.
- **SC-003**: 7 of 7 record types, 6 of 6 link types, 5 levels (3 mandatory, 2 optional) and 4 verification categories
  are defined exactly once, in one file.
- **SC-004**: 0 product build, test or gate steps read the metamodel or its fixtures (checked by the independence test
  of MG-1173).
- **SC-005**: An author new to the metamodel can find the rules for any record type in under 2 minutes by reading the
  one file.

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark; nothing here is implemented before then.
- The docs environment (MG-1172) and docs CI job (MG-1173) follow this feature; until they exist, the fixtures and the
  expected outcome of each are written down, and the acceptance is recorded when MG-1173 first runs the rule check.
- The manual lives under `manual/` (CLAUDE.md); the metamodel lives in the manual's source tree and is read in place.
- Spec Kit and the `specs/` folders are unchanged (steer 11.10 Q5).
