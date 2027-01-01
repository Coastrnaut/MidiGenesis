# Research: MG-5379

## R1 Which changes the promotion takes
- Decision: list the changes since the last version that candidate and branch share (`previewWholeDraft`).
- Rationale: the promotion merges from that version. A draft of an agent loop has a version for each step; the first parent shows only the last step.
- Alternatives: the first parent as `midigenesis_ws promote` uses it; rejected for the window, it would hide changes that are taken.
- A candidate that the branch already holds has no such difference; its first parent is used.

## R2 Which conflicts are listed
- Decision: those of the promotion's own preparation (`stagePromotion`).
- Rationale: a second rule could list a conflict that doesn't stop the promotion, or miss one that does.

## R3 The branch moves while the person reads
- Decision: the list keeps the version of the branch it was made for; a preparation on another version means a new list.
- Rationale: the commit itself refuses an old version already; this makes the person see the new state before the choice.
- Alternatives: refresh by a timer; rejected, the text would change under the reader.

## R4 A list with OK or two buttons
- Decision: two buttons and Cancel as the default.
- Rationale: Enter must choose nothing (AC-4); with OK it would take the way that happens to be selected.
