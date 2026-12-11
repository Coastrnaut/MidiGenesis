# Feature Specification: Curated internal research view for the manual (RP-231)

> **PARKED until rc.2.** Owner 2026-12-10 18:11 and 18:19 EST: the documentation system starts only after the next
> release candidate (rc.2). This feature is allocated and specified now, is not implemented before then, and is never
> deleted or archived during any documentation restructure.

**Feature Directory**: `specs/rp-231-curated-internal-research-view`
**Created**: 2026-12-10
**Status**: Draft (PARKED)
**Input**: Research ledger RP-231 (P3; bound 2026-12-10 from alloc-research.md; steer.md 844e3741f). Acceptance
(verbatim): "Every link resolves offline to a research original; 0 private or holdout paths in the allowlist; DOCMOD-15
amendment text ready for the owner". Predecessors: RP-189; engineering MG-1171..1173 (backlog B18, locked docs
environment and docs CI), MG-1175 (B21, read-only ledger views), MG-1182; owner Wave 0; unpark after rc.2. Governing
record: steer.md 11.10 Q9 ("A Curated internal (Rec.)": research-owned originals, internal curated references,
separately authorized public summaries; DOCMOD-15 to be amended to match), DOCMOD-046 and DOCMOD-047.

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so
  the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted
  during the documentation restructure"

## Context

The manual will show research by linking to its originals, not by moving or copying them. Research writes the link
list and the views the manual shows (for example the claim list and the research ledger view through MG-1175), drafts
an allowlist of what a future public summary may include, and drafts the amendment text that changes DOCMOD-15 to
match steer 11.10 Q9. Publication itself needs separate owner words.

**Terms used in this spec**

- **Research original**: a research-owned file in docs/lab at a named commit; it stays where it is.
- **Link list**: one row per manual link: label, target path, commit, view kind.
- **Public allowlist draft**: the paths and summary topics a future public summary may draw on; a draft only.
- **DOCMOD-15 amendment text**: the replacement wording for DOCMOD-15, ready for the owner to accept or reject.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Start now? → A: No; every implementation task stays unticked as "blocked: parked until rc.2".
- Q: Is any evidence moved or copied into the manual? → A: No. Links only (owner 2026-12-10 15:14: no copies in two
  places).
- Q: How is "resolves offline" checked? → A: Every link target exists in the checkout at the named commit, with no
  network access.
- Q: What is excluded from the allowlist? → A: Private run results, the private results repository, keys, sealed
  material, and any path whose name marks it as private or sealed; the draft is checked by reading names only.
- Q: Does an allowlist publish anything? → A: No. Any publication needs separate owner words (steer 11.10 "Still needs
  separate owner words" item 5).
- Q: What unparks this feature? → A: rc.2 exists and the owner gives Wave 0 activation in words; the unpark is
  recorded in the research ledger notes before any implementation task starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Link list that resolves offline (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the link list, **When** each target is looked up in the checkout without network, **Then** 100% exist.
2. **Given** any link, **Then** its target is research-owned per RP-189.

### User Story 2 - Clean public allowlist draft (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the allowlist draft, **Then** it holds 0 private or sealed paths.

### User Story 3 - DOCMOD-15 amendment text (Priority: P3)

**Acceptance Scenarios**:

1. **Given** the amendment text, **Then** it states the old wording, the new wording and the 11.10 Q9 basis, and
   waits for owner words.

### Edge Cases

- A research original renamed later: the link list pins a commit; the docs CI link check flags the drift.
- A record owned by engineering inside docs/lab: not linked as research; routed to engineering's views.
- A view that would need a copied table: replaced by a read-only view through MG-1175, or dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every link MUST point to a research original by path and commit and resolve offline.
- **FR-002**: No research file MUST be moved or copied for the manual.
- **FR-003**: The public allowlist draft MUST hold 0 private or sealed paths and publish nothing.
- **FR-004**: The DOCMOD-15 amendment text MUST give old wording, new wording and basis, for owner decision.
- **FR-005**: Research MUST NOT install or run docs tools; checks are by reading the checkout.
- **FR-006**: Nothing in this feature MUST start before rc.2, B18 and Wave 0; the feature is never deleted or archived
  in a documentation restructure.
- **FR-007**: Research MUST NOT build the product, run CTest, install or run docs tools, call any provider or spend
  money, and MUST NOT read or cite private run outputs, sealed material or private paths in any output.

### Key Entities

- **Link row**: label, target path, commit, view kind, owner class.
- **Allowlist row**: path or topic, reason, private check result.
- **Amendment draft**: old text, new text, basis.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of links resolve offline to research originals.
- **SC-002**: 0 private or sealed paths in the allowlist draft.
- **SC-003**: DOCMOD-15 amendment text delivered to the owner.
- **SC-004**: While parked: 0 implementation tasks ticked.

## Assumptions

- RP-189's inventory gives each docs/lab file's owner and class at the unpark commit.
- MG-1175 provides the read-only research ledger view.
