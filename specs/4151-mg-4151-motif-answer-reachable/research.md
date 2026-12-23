# Research: MG-4151
- Decision: one library entry `answerProposal` shared by the command and the panel. Rationale: the same refusals and report
  on both ways. Alternative: duplicate the checks in each caller (drift).
- Decision: the command stores like `studio part add` (candidate on a draft branch, proposal event). Rationale: listed by
  `studio proposals` and accepted there; no change to files of other agents.
- Decision: the panel holds the proposal in its proposal set like Add bass and drums. Rationale: the window's existing
  pending/accept/reject/undo path for scoped proposals.
- Decision: locks checked over the answer bars before placement: part lock, locked notes, notes-kind region locks covering
  the part, locked sections. Rationale: the placement would otherwise keep the locked notes and add the answer beside them.
