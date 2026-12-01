# Data model: MG-444 Agent overlay

No schema change; read model only (types in contracts/agent-overlay.md).

- Items, in order: session proposals (record order), agent candidates not referenced by a proposal (branch order), session tasks (record order); plus an "unreadable session" item when the record cannot be parsed.
- Proposal: id, role, status, summary, branch and revision from the record; stale when its stored base token differs from the head token; "stored candidate not found" when its revision is not a current agent candidate head; "no stored candidate" when none was saved.
- Candidate: id = branch name, role = author without "agent:", status "candidate", stale when the token of its first parent version differs from the head token.
- Cell key: (track, section). track = index of the base track with the same stable id; -1 harmony (chords/key); -2 notes on tracks the base lacks. section = index of the base section containing the onset bar (first in list order), -1 outside.
- Note diff per base track (by id): only in candidate = added (candidate onset), only in base = removed (base onset), both but not equal = changed (candidate onset).
- Task cells: the cells containing any proposal of the same role; else unscoped with note "scope not recorded".
- `unscoped` = items in no cell.
