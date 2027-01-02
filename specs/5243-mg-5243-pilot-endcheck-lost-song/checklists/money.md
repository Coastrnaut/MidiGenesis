# Money Checklist: The end check finds a lost song behind the pilot

**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

- [ ] CHK001 Is it defined when a song counts as started, also after a start that was taken back? [Clarity, Clarifications]
- [ ] CHK002 Is the case without an event log covered? [Coverage, Edge Cases]
- [ ] CHK003 Does a song that never started keep its old result? [Consistency, FR-003]
- [ ] CHK004 Is it said in which count the lost song appears, and in which it doesn't? [Clarity, FR-002]
- [ ] CHK005 Are the forms of loss listed one by one, so that "gone" has one meaning? [Clarity, US1 scenario 1, SC-001]
- [ ] CHK006 Is a song that was started several times dealt with? [Edge Case, Clarifications]
- [ ] CHK007 Is it required that the handbook names the finding, and is the owner's yes for the sentence named? [Completeness, FR-005, plan Project Structure]
- [ ] CHK008 Is the border to released batches and to the pilot's own songs drawn? [Coverage, Edge Cases, Assumptions]
- [ ] CHK009 Is the assumption that the log is written before the send tied to a feature that proves it? [Assumption]

## Notes

- A tick means that the reader finds the requirement well written. It doesn't mean that the code is done.
- `/speckit-implement` reads these boxes and doesn't change them.
