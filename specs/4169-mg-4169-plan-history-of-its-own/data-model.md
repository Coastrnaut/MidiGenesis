# Data model: MG-4169

No stored format changes.

- **Plan history** (read only): the records with subject = workspace id and kind `plan.revision` or `plan.decision`,
  oldest first. Other records of the same subject are skipped.
- **Error** `orch.plan.history_unreadable`: returned by list, load, save, reject, createAlternative and start when the
  history read fails; the message carries the store's code and message.
- **Memory store State** gains `subjectReadsFailForTest` (test hook, never persisted; the memory store is not durable).
