# Feature Specification: Studio words with glossary tooltips (MG-1707)

**Feature Branch**: `feat/g-studio-window-3`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1707 AC-1 (CAP-0253): studio terms are listed with the glossary wording, and a label's tooltip shows the
glossary definition. Test `backlog.cap_0253.ac01_tooltips_match_glossary` [fail: a tooltip differs from the glossary].

## Already met (evidence)

The project glossary in docs/README.md defines project and engineering words (gate, slot, ledger, MGL ...), not the
words on the studio's own labels. The studio's main labels have tooltips (page tabs: "Create page (Ctrl+1)"; level
button: "Show the professional panels ...") that name a shortcut but never say what the word means, and the user guide
has no list of studio words. Nothing is met yet.

## Clarifications

### Session 2026-12-20

- Q: Is "Simple" a glossary word? → A: Yes, it is listed in the guide (it names the level the Professional button leaves), but it has no label of its own, so only the guide entry is checked for it (lead default, reversible).
- Q: How is the guide entry written so it can be compared word for word? → A: One bullet per word in the "Studio words" section: `- **<word>**: <definition>`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The word on a label means what the guide says (Priority: P1)

A musician new to the studio sees the labels Create, Edit, Arrange, Review, Studio, Panels and Professional. Hovering a
label tells them what it means, in the same words as the user guide's list of studio words.

**Independent Test**: open the studio window offscreen; for every studio word, compare the label's tooltip with the
glossary definition and the guide's entry with the glossary wording.

**Acceptance Scenarios**:

1. **Given** the user guide, **When** the person opens its "Studio words" section, **Then** every studio word is listed
   once with its one-sentence definition, word for word as the studio's glossary.
2. **Given** the studio window, **When** the person hovers a labelled tab or button whose text is a studio word,
   **Then** the tooltip begins with that word's glossary definition; any shortcut hint follows it.
3. **Given** a definition that is changed in the glossary but not in the guide (or a tooltip that is reworded), **When**
   the check runs, **Then** it fails and names the word.

### Edge Cases

- A label shown twice (for example a page tab and its page heading): only the label that carries a tooltip is checked;
  each such label starts with the definition.
- A word with no label in the current level (the Professional button in either level): the button exists in both
  levels, so it is always checked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST have one glossary of studio words, each with a single-sentence plain definition.
- **FR-002**: The glossary MUST cover the words of the studio's main labels: the page tabs Create, Edit, Arrange and
  Review, the top tabs Studio and Panels, and the Professional level button, plus the level word Simple.
- **FR-003**: The user guide MUST list every glossary word once in a "Studio words" section, as `- **<word>**: <definition>`, with the definition word
  for word.
- **FR-004**: Each of those labels' tooltip MUST begin with the word's glossary definition; an existing shortcut hint
  MUST be kept after it.
- **FR-005**: The guide list and the tooltips MUST NOT carry a word that the glossary does not hold.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the glossary words appear in the guide with identical wording (0 differences).
- **SC-002**: 100% of the covered labels' tooltips begin with the glossary definition (0 differences).
- **SC-003**: `backlog.cap_0253.ac01_tooltips_match_glossary` passes offline.

## Key Entities

- **Studio word**: term (the label text) and definition (one sentence ending with a full stop).

## Assumptions

- The user guide is docs/guides/quickstart.md (the guide the studio's help points to); the section is added there,
  within the 40 tracked docs files limit.
- Shortcut hints keep their existing form ("Ctrl+1" etc.) so existing tests of the hints still hold.
- The words of other panels are out of scope; the glossary can grow later by adding entries.
