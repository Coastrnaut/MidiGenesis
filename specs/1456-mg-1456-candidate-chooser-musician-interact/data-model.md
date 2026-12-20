# Data model: MG-1456

- **ArchiveRow** (panel, from ArchiveEntry): place (1-based), revision, admitted (best | mmr), maxSimilarity, readable.
- **ApprovalInbox.recovered**: InboxItem (kind Patch) with session, task, taskKey, role, candidate (record hash),
  provider profile, model label, mock, base revision; `recovered = true`. Never also in `items`.
- **RecoveredPromotion**: branch name, branch id, head revision (= candidate version), candidate record hash.
- **StagedRegisterFix**: track name, old band (low, high or none), new band, finding message, branch name, revision of
  the compiled proposal, base revision (head at staging), lintClean (true).

State: a recovered candidate stays undecided after promotion; its task state does not change. A staged fix branch is
a normal draft branch (promote or discard through the existing branch actions).
