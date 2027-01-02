# Feature Specification: Origin records for references and licence labels in the ledger (MG-2151)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2151 (CAP-0519, source unit R-IDEA-30336, drafted by research; artifact: the ledger tool mg_ledger; actor: system; owner-start). AC-1: every reference and licence label has an origin record, and saving one without an origin is refused. Test `backlog.cap_0519.ac01_record_origin_datasheet_reference_li` [fail: a label without origin is saved]. The idea follows the datasheet practice: a declared licence is only as good as the record of where it came from.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What are the command names? → A: `mg_ledger reference add ID --kind K --title T --licence L --from F --how H --on YYYY-MM-DD --by ACTOR --licence-source S`, `mg_ledger reference relabel ID --licence L --from ... --how ... --on ... --by ... --licence-source ...` and `mg_ledger reference list [--json]`. Refusals exit 2 with codes ledger.reference.origin_missing (naming the field), ledger.reference.duplicate, ledger.reference.unknown, ledger.reference.kind, ledger.reference.forbidden_path (FR-001..FR-003, FR-006, FR-007).
- Q: How is "obtained on" checked? → A: A calendar date in the form YYYY-MM-DD that exists; anything else is refused as origin_missing for that field (FR-002).
- Q: Which paths are forbidden in "obtained from" and "licence source"? → A: See the session of 2026-12-31 for the values and the fields; nothing is opened (Edge Cases).

### Session 2026-12-31 (research's sentences of 2026-12-25 from the ledger notes; where they differ from the text above, they hold)

- An origin holds obtained_from, obtained_how, obtained_on, recorded_by and licence_source. A field that is empty after removing spaces, tabs and line ends counts as missing. The option of the new field is `--how H` (add and relabel).
- The check also fails, naming the entry, for a block that is not a list, a double id, a reference without labels, an unknown kind, a bad date and a forbidden value. It passes an origin that is exactly `{"state": "unrecorded"}`. The commands never write that form; only the import of MG-1730 does, and list shows it as "origin: unrecorded".
- Every value, title and licence included, is refused when, with backslashes read as slashes and any letter case, it contains "holdout", "MidiGenesis-out" or "chart2/lock". The refusal doesn't repeat the value.
- recorded_by is a role or a project name, never an e-mail address or phone number; any value with an e-mail address is refused with ledger.reference.contact.

Defaults of the builder (reversible, not owner approvals):

- Q: What does an empty id, title or licence give? → A: `ledger.reference.missing`, naming the field. The five origin fields give `ledger.reference.origin_missing`.
- Q: What counts as a phone number in recorded_by? → A: Seven or more digits that only spaces and the signs + - ( ) . / stand between. It is refused with ledger.reference.contact too. A long number in another field (a DOI, a date) is not refused.
- Q: What if the stored block is not a list, or the entry to relabel has no list of labels? → A: add and relabel refuse with `ledger.reference.invalid` and write nothing; `validate` names the problem.
- Q: Does an empty list pass? → A: Yes, it holds no reference.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reference is saved only with its origin (Priority: P1)

The project's ledger records the outside references it relies on (a dataset, a paper, a sound font, a library) and the licence
label declared for each. Whoever adds one must say where it came from: the place it was obtained, when, by whom, and what the
licence label was taken from. A reference or licence label without that origin is refused and nothing is saved.

**Why this priority**: AC-1, the only acceptance item.

**Independent Test**: In a scratch copy of a small ledger: adding a reference with a licence label and a complete origin saves
it; adding one with the origin missing or with any origin field empty is refused with a named reason and the ledger file is
byte-identical before and after; a ledger edited by hand to hold a reference without an origin fails the ledger check, naming
the reference.

**Acceptance Scenarios**:

1. **Given** a reference with a licence label and a complete origin, **When** it is saved, **Then** the ledger holds it with its origin, and listing references shows it.
2. **Given** a reference or a licence label with no origin, or an origin with an empty field, **When** it is saved, **Then** it is refused naming the missing field, and the ledger is unchanged byte for byte.
3. **Given** a ledger file that already holds a reference without an origin (for example, edited by hand), **When** the ledger is checked, **Then** the check fails and names the reference and the missing field.
4. **Given** a ledger with no references at all (every ledger today), **When** it is checked or used, **Then** nothing changes: the same output and exit code as before.

### Edge Cases

- Changing a reference's licence label later needs a new origin for the new label (the label and its origin are saved together); the earlier label and origin are kept as history.
- A reference id that already exists: refused as a duplicate.
- An origin "obtained from" that names a path inside the holdout folders or another forbidden place: refused (the ledger never records those paths).
- A label "unknown": allowed only with an origin that says where the absence of a licence was observed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The ledger tool MUST let the system save a reference with an id, a kind, a title, a licence label and an origin record.
- **FR-002** (AC-1): An origin record MUST hold: obtained from (a link or a citation), obtained how (for example downloaded or cited), obtained on (a date), recorded by (a named actor), and the licence source (where the label was read). Every field MUST be non-empty.
- **FR-003** (AC-1): Saving a reference or a licence label without an origin, or with any empty origin field, MUST be refused with a named reason and MUST leave the ledger unchanged.
- **FR-004** (AC-1): The ledger check MUST fail for any stored reference or licence label without a complete origin, naming it and the missing field.
- **FR-005**: A ledger without references MUST behave exactly as today (old route; byte-identical check output).
- **FR-006**: Changing a licence label MUST save the new label with its own origin and keep the earlier label and origin.
- **FR-007**: The tool MUST list references with their current label and origin.

### Key Entities

- **Reference**: id, kind (one of the ids dataset, paper, soundfont, library, other; any other kind is refused with ledger.reference.kind), title, label history (each label with its origin).
- **Origin record**: obtained from, obtained how, obtained on, recorded by, licence source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 complete reference is saved; each of the 6 incomplete forms (no origin, and each of the 5 fields empty) is refused with 0 bytes of ledger change (test `backlog.cap_0519.ac01_record_origin_datasheet_reference_li`).
- **SC-002**: A planted ledger holding a reference without an origin fails the check, naming it (same test).
- **SC-003**: The existing ledger tool tests pass unchanged (rerun `^governance\.r6_ledger_cpp_`).

## Assumptions

- The references live in the ledger file as a new optional section; nothing is filled in by this feature (no existing references are migrated).
- The actor is the system (the ledger tool run by an agent or a person); there is no studio surface.
