# Feature Specification: Served and pinned model shown and recorded everywhere

**Feature Branch**: `feat/g-privacy`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3798 (split from MG-2620; source R8-347, residual after MG-657). The studio names both the served and the
pinned model after a reply; every run and audit output that names a model carries both; two drafts made with two
different configured models show different provenance when compared.

Words used here: the **served** model is the one the provider says answered. The **pinned** model is the one the person
or the run asked for by its exact name. They can differ, for example when a provider answers with a newer version.

## Clarifications

### Session 2026-12-20

Answered with documented defaults, as the runbook allows for reversible choices.

- Q: The session audit writes the requested name when an answer names no model. How is that told apart from a served one? → A: Such a record says that the model was not reported, and the table of calls carries that mark on. All other records stay as they are.
- Q: What does an entry of a call without an answer carry? → A: Its pinned name and the failure code. The served name is empty in the cell and direct call records; the audit keeps its rule of writing the requested name beside the failure.
- Q: Which name is the pinned one in a factory cell or a direct call? → A: The exact model name of the arm or route settings, because those runs refuse anything that is not an exact name.
- Q: Does the table of calls count calls of one served model apart when their pinned models differ? → A: Yes. Two pinned models are two configurations.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio says which model answered and which was asked for (Priority: P1)

After a connection check gets a reply, the status text names the served and the pinned model. When they differ, it says
so in words.

**Why this priority**: a musician who chose one model should see at once when another one answered.

**Independent Test**: `backlog.r8_347.ac02_studio_names_served_and_pinned`, with a stand-in provider on this computer.

**Acceptance Scenarios**:

1. **Given** the pinned model A and a reply from model A, **When** the check ends, **Then** the text names A as served and
   A as pinned.
2. **Given** the pinned model A and a reply from model B, **When** the check ends, **Then** the text names B as served, A
   as pinned, and says that they differ.
3. **Given** a reply that names no model, **When** the check ends, **Then** the text says the served model was not
   reported and still names the pinned one. It does not present the pinned model as served.
4. **Given** no model was pinned (the newest one was chosen), **When** the check ends, **Then** the text names the served
   model and calls the other one "requested", not "pinned".

---

### User Story 2 - Every record of a call carries both names (Priority: P1)

A researcher reads the outputs of a run: the session audit, the table of calls made from it, the record of each factory
cell, the factory run record and the record of each direct call. Each entry about an answered call that names a model
names both.

**Why this priority**: results of two models could otherwise be pooled without anyone noticing.

**Independent Test**: `backlog.r8_347.ac03_every_output_carries_both`: each writer is run with planted answers, and one
check reads all outputs.

**Acceptance Scenarios**:

1. **Given** a planted answer from B while A was pinned, **When** each of the five outputs is written, **Then** every
   entry about the call names B as served and A as pinned.
2. **Given** a planted output whose entry lacks the served model, **When** the check reads it, **Then** the output and the
   entry are reported.
3. **Given** a planted output whose entry lacks the pinned model, **When** the check reads it, **Then** it is reported too.
4. **Given** outputs written before this feature, **When** they are read, **Then** they are still accepted by their
   readers.
5. **Given** a planted key and prompt text in the calls, **When** the five outputs are written, **Then** neither the key
   nor a hint of it is in them, and no output gained request text.

---

### User Story 3 - Two drafts of two models can be told apart (Priority: P1)

A musician makes one draft with model A and one with model B and compares them. The comparison names the model of each
draft, also when the provider answered both with the same model.

**Why this priority**: a comparison that names the same model for both drafts gives a wrong conclusion.

**Independent Test**: `backlog.r8_347.ac04_two_models_per_draft_provenance`.

**Acceptance Scenarios**:

1. **Given** two drafts made with A and B, each answered by its own model, **When** they are compared, **Then** the
   comparison names A for one and B for the other.
2. **Given** two drafts configured with A and B and both answered by C, **When** they are compared, **Then** the text and
   the data of the comparison differ for the two drafts: "C, pinned A" and "C, pinned B".
3. **Given** a stored draft from before this feature, **When** it is compared, **Then** it shows its one recorded name, the
   pinned one, and nothing is invented for the served one.

### Edge Cases

- No model was pinned (the newest or the best available one was used): the pinned name is empty in the audit, and its
  selection field says why. The studio text then names the requested model as "requested", not as "pinned".
- A call that got no answer: nothing was served. The entry has the pinned name and the failure code. The served name is
  empty in the cell and direct call records. The audit and its table keep the requested name beside the failure code.
- An answer that names no model: the audit record and the table of calls say that the model was not reported.
- Offline, mock and replay: they use the names of their scripts and are marked as mock or replay as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a reply, the connection check text MUST name the served model and the pinned model, and MUST say so
  when they differ.
- **FR-002**: When the reply names no model, the text MUST say "not reported" and MUST NOT show the pinned model as
  served.
- **FR-003**: Each entry about a call in the table of calls, the factory cell record and the direct call record MUST carry
  the served and the pinned model. The session audit and the factory run record already do and MUST keep doing so.
- **FR-008**: An answer that names no model MUST be marked as not reported in the session audit and in the table of calls.
- **FR-009**: The table of calls MUST total calls with different pinned models separately.
- **FR-004**: One check MUST read an output and report every entry that names one of the two without the other. It MUST
  name the output and the entry.
- **FR-005**: A draft MUST keep the served model beside the pinned one when they differ, and a comparison MUST show both.
- **FR-006**: Records without the new names MUST stay readable by their readers. The check
  reports them as incomplete, because it cannot know the missing name. A stored draft whose two names are equal MUST be written
  byte for byte as before.
- **FR-007**: No request text, key or key hint may be added to any output by this feature.

### Key Entities

- **Call entry**: served model, pinned model, and the existing fields of its output.
- **Draft provenance**: role, provider profile, pinned model, served model (only when different), mock mark. One
  name alone means that the served model was the same or was not reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all four cases of story 1 the text names what is known and nothing else. Showing only one name when they
  differ makes `backlog.r8_347.ac02_studio_names_served_and_pinned` fail.
- **SC-002**: The five outputs give 0 findings, and each of the planted faults gives exactly 1. A check that lets the
  missing served model pass makes `backlog.r8_347.ac03_every_output_carries_both` fail.
- **SC-003**: Two drafts with two pinned models never show the same provenance in the comparison. Writing the served model
  over the pinned one makes `backlog.r8_347.ac04_two_models_per_draft_provenance` fail.
- **SC-004**: The existing audit, factory, direct call and draft tests still pass.

## Assumptions

- "Every run and audit output that names a model" means outputs that describe a provider call: the five in story 2.
  Settings, plans and consent texts name a configured model before any call, so there is no served one to name.
- The Claude Code route writes its answers through the factory cell record, so it is covered by it.
- Tests use scripted providers and a stand-in on this computer. No provider is contacted and no key store is read.
