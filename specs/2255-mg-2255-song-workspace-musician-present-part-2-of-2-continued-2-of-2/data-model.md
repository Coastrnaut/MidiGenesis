# Data model: MG-2255 AC-1

No stored data changes. `historyFrom(branch, from, limit)`: `from` must be a version on the branch's first-parent line
(else `ws.service.revision`); limit 1..1000 (else `ws.service.limit`); returns `from` and its first-parent ancestors,
newest first. `historyEntries(limit)`: limit 0 = every version; >0 = newest `limit` (cap 1000 as today).
