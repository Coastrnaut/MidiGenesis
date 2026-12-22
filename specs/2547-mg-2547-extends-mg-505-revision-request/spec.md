# Feature Specification: MG-2547 Keep the model credit when a candidate is promoted by merge

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-505 (source R8-274, CX015-0024; full review: not covered). AC-1: keep model
credit through merge promotion at the revision lineage [test addition]. Test backlog.r8_274.ac01; planted: MG-505
behaviour reverted to its passed state, so this ask fails.

## Context

A revision request (MG-505) sent to a provider profile gives a candidate whose version records the model that wrote
it (MG-378 provider label). The musician then promotes that candidate onto the song by merge (MG-388: the person
accepts a three-way merge with the candidate as second parent). Today the promoted version records no model: the
person is its author and only the candidate version, one parent back, still names the model. The phrase history
(MG-3048 "studio song lineage") therefore shows the promotion step with no model, so a reader of the song's history
cannot see from that step that the notes it brought in were written by a model. Accepting part of a candidate (MG-508)
already keeps the credit; the whole-candidate promotion does not.

## Clarifications

### Session 2026-12-22

- Q: Is the credit stored on the promoted version or worked out from its candidate parent when read? → A: stored on
  the promoted version (the same label the candidate version holds), so history, search and lineage all see it without
  walking parents; reversible lead default.
- Q: Where does the test's candidate come from? → A: an assistant's candidate version saved with a provider label on
  its own branch, as the MG-363 role and MG-505 revision paths save their results; no provider is called (the label is
  given by the test).
- Q: What exactly is the planted case? → A: the promotion done the passed way, with no label passed to the promoted
  version; the test's check that the promoted version names the model must fail on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A promoted candidate still says which model wrote it (Priority: P1)

**Why this priority**: honest credit for model-written music is a product rule (provenance, no hidden AI authorship).

**Independent Test**: backlog.r8_274.ac01 on an in-memory song.

**Acceptance Scenarios**:

1. **Given** a candidate version made through a provider profile and model label, **When** the person promotes it by
   merge, **Then** the promoted version's record names the same profile and model, its author is still the person and
   its operation is still a promotion.
2. **Given** that song, **When** the phrase history of the promoted bars is read, **Then** the promotion step names the
   model.
3. **Given** a candidate made by an assistant with no provider (an offline role), **When** promoted, **Then** the
   promoted version names no model.
4. **Given** the planted passed behaviour (no credit recorded at promotion), **When** the test runs, **Then** it reports
   a failure.

### Edge Cases

- Versions promoted before this feature: read as before (no model on the promotion step); nothing is rewritten.
- A promotion with conflicts: refused as today (nothing stored).
- Keeping a candidate as a named alternative (MG-388 option 1) is not a merge: unchanged.
- A merge of two of the person's branches with a provider label: refused as today (FR-002a).
- The person's own label never replaces the model label; labels follow the MG-378 rules (no key-like text).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge promotion of a candidate whose version carries a provider label MUST record that same label on
  the promoted version.
- **FR-002**: The promoted version's author (the person), operation (merge), parents (the target head first, the
  candidate second) and decision (promote, naming the candidate and its content hash) MUST be as today.
- **FR-002a**: Only a merge that promotes a candidate may carry a provider label; any other merge (for example of two
  of the person's own branches) MUST still be refused one, as today.
- **FR-003**: A candidate without a provider label MUST give a promoted version without one.
- **FR-004**: The phrase history MUST show the model on the promotion step.
- **FR-005**: Stored songs replay unchanged: versions promoted before this feature keep no label and are never rewritten;
  a missing label takes the old route.
- **FR-006**: The test MUST include the planted passed behaviour and fail it; offline, no provider call.

### Key Entities

- **Provider label** (profile, model): MG-378, labels only.
- **Merge promotion**: the person's acceptance of a whole candidate as a merge.

## Success Criteria *(mandatory)*

- **SC-001**: 4 of 4 scenarios pass; the planted case is caught.
- **SC-002**: The MG-388 promotion, MG-508 partial acceptance and MG-3048 lineage tests pass unchanged.

## Assumptions

- MG-505 is the source of model-made candidates; the test stands one in directly with the same stored form (an
  assistant version with a provider label), so the result does not depend on the revision-request path.

- "Model credit" is the MG-378 provider label; "revision lineage" is the version history read by MG-3048.
- The credit is recorded on the promoted version (Clarifications).
- No metric rows; no GUI part (the studio's history view shows the label it is given).
