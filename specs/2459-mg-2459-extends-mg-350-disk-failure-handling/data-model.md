# Data model: MG-2459

No stored data changes. In-memory values used:

- **DiskFault** (existing): kind, code, message, action. message and action never hold a path.
- **Person fault text** (new, derived): `personFaultText(Error)` = the raw message when `containsRawPath` is false and
  it is not empty, else the classifier's plain message.
- **HeaderView.saveState / drafts** (existing): text, tooltip, accessibleName; none holds a path.
- **RecoveryScan** (existing): condition, reasons, head, checkpoint (with draft).
- **Unresolved change**: checkpoint draft present, differs from the head; scan condition not clean.
