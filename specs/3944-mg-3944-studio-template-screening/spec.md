# Feature Specification: The template panel shows the screening result and its explanation

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3944 Studio: the template panel shows the screening explanation (composer/templates.h;
MG-2511 split from passed core work df571c84cd). AC-1: each template row shows its screening result and explanation |
AC-2: the explanation matches the core result | AC-3: a template without an explanation shows none rather than a guess;
offscreen test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: Do the rows change while the person types parameter values? → A: No. A row describes the template's own texts;
  typed values are explained only in the explanation area of the selected template.
- Q: Which typed values are explained when the preview is refused for screening? → A: Every typed value whose core
  explanation list is not empty, in the order the template declares its parameters; the core's refusal names only the
  first, the status line keeps that message unchanged.
- Q: Does the explanation area replace the status line? → A: No. The status line keeps the core's refusal message; the
  area adds the explanation beside it.

### Session 2026-12-23

Repair of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: Which scenario checks FR-005 (tooltip) and FR-006 (description)? → A: User Story 1 scenario 4.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each template's screening result (Priority: P1)

The prompt template panel lists templates. Every template text is screened for hidden characters, phrases addressed to
a model, and artist or work references (MG-449), and MG-2511 added a plain explanation of each hit: where it is, what
was found (a character by its code point, never the character itself), why it matters, who uses the character
legitimately, and how to fix it. The panel now shows the result on every row and the explanation of the selected
template under its description.

**Why this priority**: the explanation exists in the core only; the musician sees a bare refusal or nothing.

**Independent Test**: A planted template with hits gives a row that counts them and an explanation equal to the core's
notice text; every built-in row reads "nothing found".

**Acceptance Scenarios**:

1. **Given** a template with no screening hit, **When** its row is shown, **Then** the row ends with "screening: nothing
   found" and the explanation area reads "Screening found nothing in this template." with no other text.
2. **Given** a template with two hidden characters in its body, **When** its row is shown, **Then** the row ends with
   "screening: 2 findings", and when it is selected the explanation area reads "Screening found 2 findings in this
   template:" followed by the core's notice text for that template, line for line.
3. **Given** the selected template, **When** a typed parameter value is refused for a hidden character, a phrase
   addressed to a model or an artist reference, **Then** the explanation area adds "In the value typed for <label>:"
   followed by the core's notice text for that value.
4. **Given** any row, **Then** its tooltip equals the explanation area's text for that template, and the area's
   description is 'Template screening'.

---

### User Story 2 - No guess when there is no explanation (Priority: P1)

When the core gives no explanation, the panel shows none: no invented reason or fix.

**Independent Test**: A typed value refused for a reason the screening does not explain (a value that is not one of the
choices, too long, braces) shows only the core's refusal message and no explanation lines.

**Acceptance Scenarios**:

1. **Given** a typed value refused as "composer.template.value", **When** the panel updates, **Then** the status shows the
   core message and the explanation area holds only the template's own line, with no "In the value typed" part.

### Edge Cases

- More than 8 hidden characters in one field: the core text already shortens them to 8 lines and "N more invisible
  characters were found"; the panel shows that text as it is.
- A filter that lists no template: the explanation area is empty.
- The row text stays plain text; the screening part is also in the row's tooltip, readable by assistive technology.
- The explanation never contains the hidden character itself (the core names it by code point).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every row of the template list (built from the template's own texts, never from typed values) MUST end with " - screening: nothing found" when the core explanation list of
  that template is empty, otherwise " - screening: N finding(s)" with N the length of that list ("1 finding", "N findings").
- **FR-002**: The panel MUST show, under the template description, an explanation area for the selected template:
  "Screening found nothing in this template." or "Screening found 1 finding in this template:" / "Screening found N
  findings in this template:" followed by the core's notice text for that template's explanation list, unchanged. With
  no template listed (a filter that matches none), the area is empty.
- **FR-003**: When rendering the preview is refused with a screening code (hidden character, phrase addressed to a model,
  artist reference) for a typed value, the explanation area MUST add "In the value typed for <parameter label>:" and the
  core's notice text for that value's explanations, for each typed value that has explanations, in the template's
  parameter order. The status line keeps the core's refusal message unchanged.
- **FR-004**: When the core gives no explanation, the panel MUST add none: no reason, fix or count of its own.
- **FR-005**: Each row's tooltip MUST hold the same explanation area text for that template, so the result is reachable
  without selecting the row.
- **FR-006**: The explanation area MUST be a word-wrapped label that is text, not colour: its text is what is spoken, "Template screening" is its
  description (MG-529 FR-004).
- **FR-007**: Showing the screening MUST change nothing else: the filter, selection, preview, apply and the brief behave as
  before; nothing is sent.

### Key Entities

- **Screening explanation**: the core's per-hit explanation (code, place, position, what was found, why, writing systems,
  fix) and its notice text.
- **Row result**: "nothing found" or the count of explanations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted template with hidden characters, an override phrase and none of them in another template, the
  rows give the exact counts and the selected explanation equals the core's notice text (byte for byte after the heading).
- **SC-002**: Every built-in template row reads "screening: nothing found" and shows no explanation lines.
- **SC-003**: A typed hidden character adds the core's explanation for that value; a typed value refused for another reason
  adds none.
- **SC-004**: The existing template panel tests pass unchanged.

## Assumptions

- The template list holds the built-in templates (MG-449). A planted template is supplied through a test seam that
  replaces the list's source; the built-in catalogue is unchanged.
- The core explanation and notice text (MG-2511) are used as they are.
