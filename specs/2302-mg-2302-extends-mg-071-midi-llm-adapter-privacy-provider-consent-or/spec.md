# Feature Specification: MG-2302 A mock phrase result is marked "not model validation" (extends MG-071)

**Feature Branch**: `feat/r7-g007-privacy` (spec directory `2302-mg-2302-extends-mg-071-midi-llm-adapter-privacy-provider-consent-or`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2302 (extends the passed MG-071 MIDI-LLM adapter). AC-1: mark mock result not model validation @
run-record [test-addition]. Test backlog.r8_029.ac01 [fails when MG-071 behaviour is reverted]."

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults (lead decision under owner decisions 311 and 323), no owner question.

- Q: Is the mark also added to the phrase log the window shows? → A: no; the log lines stay byte-identical (FR-004) and the mark
  lives in the record's own fields, so no existing log check or golden changes.
- Q: When does a non-mock provider whose reply is unusable count? → A: it falls back; source `fallback`, not model validation.
- Q: What is a "real model" here? → A: any provider that does not label itself mock; the record never inspects the model id, so a
  scripted non-mock provider in the test stands for it (no network).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A phrase written by a mock is never taken for model evidence (Priority: P1)

A language model can write a short MIDI phrase for one part (the text-to-MIDI route that replaced the MG-071 adapter after
MG-138 removed specialised neural music models). Tests and dry runs use mock providers. The outcome record of each phrase run
must say where the notes came from: a mock provider, a real model, or the deterministic fallback; and only notes written by a
real model may count as model validation. CLAUDE.md: "Mocks never count as real models."

**Why this priority**: it is the whole AC-1; today the record's engine text says "mock" but nothing states the validation status,
so a reader or a later check can count a mock phrase as model evidence.

**Independent Test**: run the phrase route with a mock provider that writes valid notes, with a non-mock scripted provider that
writes valid notes, and with a provider whose replies are unusable; the outcome record says source `mock`, `model` and
`fallback` respectively, and counts as model validation only for `model`.

**Acceptance Scenarios**:

1. **Given** a mock provider that writes valid notes, **When** the phrase is generated, **Then** the record says the source is a
   mock and that the result is not model validation, and the notes are applied as before.
2. **Given** a real (non-mock) provider that writes valid notes, **When** the phrase is generated, **Then** the record says the
   source is a model and counts as model validation.
3. **Given** unusable replies, **When** the phrase falls back, **Then** the record says the source is the fallback and not model
   validation.
4. **Given** the MG-071 behaviour (no validation mark), **When** the test oracle reads a mock record that does not say "not model
   validation", **Then** the oracle rejects it.

### Edge Cases

- A mock provider whose replies are unusable falls back: the source is `fallback`, not model validation.
- Locked notes and tracks stay untouched (unchanged MG-066 rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The phrase outcome record MUST state the source of the notes: one of `mock`, `model`, `fallback`.
- **FR-002**: The record MUST state whether the result counts as model validation; it is true only for source `model`.
- **FR-003**: A mock result MUST carry the plain mark "mock result: not model validation" in its record; a fallback result
  carries "fallback: not model validation"; a model result carries no mark.
- **FR-004**: Applied notes, the engine text and the existing log lines MUST stay unchanged (no change to stored songs or seeded
  output).
- **FR-005**: CTest `backlog.r8_029.ac01` MUST check FR-001..FR-004 with scripted providers only (no network, no spend) and MUST
  reject a planted MG-071-state record (mock source without the "not model validation" mark, or counted as validation).

### Key Entities

- **Phrase outcome record**: engine text, log, source (`mock` | `model` | `fallback`), counts-as-model-validation flag, mark text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 sources are reported correctly in the test runs.
- **SC-002**: 0 mock or fallback records count as model validation.
- **SC-003**: The applied notes of each run are identical to the notes before this change (same seed, same replies).
- **SC-004**: The planted MG-071-state record is rejected (1 of 1).

## Assumptions

- "Run record" is the phrase outcome record returned by the phrase route; the route does not write files itself.
- No specialised neural music model, training, tokenizer, weights or download is involved (MG-138).
