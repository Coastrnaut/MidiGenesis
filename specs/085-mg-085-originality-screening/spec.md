# Feature Specification: MG-085 Originality screening

**Feature Branch**: `main` (spec directory `085-mg-085-originality-screening`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-085 Originality screening: Compare interval/rhythm n-grams and transposition-tolerant fingerprints against approved reference corpus only. Acceptance: Synthetic copied motifs flagged; limitations and false positives documented; no legal guarantee."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Reference corpus? → A: Only original or approved material; screening is not a legal guarantee.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Originality screening (Priority: P1)

Transposition- and tempo-invariant interval/rhythm n-gram fingerprints are compared with an approved reference corpus only.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Transposed/augmented copy flagged; fresh song not flagged; unapproved reference refused; disclaimer present.

**Acceptance Scenarios**:

1. **Given** a transposed copy of a fixture tune, **When** screened, **Then** flagged

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Copied motifs MUST be flagged.
- **FR-002**: Only approved references MAY be added.
- **FR-003**: Reports MUST carry a no-legal-guarantee disclaimer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Copy flagged, original clear.

## Assumptions

- False positives/negatives are possible; documented in the disclaimer.
