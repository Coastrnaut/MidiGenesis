# Feature Specification: MG-449 Prompt templates

**Feature Branch**: `449-mg-449-prompt-templates`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-449 Prompt templates: Original genre/arrangement prompts with editable parameters. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No artist imitation, no hidden prompt injection; tested schema. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-448 (quick start) and MG-447 (song brief). Templates are original
text written for MidiGenesis in genre and arrangement terms only, shipped with the application and read-only. Applying
a template fills the musician's brief; from then on the text belongs to the musician (the brief draft, MG-447) and is
saved exactly like typed text. Existing behaviour that stays unchanged: the brief, the arrangement template catalogue
(MG-251/MG-442, a different thing: song forms) and the genre profiles (MG-250).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which characters count as "hidden"? → A: C0/C1 control characters except line feed, DEL, soft hyphen U+00AD, zero-width and joiner characters U+200B..U+200F, bidirectional embeddings/overrides/isolates U+202A..U+202E and U+2066..U+2069, word joiner and invisible operators U+2060..U+2064, U+FEFF, the tag block U+E0000..U+E007F and private-use code points; refused in every template string and in typed parameter values (S802, S803).
- Q: Which phrases count as instruction override? → A: Case-insensitive phrases addressed to a model: "ignore previous", "ignore all previous", "ignore the above", "disregard previous", "disregard the above", "system prompt", "developer message", "you are now", "act as", "new instructions", "jailbreak"; refused in template strings and typed values. This is a defence-in-depth content rule for shipped text, not a guarantee against prompt injection (S439).
- Q: What happens to the brief's previous text when a template is applied? → A: The panel asks for confirmation when the brief is not empty; on confirmation the description and every field the template declares are replaced and the result is marked as an unsaved draft (MG-447 periodic checkpoint keeps it); fields the template does not declare are cleared so the brief matches the preview exactly.
- Q: Is the chosen template recorded? → A: No separate record: the filled brief is the musician's text. The template id is not stored in the brief (the brief schema stays unchanged); prompt history (MG-450) records the brief when a plan is requested.
- Q: How are structured fields parameterised? → A: A template's brief fields are literal values or a single whole-value placeholder (for example tempo `"{tempo}"` bound to a number parameter); instrument and constraint entries may contain placeholders like the body.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start from an original template (Priority: P1)

The musician opens the template list, filters it by category (genre or arrangement) or text, picks a template (for
example "Ambient soundscape" or "Build from a quiet intro"), adjusts its parameters (mood, tempo, length, lead
instrument) and sees the exact description the template will put into the brief. "Use template" fills the brief; the
musician can still edit every word.

**Why this priority**: Templates shorten the first-song journey and teach what a useful brief contains.

**Independent Test**: For every built-in template with default values, the filled brief's description equals the
preview text, and the structured fields equal the template's declared values.

**Acceptance Scenarios**:

1. **Given** the template list, **When** the musician filters by "arrangement", **Then** only arrangement templates are
   listed.
2. **Given** a template and changed parameter values, **When** the preview updates, **Then** it shows the full text that
   will be placed in the brief, nothing more.
3. **Given** "Use template", **When** applied, **Then** the brief shows the preview text and the template's structured
   fields, marked as an unsaved draft (MG-447), and nothing is sent anywhere.

---

### User Story 2 - Nothing hidden, no imitation (Priority: P1)

Every word a template contributes is visible in the preview and in the brief; templates add no hidden instructions,
invisible characters or text addressed to a model. Templates and parameter values never refer to imitating an artist,
band or existing song.

**Why this priority**: Acceptance gate ("no artist imitation, no hidden prompt injection").

**Independent Test**: Scan every template and every parameter choice: no artist/work reference, no invisible or
direction-changing characters, no instruction-override phrases; rendering is a pure substitution whose output contains
only template text and the visible parameter values.

**Acceptance Scenarios**:

1. **Given** a template containing an invisible character, a bidirectional control or an "ignore previous
   instructions" phrase, **When** it is checked, **Then** it is refused with the reason.
2. **Given** a template or a typed parameter value that says "in the style of" a person or song, **When** checked,
   **Then** it is refused.
3. **Given** a typed parameter value containing braces or control characters, **When** rendered, **Then** it is refused
   (no nested template expansion).

---

### User Story 3 - A tested, versioned template format (Priority: P2)

Templates use one strict versioned format (identifier, name, category, description, body with named placeholders,
typed parameters and structured brief fields). The same checks apply to every built-in template; unknown fields,
undeclared or unused placeholders and out-of-range defaults are refused.

**Why this priority**: A tested schema keeps future templates (and later user templates) safe by construction.

**Independent Test**: Schema refusal table plus "every built-in template validates and renders a valid brief".

**Acceptance Scenarios**:

1. **Given** a template with an unknown field, a placeholder without a parameter, a parameter never used or a default
   outside its range, **When** parsed, **Then** it is refused with a field-specific error.
2. **Given** the built-in catalogue, **When** each template is rendered with its defaults, **Then** each produces a brief
   that passes MG-447 validation.

### Edge Cases

- Parameter value at its bounds accepted; one step beyond refused; a choice not in the list refused.
- A template whose rendered description would exceed the brief limit is refused.
- Duplicate template identifiers in the catalogue are refused.
- Applying a template over a non-empty brief replaces the description and fields; the previous text is not lost because
  the draft is only replaced after the musician confirms, and the earlier draft remains in earlier checkpoints.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The application MUST ship at least 8 original templates covering genre and arrangement categories,
  written in genre/arrangement terms only.
- **FR-002**: Templates MUST use a strict versioned format; parsing MUST refuse unknown fields, wrong types, undeclared
  or unused placeholders, bad identifiers, out-of-range defaults and over-long texts.
- **FR-003**: Parameters MUST be typed (choice, number with range and step, short text with a length limit) with defaults.
- **FR-004**: Rendering MUST be a pure substitution of visible parameter values into the visible body; the result MUST
  contain nothing else.
- **FR-005**: Templates and parameter values MUST be refused when they reference imitating an artist or a work, contain
  invisible, format or bidirectional control characters, or contain instruction-override phrases addressed to a model.
- **FR-006**: Applying a template MUST fill the MG-447 brief (description and structured fields) as an unsaved draft
  and MUST NOT start any request.
- **FR-007**: The template list MUST support filtering by category and text; every control MUST have an accessible
  name and keyboard access.

### Key Entities

- **Prompt template**: id, name, category, description, body, parameters, structured brief fields.
- **Template parameter**: id, label, kind, choices or range, default.
- **Rendered template**: the filled brief plus the exact preview text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of built-in templates pass the safety scan and render a valid brief with defaults.
- **SC-002**: Every refusal case in the schema table is refused with its own error.
- **SC-003**: For every built-in template, the brief description after "Use template" equals the preview character for
  character.
- **SC-004**: 0 outbound requests while browsing, previewing and applying templates.

## Assumptions

- Templates are compiled into the application; user-imported templates are not in scope (the same parser would serve
  them later).
- Placeholders are written `{name}` with lowercase identifiers; literal braces are not allowed in bodies.
- Genre fields use the existing genre profile identifiers (MG-250 presets).
- The template picker is an undocked panel; docking belongs to MG-402..406.

## Non-goals

- No network template gallery, no model-written templates, no artist or song presets.
- No change to the arrangement form catalogue (MG-251).
