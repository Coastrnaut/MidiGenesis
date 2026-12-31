# Research: MG-4958, paid path

Read in the code of 6b36a4bd50; nothing was run for this.

## R1. How a tab learns the branch in front

- **Decision**: the shell gives the id from the document when the tab is built and on the document's `changed`, only while the
  tab's song is the open song (2221c1f037, `followBranch`).
- **Rationale**: a switch emits `changed`; a tab of an earlier song must never get an id of another song.
- **Alternatives considered**: a new signal for the switch: one more thing to keep right, no gain.

## R2. A text that was prepared before the switch

- **Decision**: it ends at the switch. The last check before the request leaves compares the branch as well as the version.
- **Rationale**: accepted acceptance of 2026-12-31 ("after a switch of branch the text prepared before is not sent"). The window
  shows another song than the text.
- **Alternatives considered**: sending it to its own branch (2221c1f037): needs new words beside Send to be honest.

## R3. A result while another branch is in front

- **Decision**: Apply is off, with the sentence of MG-5284 ("This answer was made for another branch of the song (X), so it can't
  be applied here. ..."). Back on X the result is shown again as before.
- **Changed later the same day**: a result that waits says W7 instead, because the tab offers no Show, Copy or Delete for it. The rule
  stays the same.
- **Rationale**: one rule for a fresh and a brought-back answer, and nobody changes a branch out of sight.
- **Alternatives considered**: applying to X at once (2221c1f037): needs two new sentences, and the change is not seen.

## R3a. A request on another branch while a result waits (closeout reading 39, M1)

- **Decision**: the tab lays the waiting answer aside with everything that belongs to it, in memory, and shows it again when its
  branch is in front. The answer on the screen then changes places with it.
- **Rationale**: the answer was paid. Before, Prepare let it go and recorded "declined", which nobody had said.
- **Alternatives considered**: a question before Prepare: it would make the person choose between two paid answers for no reason.
  Leaving the answer in place and refusing Prepare: the person could not work on the branch in front.

## R3b. When an answer with nothing to apply counts as seen (closeout reading, 12-31)

- **Decision**: once the tab shows it, not when it arrives. A decline or a plain answer that is laid aside at once keeps its unused file.
- **Rationale**: it was paid, and nobody has read it. Marked at the arrival, it was not offered again after a restart.
- **Alternatives considered**: showing it over the waiting answer of the branch in front: the person would have to switch away and
  back to reach the answer of the branch they see.

## R4. A stored answer after a restart

- **Decision**: MG-5284 compares the answer's branch with the tab's branch already. With the right branch in the tab its rule is
  right too. An answer that was refused only for its branch is looked at again when a switch brings that branch in front.
- **Rationale**: the opening restores the branch last shown (MG-1643), so the usual case needs no switch at all.

## R5. The list of kept candidates

- **Decision**: it follows as well, without the texts of the earlier branch.
- **Rationale**: the AI verbs tab says "Undo is in the candidate list" after Apply. On another branch that would be false.

## R6. The plan editor

- **Decision**: the field follows until the person edits it (the field's own "modified" mark).
- **Rationale**: the field is visible and may name any branch on purpose.
- **Alternatives considered**: a fixed label: it would take away a choice the person has today.
