# Data model: MG-4350

No stored format changes. Read only:

- **Branch** (`ws::BranchRecord`): id, name, kind, archived. Archived branches are skipped.
- **Shown branch** (view preference, scope `studio.window`, key `shownBranch`, value: a branch id, at most 4096 bytes):
  written by `StudioDocument::switchBranch` only, never for a read-only song. At open: the branch with that id when it
  exists and is not archived, else main. Checkpoints are not read for this (they have writers outside the window).
- **Recovery scan** (`ws::RecoveryScan`, MG-346): read on the branch opened; `needsAttention()` decides whether the
  question is asked.

State per open: question on (window) -> scan -> asked (needsAttention) -> Recover | Open read-only (also Escape, close) |
Export (file written, then read-only) -> attached -> `workspaceAttached()` -> after-open steps.
