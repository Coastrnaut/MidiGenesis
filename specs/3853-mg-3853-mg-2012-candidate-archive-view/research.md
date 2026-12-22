# Research: candidate archive view (MG-3853)

## R1 Where the view lives
- Decision: the candidate browser panel (MG-497), a new section below the MG-1456 report archive.
- Rationale: the browser already lists the candidates the archive chooses from; the person filters first, then chooses.
- Alternatives: a new tab of the compare dock (another place to keep in step with filters); the MG-1456 table (it shows
  autonomous run reports, a different source; reusing it would change its test).

## R2 How "open as draft" reaches the studio
- Decision: the panel emits `draftOpenRequested(branch)`; the compare dock forwards it; the studio shell connects it to
  `MainWindow::switchBranchInteractive(branch)`, which switches the document and keeps work on other branches with them.
  A refused switch shows its code in the window's status bar.
- Rationale: the existing branch switch is the one route that changes the active branch (MG-382); no new write path.
- Alternatives: switching the document from the panel (the panel has no document); opening the candidate in the A/B tab
  (that compares, it does not open the draft).
- Note: the switch does not ask a question; the spec's Clarification about unsaved changes is worded to match.

## R3 The not_draft fixture
- Decision: `storeNotDraftRecord` copies a stored record, sets `candidateBranch` to "main" and a new task id, and writes
  the patch blob, record blob and `candidate.stored` event in one write transaction, as the store does.
- Rationale: product code never stores such a record; the library still reads it (loadCandidate verifies the patch and
  the candidate version, which stay the original's), and its branch kind is Main, so it is left out with not_draft.

## R4 What "highest similarity" means
- Decision: for a member, the largest value of its row of `similarity` excluding itself; "none (only member)" for one.
  For a left-out similar row, the library's `similarity` and the place of `like`.

## R5 Refusals
- Decision: a refused choice shows the library's code (`archive.options`, `cand.integrity`, `cand.record`, ws.*) and
  keeps the table; `openArchiveMember` refuses with `archive.moved` when the branch head moved and with `archive.member`
  for a record that is not a member of the shown archive.
