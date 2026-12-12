# Data model: cleanup lane D

- **Stale-reference row** (`stale-refs.tsv`): `file`, `line`, `kind` (path or commit), `token`, `class` (living
  fixed, living noted, record kept, false positive), `action` (new path, dated note, none, ask id).
- **Commit-id check** (`commit-ids.md`): file, tokens, commits reachable from main, other objects, unresolved.
- **Script row** (`python-readability.md`): script, lines, regex calls (line, kind, disposition), long or branchy
  functions, action, equivalence result.
- **Experiments finding** (`experiments-readability.tsv`): `file`, `lines`, `regex_calls` (line list),
  `long_functions` (name:start-end), `branchy_functions` (name:decisions), `proposed_change`, `equivalence_test`.
- **Move row** (`history-move-list.tsv`): `path`, `doc_readers`, `eng_doc_readers`, `code_readers`, `spec_readers`,
  `ledger_readers`, `manifest_readers`, `verdict`, `proposed_path`. A row moves only with verdict "can move".
- **Offline folder row** (`offline-song-index.md`): folder, `.mid` count, index present, readers (main repo, results
  repo), proposed index path.
- **Engineering ask** (`engineering-asks.md`): id (LD-n), file:line, change, acceptance, item.
