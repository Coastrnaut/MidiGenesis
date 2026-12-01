# Data model: MG-511

No schema change. One read model:

| Entity | Fields | Source |
|---|---|---|
| JourneyFingerprint | candidates (record hash -> record bytes SHA-256, patch bytes SHA-256, candidate version envelope hash, verified), decisions (kind, base, result, actor, rationale), branches (id, name, kind, head, fork, archived), mainToken, annotations (record -> versions text), preferences (active choices text, resets count), revisions (request id, state, child), rejections (candidate -> rejected, history length), origins (branch -> candidate, hash), viewPreferences (scope/key -> value), attempts (count) | store reads only |

Equality is field-wise; `differences(a, b)` lists the differing entries by name for diagnostics.
