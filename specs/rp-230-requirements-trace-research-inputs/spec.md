# Feature Specification: Requirements trace, research inputs (RP-230)

> **PARKED until rc.2.** Owner 2026-12-10 18:11 and 18:19 EST: the documentation system starts only after the next
> release candidate (rc.2). This feature is allocated and specified now, is not implemented before then, and is never
> deleted or archived during any documentation restructure.

**Feature Directory**: `specs/rp-230-requirements-trace-research-inputs`
**Created**: 2026-12-10
**Status**: Draft (PARKED)
**Input**: Research ledger RP-230 (P3; bound 2026-12-10 from alloc-research.md; steer.md 844e3741f). Acceptance
(verbatim): "Each input row cites its source record; 0 research obligation dropped in the loss audit; non-writer PASS".
Predecessors: owner Wave 0; unpark after rc.2. The inputs feed engineering MG-1176 and MG-1177 (backlog B22), which
follow this row; the loss-audit share reviews MG-1181 waves as they come. Governing record: steer.md 11.10 Q3 ("A 3
levels + optional (Rec.)": product intent plus observed behaviour plus an independent disposition of every legacy
obligation; stakeholder, system and component layers) and the DV-06, DV-07 and DV-12 scopes in steer 11.8.4.

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:11**: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so
  the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted
  during the documentation restructure"

## Context

The new requirement layers are written by engineering. Research supplies what the evidence says the product must do
or must not claim: needs backed by evidence, limits found in the studies, and a disposition for every obligation that
research records place on the product. Research also takes its share of the independent loss audit: no research
obligation may vanish when old documents are retired.

**Terms used in this spec**

- **Input row**: one need, limit or obligation, its source record (file and commit), and the layer it is offered to
  (stakeholder or system).
- **Research obligation**: a rule in a research record that the product or its documents must keep (for example an
  offline default, a claim limitation, a registered endpoint).
- **Disposition**: carried (named target requirement), superseded (named record), or dropped with owner words.
- **Loss audit**: a per-wave check that each obligation's disposition still holds after the wave.
- **Non-writer PASS**: a reviewer who wrote none of the rows reads them all and records PASS.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Start now? → A: No; every implementation task stays unticked as "blocked: parked until rc.2".
- Q: Which records are sources? → A: Research-owned records in docs/lab at the unpark commit (paper, registration,
  claim register, limitation wording); private run outputs and sealed material are never sources.
- Q: Can research drop an obligation? → A: No. Only the owner can, in words recorded beside the row; otherwise it is
  carried or superseded.
- Q: Who is the non-writer? → A: A research reviewer session or agent that wrote no input rows, named in the verdict.
- Q: When does the loss-audit share run? → A: Once per MG-1181 retirement wave, after that wave's list exists and before
  it is signed.
- Q: What unparks this feature? → A: rc.2 exists and the owner gives Wave 0 activation in words; the unpark is
  recorded in the research ledger notes before any implementation task starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sourced input rows (Priority: P1)

**Acceptance Scenarios**:

1. **Given** any input row, **Then** it names a source file and commit that a reader can open offline.

### User Story 2 - Every research obligation has a disposition (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the obligation list, **Then** each has exactly one disposition, and every "dropped" has owner words.

### User Story 3 - Loss audit per wave and non-writer review (Priority: P3)

**Acceptance Scenarios**:

1. **Given** a retirement wave list, **When** research checks it, **Then** 0 research obligations lose their only
   source without a carried or superseded target.
2. **Given** all rows, **Then** a non-writer records PASS or a list of fixes.

### Edge Cases

- One obligation stated in several records: one row, all sources listed.
- A source record that is itself on a retirement list: blocked until its obligation is carried.
- An obligation that conflicts with a newer owner decision: superseded, citing the decision.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every input row MUST cite its source record by path and commit.
- **FR-002**: Every research obligation MUST have one disposition; "dropped" needs recorded owner words.
- **FR-003**: Research MUST run its loss-audit share on each MG-1181 wave before signing and report 0 dropped
  obligations or block the wave.
- **FR-004**: A non-writer MUST review all rows and record PASS or fixes.
- **FR-005**: No private run output, sealed material or holdout path MUST be read or cited.
- **FR-006**: Research MUST NOT write the requirement layers themselves; it offers inputs to MG-1176 and MG-1177.
- **FR-007**: Nothing in this feature MUST start before rc.2 and Wave 0; the feature is never deleted or archived in
  a documentation restructure.
- **FR-008**: Research MUST NOT build the product, run CTest, install or run docs tools, call any provider or spend
  money, and MUST NOT read or cite private run outputs, sealed material or private paths in any output.

### Key Entities

- **Input row**: id, kind (need, limit, obligation), text, sources, target layer.
- **Disposition**: obligation id, kind, target or superseding record, owner words if dropped.
- **Wave audit**: wave id, obligations checked, result.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of input rows cite a source.
- **SC-002**: 0 research obligations dropped without owner words in any loss audit.
- **SC-003**: Non-writer PASS recorded.
- **SC-004**: While parked: 0 implementation tasks ticked.

## Assumptions

- MG-1176 and MG-1177 define the stakeholder and system layer formats; MG-1181 defines the waves.
