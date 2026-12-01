# Contract: command palette (MG-401)

Ranking (case-insensitive; query trimmed; empty query lists everything in menu order, available first):

| Match | Score |
|---|---|
| label equals query | 1000 |
| label starts with query | 800 |
| a label word starts with query | 600 |
| an alias equals query | 550 |
| an alias starts with query (or query starts with an alias word) | 500 |
| a menu path word starts with query | 400 |
| query letters appear in order in the label | 100 + (99 - min(99, span - query length)) |

Available matches come before unavailable ones; then score descending; then menu order. Running: available -> the
command runs once (QAction::trigger, or dispatcher with source search); unavailable -> nothing runs, status shows
"<label> is unavailable: <reason>"; unknown id -> nothing runs.

Keys: Ctrl+K opens (actionCommandPalette, Tools > Command palette..., access key Alt+T, P); Escape closes and restores
focus; Up/Down/PageUp/PageDown move; Home/End move when the query is empty (Ctrl+Home/Ctrl+End always); Enter
runs the selected entry.
