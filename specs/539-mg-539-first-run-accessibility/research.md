# Research: MG-539 First-run accessibility

Sources are recorded in the source register (S780..S789 range for this feature; S410 WCAG 2.2 and S411 Narrator
reused). Full note: `docs/round3/research/mg-539-first-run-accessibility.md`.

## Decision 1: Keyboard is sufficient for the whole journey

- **Decision**: Every step of the first-song journey (describe, create, optional listen, open in Edit, save) is a
  focusable control or a bound key combination; the automated test sends key events only.
- **Rationale**: WCAG 2.1.1 Keyboard and 2.1.2 No Keyboard Trap (design targets); Windows keyboard accessibility
  guidance (focus order, default button, Tab out of multi-line fields).
- **Alternatives**: A modal onboarding wizard (rejected: adds a pointer-oriented modal step and blocks the studio).

## Decision 2: Ctrl+Enter submits the description

- **Decision**: Ctrl+Enter in the multi-line description field runs Create song; Enter keeps inserting a new line.
- **Rationale**: In a multi-line field Enter belongs to the text; Ctrl+Enter is the common submit convention and is
  not bound in the MG-527 window key map (checked by test).
- **Alternatives**: Enter submits and Shift+Enter breaks a line (rejected: surprises people writing several lines).

## Decision 3: Listening is an alternative, never a gate

- **Decision**: After creation, Open in Edit and Save are offered next to Listen; when playback does not start the
  page says so in text and makes Open in Edit primary.
- **Rationale**: WCAG 1.3.3 Sensory Characteristics / no information by sound alone (design target); people without
  an output device or who cannot hear still complete the journey.

## Decision 4: First-run focus

- **Decision**: With no stored workspace choice, focus goes to the description field when the window is first shown.
- **Rationale**: Windows guidance: initial focus on the control where the person most likely starts; avoids a
  screen-reader user landing on the tab bar.
- **Alternatives**: Always focus the description (rejected: a returning user's chosen workspace keeps its focus).

## Decision 5: Test seam for the save dialog only

- **Decision**: `MainWindow::setSavePathProvider` replaces only the file dialog in tests.
- **Rationale**: The native save dialog is keyboard operable by Windows; the production save command and document
  path stay under test.
