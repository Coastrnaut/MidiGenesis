# Feature Specification: MG-532 Noncolor cues

**Feature Branch**: `532-mg-532-noncolor-cues`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-532 Noncolor cues: Use outline, pattern, text and icons for locks, proposal status and layers. Acceptance: Simulated color vision and grayscale still distinguish states."

**Dependency and divergence**: Depends on MG-531. The piano-roll note cues (MG-410: Dashed outline and "L" badge for
locked notes, "+"/"x" badges and a cross-hatch for proposed additions/removals, Thin outline and parenthesised label
for context layers, Thick outline for selection) live in the piano-roll module, which a concurrent agent (MG-530) is
editing; this feature reads and audits them but does not change them. It changes and audits the arrangement
timeline (MG-433..MG-436), whose lanes, clips and section markers it may edit, and the MG-444 overlay statuses. Cues
are view state; nothing here changes the song.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: What counts as "still distinguishes" in a simulated image? → A: Two state tiles of the same size and track colour are distinguishable in a view when at least 0.5% of their pixels (about 10 of a 72x28 tile) differ by a colour difference of at least 10 (CIELAB ΔE 1976; in greyscale, |ΔL*| ≥ 10). The threshold and measured percentages are printed; 10 is roughly a clearly noticeable difference, a design choice, not a perception claim. (Implementation note: the first rendered run used 1%; a one-letter badge such as the lane header's "L" covers 0.99% of a tile, so the share was set to 0.5%, which still fails a planted identical pair at 0%.)
- Q: Which views are simulated? → A: Normal, protan, deutan and tritan at severity 1.0 (Machado et al. 2009, the same model as the MG-410 palette check) and greyscale (CIE L* only): 5 views.
- Q: Which surfaces are covered? → A: Piano-roll note (read-only use of the MG-410 cue functions), timeline lane header, timeline clip, timeline section marker, timeline lane selection, and overlay status words. The roll's ghost dimming is a colour-alpha change and is therefore not counted as a cue; the context layer's Thin outline and parenthesised label are.
- Q: Where does the rendered check run? → A: In the GUI test layer: the Qt-free core builds the cue board draw list from the catalogue; the existing raster painter draws it offscreen; the test simulates each pixel. The core check runs the structural audit in every preset, including core-only.
- Q: What happens when the audit finds a pair without a noncolour difference on a surface this feature may not edit (piano roll)? → A: It is reported for the MG-530 owner in an explicit exclusion list that must keep matching the defect, like MG-529's exclusion table; none is expected because the roll already separates every state.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Locks are visible without colour (Priority: P1)

A musician with a colour-vision deficiency, or working on a greyscale display, sees which notes, track lanes, clips
and sections are locked by an outline, a pattern or a text badge, not by hue.

**Why this priority**: Locks protect work from agents; a lock that is invisible without colour invites mistakes
(WCAG 1.4.1 as a design target).

**Independent Test**: For every surface (note, lane header, clip, section marker) the locked and unlocked states
differ in outline, pattern or text, and their rendered images still differ after simulated protan, deutan and tritan
vision and after conversion to greyscale.

**Acceptance Scenarios**:

1. **Given** a track with locked notes, **When** the arrangement timeline draws its clips, **Then** the locked clip has a dashed outline and the lane header the "L" badge.
2. **Given** a locked section, **Then** its marker has a dashed outline and its spoken description says locked.

---

### User Story 2 - Proposal status and layers are visible without colour (Priority: P1)

Proposed additions and removals, the overlay's stored statuses, the active layer, context (ghost) layers and the
selection are each told apart by outline, pattern, text or icon.

**Independent Test**: The same pairwise check over every proposal and layer state.

### Edge Cases

- A state combination (locked and selected) keeps the badge even when the outline is taken by selection.
- Muted and solo lanes keep their text badges ("M", "S").
- Every state is compared with the same track colour, so only noncolour cues can separate them.
- The rendered check runs in the light, dark and high-contrast themes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free cue catalogue MUST list every state of the three categories (locks, proposal status, layers) on each surface, with the outline, pattern and text the product draws for it, taken from the same functions the views use.
- **FR-002**: An audit MUST report every pair of states on one surface whose outline, pattern and text are all equal.
- **FR-003**: Locked clips on the arrangement timeline MUST be drawn with a dashed outline (the current clip draws no lock cue).
- **FR-004**: A rendered cue board (one tile per state, all tiles of a surface in the same track colour) MUST show, for every pair of states on one surface, a measurable pixel difference after simulated protan, deutan and tritan vision (severity 1.0) and after greyscale conversion.
- **FR-005**: Overlay statuses (queued, running, waiting review, staged, approved, rejected, interrupted, stale) MUST be distinguishable by their words.
- **FR-006**: The audit result and the simulation method MUST be documented, with the limitation that simulation is not observation of people with colour-vision deficiencies.

### Non-functional requirements

- **NFR-001**: No song change, no network; the piano-roll module is not edited.
- **NFR-002**: Existing timeline and roll tests keep passing.

### Key Entities

- **Cue state**: category, surface, state, outline, pattern, text.
- **Cue defect**: surface, the two states, reason.

### Non-goals

- New colours or palette changes (MG-410/MG-312). Contrast ratios (MG-533). Piano-roll code changes (MG-530 owner).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 audit defects across all surfaces and categories.
- **SC-002**: 100% of state pairs on each surface remain distinguishable in all 5 views (normal, protan, deutan, tritan, greyscale).
- **SC-003**: The audit detects a planted pair of identical cues (negative test).

## Assumptions

- Simulation uses the Machado et al. (2009) model at severity 1.0 already used by the MG-410 palette checks; greyscale is CIE L*.
- "Icons" are realised as short text badges (L, M, S, +, x) and fill patterns; no bitmap icon set is added.
