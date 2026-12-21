# Data model: MG-3813

Nothing is stored. Derived values:

| Value | Fields | Rule |
|---|---|---|
| StorageConsumer | kind (stored name), text (musician words), bytes, count | one per kind in the report; bytes descending, then kind name; sums to `totalBytes` |
| VersionGrowth (existing) | sequence, revision, addedBytes | `largestVersions(report, n)`: addedBytes > 0, descending, then newer first, at most n |

Kind names: score "Notes and tracks", plan "Song plans", constraints "Musical constraints", locks "Locks", envelope
"Version records", patch "Proposed changes", candidate "Assistant candidate records", brief "Briefs", diagnostic
"Check results", response "Assistant answers", draft "Unsaved drafts"; any other kind "Other content".
