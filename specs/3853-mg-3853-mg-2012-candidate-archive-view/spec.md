# Feature Specification: See the diverse candidate archive in the studio and open each member as a draft

**Feature Branch**: `feat/g-splits-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3853 (MG-2012 part 2): "A studio view of the diverse candidate archive: the chosen members, their similarity,
and opening each as its own draft; a fixture for the not_draft reason." Acceptance AC-1: the view lists the members with
their similarity and opens each as a draft; the not_draft reason has a fixture and is shown; keyboard route and
accessible name.

## Clarifications

### Session 2026-12-21

- Q: Which candidates does "Choose unlike candidates" choose from? → A: The rows the browser shows after its filters, in
  the shown order (newest filters win); the status names how many were read.
- Q: What range and step does the similarity limit have? → A: 0.00 to 1.00 in steps of 0.05, two decimals, default
  0.80; a pair at or above the limit is too alike (the library's rule).
- Q: What does the Candidate column show? → A: The task's plan key and the first 12 characters of the record hash; the
  row's accessible text has the whole hash, branch and version.
- Q: What happens to the person's current work when a member is opened? → A: The studio's existing branch switch keeps
  work prepared for other branches with them; a refused switch shows its code in the window's status line and the
  studio stays where it was.
- Q: Which keys are used? → A: "Choose unl&ike candidates" (Alt+I), "Similarit&y limit:" (Alt+Y, the spin box) and
  "Open as draft (Alt+W)" (a panel shortcut, like the browser's Alt+D and Alt+L); the table is reached with Tab after the
  spin box. The menu letters F, E, G, T, N, V and H are avoided.

## User Scenarios & Testing *(mandatory)*

MG-2012 chooses, from a list of stored candidates, the ones that are pairwise unlike each other (note-line similarity
below a limit, 0.8 by default) and checks that each opens on its own draft branch with its record's content. A candidate
whose branch is not a draft, or whose branch no longer holds the record's content, is left out with a reason. Today the
musician cannot see this choice in the studio.

### User Story 1 - See which candidates are really different (Priority: P1)

The musician opens the candidate browser, which lists many stored candidates for a task, and chooses "unlike
candidates". The browser lists the kept members in order with how alike each is to its closest other member, and every
left-out candidate with the reason.

**Why this priority**: it is the view the acceptance asks for; comparing real alternatives saves listening time.

**Independent Test**: six stored candidates with two near copies; the view keeps four, shows each kept member's highest
similarity to another member and names, for each near copy, the place of the member it is too like.

**Acceptance Scenarios**:

1. **Given** the browser showing stored candidates, **When** the musician chooses unlike candidates, **Then** a table
   lists each kept member with its place, candidate, draft branch and highest similarity to another member (three
   decimals, "none" for a single member), in the order shown.
2. **Given** near copies among them, **When** the archive is chosen, **Then** each left-out copy is listed as "left out:
   too like place N (similarity S)" with the code `similar`.
3. **Given** a stored candidate whose branch is the main branch (the not_draft fixture), **When** the archive is chosen,
   **Then** it is listed as "left out: not a draft branch" with the code `not_draft`; a candidate whose branch moved is
   listed with `content`.
4. **Given** a similarity limit set to 1.0, **When** the archive is chosen again, **Then** only exact copies are left out.

---

### User Story 2 - Open a member as its own draft (Priority: P1)

The musician selects a kept member and opens it; the studio switches to that member's own draft branch.

**Why this priority**: the acceptance requires that each member opens as a draft.

**Independent Test**: for each kept member, "Open as draft" names its branch and version and asks the host to open that
branch; the workspace's stored data is unchanged.

**Acceptance Scenarios**:

1. **Given** a kept member, **When** the musician opens it, **Then** the view checks that the member's draft branch still
   holds the record's version and asks the studio to open that branch; the status names the branch and version.
2. **Given** a member whose branch moved after the archive was chosen, **When** it is opened, **Then** it is refused with
   the reason and the code `archive.moved`, and nothing is opened.
3. **Given** a left-out row selected, **When** the musician tries to open it, **Then** the action is disabled and says why.
4. **Given** any choice and opening, **Then** nothing is written to the workspace (the event count is unchanged).

---

### User Story 3 - Keyboard and assistive technology (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the browser, **When** the musician uses the keyboard only, **Then** "Choose unlike candidates" (Alt+I),
   the similarity limit (label mnemonic Y), the table and "Open as draft" (Alt+W) are reachable and work, with no clash
   with the browser's existing mnemonics and shortcuts (K, B, C, P, A, T, O, R, Alt+D, Alt+L), the window's menus (F, E,
   G, T, N, V, H) or the taken Alt+V and Alt+U.
2. Each new control has an accessible name and description; each row's accessible text states the whole row in words
   (never colour alone).

### Edge Cases

- No candidate shown: the action is disabled and says there is nothing to choose from.
- One candidate: it is kept; its similarity reads "none (only member)".
- A record that cannot be read: the choice is refused with its code (for example `cand.integrity`) and the table stays
  as it was.
- The filters change after a choice: the table states which list it was chosen from and is cleared on the next choice.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The candidate browser MUST offer "Choose unlike candidates" over the candidates it shows after its
  filters, in the shown order, with a similarity limit from 0.00 to 1.00 in steps of 0.05 (default 0.80; a pair at or
  above the limit is too alike).
- **FR-002**: The view MUST list each kept member with place, candidate (task key and the first 12 characters of the
  record hash), draft branch, and its highest similarity to any other member (three decimals).
- **FR-003**: The view MUST list each left-out candidate with its reason in words and its code: `similar` (naming the
  kept member's place and the similarity), `not_draft`, `content`.
- **FR-004**: "Open as draft" MUST check that the member's draft branch still holds the record's version and content,
  then ask the studio to open that branch; otherwise refuse with the reason; it writes nothing.
- **FR-005**: The studio MUST open the branch through its existing branch switch, which keeps work prepared for other
  branches with them; a refused switch shows its code and the studio stays on its branch.
- **FR-006**: A not_draft fixture MUST exist for tests: a stored candidate record whose branch is the main branch.
- **FR-007**: The new controls MUST have a keyboard route, accessible names and descriptions, and mnemonics or
  shortcuts that clash with none of the browser's.
- **FR-008**: Choosing and opening MUST NOT write to the workspace or contact any provider.
- **FR-009**: A refused choice (an unreadable record, a bad limit) MUST show its code and leave the table unchanged.

### Key Entities

- **Archive row**: place (members only), candidate record, branch, version, highest similarity; or the left-out reason,
  code, the member it is like and the similarity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the six-candidate fixture plus the not_draft fixture, the view keeps 4 and leaves out 3 (2 similar,
  1 not_draft), the same as the library.
- **SC-002**: Every kept member opens on its own draft branch with the record's version (4 of 4); the stored data is
  unchanged.
- **SC-003**: All new controls are reached and used with the keyboard alone and have non-empty accessible names.
- **SC-004**: A planted fault (the view shows a left-out candidate as kept) fails the test.

## Assumptions

- The library choice (MG-2012) is fixed; this feature adds the studio view and a test fixture only.
- The browser's existing autonomous-run archive table (MG-1456) stays as it is; the new table is separate.
- Offline and read only; the core stays Qt-free; no command-line or agent route is in scope.
