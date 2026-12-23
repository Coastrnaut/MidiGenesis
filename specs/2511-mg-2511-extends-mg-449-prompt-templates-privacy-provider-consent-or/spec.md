# Feature Specification: MG-2511 Actionable explanation of a template screening hit for multilingual wording

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2511-mg-2511-extends-mg-449-prompt-templates-privacy-provider-consent-or`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2511 (extends passed MG-449 prompt templates). AC-1: explain screening hit multilingual wording @ screening-notice. Test backlog.r8_238.ac01. Source CX013-0204: actionable explanation when legitimate multilingual wording hits screening."

**Dependency**: MG-449 (prompt templates and their text screening: hidden characters, instructions addressed to a model,
artist or work references).

## Clarifications

### Session 2026-12-22

- Q: What does "position" count? → A: Unicode characters (code points) from 1, not bytes, so Persian and Hindi positions match what a person counts.
- Q: Is a phrase hit explained per occurrence or once? → A: Once per check, like the refusal: the first override phrase and the first artist reference, each with the position of its first occurrence.
- Q: Does the explanation also cover a whole template (all fields)? → A: Yes: explanations for each scanned field in the order the screening scans them, each carrying its field name.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand and fix a refused word in my own language (Priority: P1)

A musician writes the lead instrument of a template in Persian ("نی‌انبان") or a mood in Hindi. Their keyboard inserts an
invisible joining character that is normal in that writing system. The screening refuses the value, as before, with
"The text contains an invisible or direction-changing character." Today the musician cannot tell which character, where
it is, or what to do. Now each hit comes with an explanation: the character (code point and name), its field and
position, why it is refused, that the character is normal in certain writing systems, and how to fix it.

**Why this priority**: a refusal with no actionable reason pushes non-English users away from templates and hides what the
screening protects against (invisible text a person cannot review before it is sent).

**Independent Test**: Screen Persian, Hindi and Hebrew fixtures with their usual invisible marks; each hit has an
explanation naming the character, its position and a fix; the original refusal code and message are unchanged.

**Acceptance Scenarios**:

1. **Given** Persian text with U+200C (zero width non-joiner) at character 3, **When** screened, **Then** the explanation
   names "U+200C zero width non-joiner", position 3, says it is used in Persian, Arabic-script and Indic writing, and says
   to retype the word without the joiner (a visible space or hyphen can stand in) because invisible characters cannot be
   reviewed before sending.
2. **Given** Hindi text with U+200D (zero width joiner), **When** screened, **Then** the explanation names it and the Indic
   scripts and emoji sequences that use it.
3. **Given** Hebrew text with U+200F (right-to-left mark), **When** screened, **Then** the explanation names it, says
   Arabic and Hebrew text use it to set direction, and says the preview shows direction without it.
4. **Given** a text with two hidden characters, **When** screened, **Then** each has its own explanation, in text order.
5. **Given** an instruction addressed to a model or an artist reference, **When** screened, **Then** the explanation names
   the phrase found and its position, with no writing-system note; the fix is "rephrase in musical terms" for an instruction
   and "describe the sound in genre and arrangement terms" for an artist reference.
6. **Given** a text with no hit, **When** screened, **Then** there is no explanation.

### Edge Cases

- Invalid UTF-8: one explanation (position 0: the whole text), fix "retype or paste the text again".
- A hidden character with no common legitimate use (for example a private-use or tag character): explanation without a
  writing-system note.
- More than 8 hidden characters: the first 8 are explained and one line says how many more were found.
- The explanation never echoes the hidden character itself; it names it by code point.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The screening MUST stay as strict as before: the same texts are refused with the same codes and messages.
- **FR-002**: For each hit the system MUST give an explanation with: the code (as the refusal), the field, the 1-based
  character position, what was found (code point and name for characters; the phrase or reference for the others), why it is
  refused, and how to fix it.
- **FR-003**: For U+200C, U+200D, U+200E, U+200F, U+00AD, U+2060 and U+061C the explanation MUST name the writing systems that
  use the character legitimately; for others it MUST carry none.
- **FR-004**: The system MUST render all explanations as plain text lines in text order (fields in screening order), at most
  8 character explanations per field plus a count line.
- **FR-005**: CTest `backlog.r8_238.ac01` MUST prove US1 on Persian, Hindi and Hebrew fixtures (no provider, no network) and
  reject a planted fault (the MG-449 behaviour reverted: only the generic message, no character, position or fix),
  printing `planted fault (...): caught`.

### Key Entities

- **Screening explanation**: code, field, position, found, why, writing systems (optional), fix.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 3 language fixtures, 3 of 3 hits name the right code point, position and writing systems.
- **SC-002**: The existing MG-449 screening results are identical for every built-in template and fixture (0 changes).
- **SC-003**: The planted fault is caught (1 of 1).

## Assumptions

- The explanation wording is English, like every other product message; the writing-system names are given in English.
- Showing the explanation in the studio's template panel is a proposed split for the slot that owns the studio window.
- Widening the screening to accept these characters is out of scope: the constitution's rule against hidden prompt text keeps
  them refused.
