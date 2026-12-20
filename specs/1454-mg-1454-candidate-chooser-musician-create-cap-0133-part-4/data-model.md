# Data model: MG-1454

- **ReplacementPreview**: kind (offered | refused), original (record hash), replacement (record hash, offered only),
  checkedRevision (the head it was checked against), reasons (kind and detail, refused only), recorded (bool).
- **InboxItem** (added): replacedBy (record hash or ""), replaces (record hash or "").
- Lifecycle: stale candidate -> offered (replacement waits; original stays stale, replaced by) | refused (original stays
  stale; conflict record). A second request on the same version returns the recorded outcome.
