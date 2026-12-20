# Data model: MG-1397

No stored data. Panel state added: `checkedText_` (the editor text the shown diagnostics were computed from).
Apply fix is enabled iff: a row is selected, its diagnostic has a fix, every edit of that fix is a text edit, and the editor
text equals `checkedText_`.
