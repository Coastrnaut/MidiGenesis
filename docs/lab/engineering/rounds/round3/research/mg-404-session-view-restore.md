# Research notes: MG-404 Session view restore

Sources: S764, S765 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S764 SQLite UPSERT (2 Description; 3 Limitations; 4 History) | INSERT ... ON CONFLICT(target) DO UPDATE SET col = excluded.col replaces the row on a uniqueness conflict; uniqueness constraints only; a violation aborts the statement | One upsert on the view_preferences primary key keeps view saving idempotent and away from the song history | DELETE + INSERT; a view revision in the history | `core.shell_view_session`, `test_session_view_restore` |
| S765 Microsoft, Store and retrieve settings and other app data (introduction; Settings; Versioning) | Runtime state and preferences are app data, distinct from the user's documents; version the format | The view is a versioned view preference, never part of a revision or an export of the music; damaged or newer views are ignored | View stored inside the song (changes the revision on every scroll) | `core.shell_view_session` (version, damaged texts, no revision) |

Design notes (project decisions):

- Scope per branch (`branch:<id>`), key `shell.view`, in the workspace's existing `view_preferences` table (MG-319);
  the value is canonical JSON of at most 4096 bytes. Saving writes that row only: no revision, event or decision.
- The song's own view wins over the per-user last workspace and level at open.
- .mgproj files: per-user settings keyed by the first 16 hex digits of a SHA-256 of the absolute path, so neither the
  key nor the value holds the path. Untitled songs keep no view.
- Restore never invents tracks and never hides every track; a read-only window restores but never writes.

## Limits

- Switching branches inside the studio is not part of this feature (the studio opens the main branch); per-branch
  scopes are exercised at the service level.
- A restored scroll is clamped to the roll's bounds when the window has another size.
