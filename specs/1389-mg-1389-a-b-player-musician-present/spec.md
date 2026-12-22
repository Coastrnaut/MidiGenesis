# Feature Specification: MG-1389 A/B player, musician: present

**Feature Branch**: `feat/r7-g110-studio-window` (spec folder `1389-mg-1389-a-b-player-musician-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1389 A/B player, musician: present (CAP-0099; nearest MG-749, MG-284, MG-629, MG-640,
MG-625). AC-1: show judge order disagreement tie: disagreeing orders read tie with disagreement shown. Test
backlog.cap_0099.ac01_show_judge_order_disagreement_tie [fail: planted: compare screen where the disagreement-tie step is
skipped]. AC-2: show raw aligned render comparison: raw and aligned renders labelled; changed settings listed. Test
backlog.cap_0099.ac02_show_raw_aligned_render_comparison [fail: planted: A/B player where that step is skipped]."

**Dependency and data ownership**: Builds on the passed MG-500/501/1073/1381/1382 (the A/B player in the Compare dock)
and MG-631 (the two-order pairwise judge: each pair is read with A shown first and with B shown first). The ledger
notes record that the judge flip rule (MG-631, command line) and the list of replaced settings (MG-500) already exist on
main. This feature is the residual: the A/B player itself says it in words. No open predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Do the judge's picks name the shown labels or the true sides? → A: The true sides (A = original, B = candidate);
  the shown labels are anonymous and stay hidden, so the line never confuses "shown first" with "picked first".
- Q: Which host hands the A/B player its judge decision in this feature? → A: The panel takes a decision through a
  setter together with the loaded pair's id; the panel itself clears it whenever another pair is loaded. Feeding recorded decisions from a file is not in
  scope (no new storage); tests hand the decision directly.
- Q: Where does the comparison text go? → A: The labels are the first two lines of the existing "settings replaced"
  text area, so its accessible name and Tab order stay; the judge line is a new read-only label below the state line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A disagreeing judge reads as a tie in the A/B player (Priority: P1)

A musician compares the original (A) with a candidate (B) in the A/B player. The pair has a recorded two-order judge
decision. When the judge picked differently depending on which side it was shown first, the player says "tie" and shows
what each order picked, so the musician never reads a position-biased pick as a win.

**Why this priority**: AC-1. A pick that flips with the order is not evidence; hiding the flip misleads the musician.

**Independent Test**: backlog.cap_0099.ac01_show_judge_order_disagreement_tie with a planted variant that skips the
disagreement step and must be caught.

**Acceptance Scenarios**:

1. **Given** a decision whose A-first order picked A and whose B-first order picked B, **When** it is shown in the A/B
   player, **Then** the judge line reads "Judge: tie" and names both orders and their picks ("A shown first: picked A;
   B shown first: picked B") and says the orders disagree.
2. **Given** a decision where both orders picked B, **When** it is shown, **Then** the line reads "Judge: B (the
   candidate)" and says both orders agree.
3. **Given** no judge decision for the pair, **When** the player is shown, **Then** the line says no judge reading is
   loaded (never an invented verdict).
4. **Given** a decision with an invalid reply in one order, **When** it is shown, **Then** the line reads "Judge: no
   verdict" and names the order whose reply was invalid.

---

### User Story 2 - Raw and aligned renders are labelled (Priority: P1)

The musician hears A and B. The player labels A as the raw render (the original with its own instruments, volumes and
mix) and B as the aligned render (the candidate with the original's settings), states how many settings were changed,
and lists each changed setting and each track only in B.

**Why this priority**: AC-2. A musician must know what was changed before trusting that only the notes differ.

**Independent Test**: backlog.cap_0099.ac02_show_raw_aligned_render_comparison with a planted variant that skips the
labels and must be caught.

**Acceptance Scenarios**:

1. **Given** a pair where B's bass program differs from A's, **When** the pair is loaded, **Then** the comparison text
   starts with "A (original): raw render, its own settings" and "B (candidate): aligned render, 1 setting changed to A's"
   and lists "Bass: program 33 -> 32 (A's)".
2. **Given** a pair with no differing setting, **When** it is loaded, **Then** B reads "aligned render, no setting
   changed" and the list is empty.
3. **Given** a track that only B has, **When** it is loaded, **Then** it is listed as played with its own settings.

### Edge Cases

- No pair loaded: the comparison text is empty and the judge line says nothing is loaded.
- An escalate-policy decision whose orders disagree reads "Judge: tie (sent for a further reading)", never a winner.
- A decision for another pair id than the loaded pair is not shown (the line says the reading belongs to another pair).
- The player never asks a judge: it shows only the decision its host hands it (recorded or mock).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The A/B player MUST show a judge line for the decision its host gives: winner A, winner B, tie, or no
  verdict, in words.
- **FR-002**: When the two orders gave different valid picks, the line MUST read tie and MUST name each order and its
  pick and say that the orders disagree.
- **FR-003**: When both orders agree, the line MUST name the winner and say that both orders agree.
- **FR-004**: With no decision, or a decision whose pair id differs from the loaded pair's id given by the host, the line MUST say so and show no verdict.
- **FR-005**: The comparison text MUST label A as the raw render and B as the aligned render with the count of settings
  changed to A's, followed by every changed setting and every track only in B.
- **FR-006**: All state MUST be in words (no colour-only cue); the new text areas are read-only, reachable by Tab and
  have accessible names. No new button, menu item or shortcut is added, so no Alt letter and no keyboard.md row is
  needed.
- **FR-007**: The wording MUST come from shared text rules usable outside the window (no window toolkit), so the
  command line and tests read the same words.
- **FR-008**: The player MUST make no provider call; the decision comes only from its host.

### Key Entities

- **Judge decision**: the two-order reading of one pair (pair id, outcome, each order's pick, flipped/consistent flags).
- **A/B pair**: the two render copies, the list of B's settings replaced by A's, the tracks only in B.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 decision kinds (disagree, agree, invalid, none) read as stated in User Story 1.
- **SC-002**: A player that skips the disagreement step (planted) is caught: the disagreeing decision then reads as a
  winner and the test fails it.
- **SC-003**: 3 of 3 pair kinds (changed setting, no change, track only in B) read as stated in User Story 2.
- **SC-004**: A player that skips the raw/aligned labels (planted) is caught.

## Assumptions

- The judge decision is the existing MG-631 record; this feature adds no judge, no provider and no stored data.
- The host that feeds the decision is the Compare dock or a test; until a host has a recorded decision the line says
  none is loaded.
- Existing goldens are unchanged; the A/B panel's existing texts are kept and only extended.
