# Data model: MG-548 Memory budgets

- **MemoryBudget**: undoHistoryBytes (16 MiB..64 GiB, default 512 MiB), renderCacheBytes (16 MiB..64 GiB, default 256 MiB).
- **UndoHistory memory state**: per entry estimated bytes; total bytes; byteCap (0 = none); droppedForMemory (count).
- **Settings**: `memory/undoHistoryMb`, `memory/renderCacheMb` (integers, megabytes).
- **Report** `mg.memory.budget.v1`: metadata (host, build, load), rows {case, kind, values...}.
Nothing is persisted in the song workspace.
