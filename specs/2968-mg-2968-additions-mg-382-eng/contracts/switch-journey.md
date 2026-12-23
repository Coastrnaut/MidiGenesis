# Contract: `workspace.switch_journey`

Program `mg_qt_tests mg2968_switch_journey` (no arguments; a temporary folder). Exit 0 and the last line
`mg2968_switch_journey: OK <n> switches, <m> sessions, planted writing switch caught` only when every step holds;
otherwise `CHECK failed: ...` on the error stream and exit 1 before that line.

| Step | Requirement | Holds when |
|------|-------------|------------|
| S1 | FR-001 | Counts equal before and after 4 switches, in session 2 and session 3; a switch to the branch already shown and a refused switch to an unknown branch (ws.switch.unknown) write nothing (archived: MG-382's check) |
| S2 | FR-002 | each branch's undo/redo targets and depths equal before closing and after reopening |
| S3 | FR-003 | undo on the alternative after reopening: alternative shows its previous content; main head and undo unchanged; an undo on the promoted alternative (no previous step) is refused and writes nothing |
| S4 | FR-004 | conflictRows of the staged merge equal (key, title, values, options) before and after a switch away and back; Counts unchanged |
| S5 | FR-005 | restore on the alternative: max sequence + 1, the alternative head's envelope hash = target's, main head unchanged |
| S6 | FR-006 | after reopening, history search (decision restore, branch = alternative) returns the restore version |
| S7 | FR-007 | promoteCandidate adds one branch with head = candidate and one decision; other heads unchanged; stagePromotion writes nothing |
| S8 | FR-008 | previewCleanup of the eligible candidates writes nothing and names no version contained in a person's branch |
| S9 | SC-005 | the planted writing switch on a separate workspace file changes Counts (the real switch there does not) |
