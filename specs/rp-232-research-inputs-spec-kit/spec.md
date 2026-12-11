# Feature Specification: Research inputs to Spec Kit retirement (RP-232)

> **PARKED until rc.2.** Owner 2026-12-10 18:11 and 18:19 EST: the documentation system starts only after the next
> release candidate (rc.2). This feature is allocated and specified now, is not implemented before then, and is never
> deleted or archived during any documentation restructure.

**Feature Directory**: `specs/rp-232-research-inputs-spec-kit`
**Created**: 2026-12-10
**Status**: Draft (PARKED)
**Input**: Research ledger RP-232 (P3; bound 2026-12-10 from alloc-research.md; steer.md 844e3741f). Acceptance
(verbatim): "Pin inventory with path, commit, blob hash and reader; 0 pinned folder on any retirement list; review
verdict per wave". Predecessors: inventory part: owner Wave 0, unpark after rc.2 (feeds engineering MG-1180; B24
dropped here to avoid a cycle); review part: engineering MG-1180, MG-1086 amendment, MG-1181, X06, owner amendment.
Governing record: steer.md 11.10 Q5 ("A Shadow, then pilot (Rec.)") and Q6 ("A Signed waves (Rec.)": after X06 and an
explicit amendment, readers migrated first, exact per-record commit, path and bytes preserved, archive tag authorized
separately, unresolved or live-pinned folders kept).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so
  the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted
  during the documentation restructure"

## Context

Old spec folders may one day retire in signed waves. Research records point at exact files in specs/ and other gated
paths: the registration list, paper citations and rulings. If such a folder retired, those records would break.
Research lists every such pin so pinned folders stay live, and reviews each retirement wave and engineering's catalog
and resolver.

**Terms used in this spec**

- **Pin**: a research record that names a file by path and commit (or blob hash) and needs those exact bytes.
- **Pin row**: pinned path, commit, blob hash, reader (the research record that needs it).
- **Retirement list**: engineering's per-wave list of folders to retire (MG-1180, MG-1181).
- **Review verdict**: research's PASS or BLOCK per wave, with the pinned folders found on the list, if any.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Start now? → A: No; every implementation task stays unticked as "blocked: parked until rc.2". The review part
  also waits for X06 and the owner's retirement amendment.
- Q: Which research records are readers? → A: The registration list in tools/ledger/repath.cpp (read only, never
  edited), paper citations, rulings and the research ledger evidence entries, as of the unpark commit; the unparked run
  writes its full reader list in words before it starts.
- Q: How is the blob hash found? → A: From git for the pinned commit and path, written as the full hash; never computed
  by hand.
- Q: What if a pinned folder is on a list? → A: Verdict BLOCK for that wave until the folder is removed from the list
  or its reader is migrated with owner words.
- Q: Is anything deleted or tagged by research? → A: No. Tags and retirement are engineering's under separate owner
  authority.
- Q: What unparks this feature? → A: rc.2 exists and the owner gives Wave 0 activation in words; the unpark is
  recorded in the research ledger notes before any implementation task starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete pin inventory (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the readers list, **When** each reader's pins are read, **Then** each pin is a row with path, commit, blob
   hash and reader.
2. **Given** a recount by the written method, **Then** the count equals the rows.

### User Story 2 - No pinned folder retired (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a wave's retirement list, **Then** 0 folders in it hold a pinned path.

### User Story 3 - Per-wave review verdict (Priority: P3)

**Acceptance Scenarios**:

1. **Given** each wave and the catalog and resolver, **Then** a verdict PASS or BLOCK is recorded with reasons, and
   the resolver returns the exact pinned bytes for a sample of pins.

### Edge Cases

- A pin by path only, no commit: row marked "needs commit" and treated as pinned.
- A reader that is itself retiring: its pins stay until the reader's retirement is signed.
- Two readers pin the same file at different commits: two rows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory MUST list every pin with path, commit, blob hash and reader.
- **FR-002**: The inventory method MUST be written in plain words so a second reader can recount.
- **FR-003**: Each wave review MUST record PASS or BLOCK; any pinned folder on a list gives BLOCK.
- **FR-004**: Research MUST NOT edit the registration list, delete folders or create tags.
- **FR-005**: The review part MUST wait for X06 and the owner's retirement amendment.
- **FR-006**: Nothing in this feature MUST start before rc.2 and Wave 0; the feature is never deleted or archived in
  a documentation restructure.
- **FR-007**: Research MUST NOT build the product, run CTest, install or run docs tools, call any provider or spend
  money, and MUST NOT read or cite private run outputs, sealed material or private paths in any output.

### Key Entities

- **Pin row**: path, commit, blob hash, reader, note.
- **Wave verdict**: wave id, list commit, pinned folders found, result, reasons.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of pins found by the written method are rows with all four fields.
- **SC-002**: 0 pinned folders on any signed retirement list.
- **SC-003**: A verdict for 100% of waves.
- **SC-004**: While parked: 0 implementation tasks ticked.

## Assumptions

- MG-1180 defines the catalog and resolver; MG-1181 defines the waves.
