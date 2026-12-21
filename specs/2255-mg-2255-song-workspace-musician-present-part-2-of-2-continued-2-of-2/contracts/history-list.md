# Contract: version list (MG-2255 AC-1)

- `StudioDocument::historyEntries()` (no limit): every version of the active branch's line, newest first, entries
  `{revision, "Version <n>: <reason> (<names>)", n}`; numbers strictly decreasing.
- `StudioDocument::historyEntries(n)`, n >= 1: newest min(n, 1000).
- `WorkspaceService::historyFrom(branch, from, limit)`: errors `ws.service.limit`, `ws.service.revision`, `ws.service.branch`.
