# Contract: the same song after a normal close and after process death (MG-2462)

AC-1 (folded review list) is withdrawn; no product interface changes.

| Test | Slots of `mg_qt_tests test_workspace_persistence_equivalence` | Planted case |
|------|------|------|
| backlog.r8_189.ac02 | closedAndKilledAreEqual, comparisonNoticesDifferences | one ending only; a waiting proposal gone |
| backlog.r8_189.ac03 | notesReadBackFromTheFile, readerNoticesOneChangedNote | one pitch changed under the same head id |

Compared: head sequence and content hash, note rows, undo and redo depth, queues by role, scope and status. Not compared: ids, times, session status
wording, events.
