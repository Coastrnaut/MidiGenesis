# Feature Specification: MG-3309 Full-review residuals near MG-416

**Feature Branch**: `feat/r7-g114-studio-window` (spec directory `3309-mg-3309-full-review-residual-mg-416`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: "AC-1: Musical interaction classified by incidental privacy keyword. [covered codex-wave-009:300]". The full review's
unit codex-wave-009:300 (source S561, held keys) asks: "Switch focus or destroy the panel while Space is held; check sound
stops and the next key press works."

**Design basis**: MG-416 piano keyboard beside the layered roll (Space auditions the focused key; auto-repeat never
retriggers; Escape, focus loss and hiding stop a pointer audition); MG-520 key audition strip (Space, Return or Enter).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Which tests register the scenarios? → A: backlog.mg_3309.ac01 (both keyboards, focus change and destroy) and
  backlog.mg_3309.ac01_planted, slots of one offscreen Qt test, 600 s timeout.
- Q: How does focus move away in the check? → A: A focus-out event sent to the keyboard (as MG-416's pointer check does);
  focus returns with a focus-in event before the next press.
- Q: On the strip, what counts as "auditions again"? → A: The strip's auditioner reports an active audition after the
  next Space press and none after its release.

## Gap found in MG-416's passed behaviour

MG-416's checks stop a note held with the pointer on focus loss and destruction, and stop a held Space only with Escape.
Nothing checks a note held with **Space** when focus moves away or the keyboard is destroyed, that the late Space
release then sends nothing, or that the next key press auditions again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A held Space never leaves a stuck note (Priority: P1)

A musician holds Space on a piano key to hear it and, while holding, clicks elsewhere (or the panel closes). The sound
stops at once. Releasing Space later does nothing. Back on the keyboard, the next Space press sounds the key again.

**Independent Test**: Offscreen, with a recording audition output: Space press on the keyboard, focus moved away (or the
keyboard destroyed), Space released, focus back, Space pressed and released.

**Acceptance Scenarios**:

1. **Given** Space held on the layered roll's piano keyboard, **When** focus moves to another control, **Then** exactly one
   note-off follows the note-on, the later Space release adds nothing, and after focus returns a Space press and release
   give exactly one more note-on and note-off.
2. **Given** Space held, **When** the keyboard is destroyed, **Then** the note-on is followed by exactly one note-off.
3. **Given** the same on the key audition strip (Space held, focus moved away), **Then** the audition is cancelled with the
   reason "focus_lost", the later release changes nothing and the next press auditions again.
4. **Planted**: a keyboard whose focus-loss stop is reverted (focus loss passed on without stopping) leaves the note
   sounding and fails scenario 1.

### Edge Cases

- Auto-repeated Space press/release pairs before the focus change are ignored (MG-416 behaviour, kept).
- Focus moving away while the window deactivates (another program in front): the strip's application-deactivation stop
  (MG-520) is out of scope here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Losing focus while Space holds a key audition MUST stop it with exactly one note-off.
- **FR-002**: The Space release that follows MUST send nothing.
- **FR-003**: The next Space press after focus returns MUST audition again (one note-on, one note-off on release).
- **FR-004**: Destroying the keyboard while Space holds a key MUST send exactly one note-off.
- **FR-005**: FR-001..FR-003 MUST also hold on the key audition strip.
- **FR-006**: A planted variant with the focus-loss stop reverted MUST fail the FR-001 oracle.

## Success Criteria *(mandatory)*

- **SC-001**: 0 stuck notes over the focus-change and destroy scenarios on both keyboards.
- **SC-002**: Event counts exact: on, off after the focus change; on, off after the next press.
- **SC-003**: The planted variant fails 1 of 1.

## Assumptions

- The AC's title ("classified by incidental privacy keyword") is the full review's category label; the concrete ask is
  the covered unit codex-wave-009:300 quoted above.
- Test-only addition unless a scenario fails; no stored format, menu item or shortcut changes.
