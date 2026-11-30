# Data model: MG-172 Provider settings

## ProviderSettings (QSettings group `providers/`)

| Field | Key | Type / rule | Default |
|---|---|---|---|
| version | `providers/version` | int, 1 | 1 (written on save/migration) |
| provider | `providers/kind` | `offline` \| `local-compatible` \| `claude`; unknown -> offline | offline |
| claudeModel | `providers/claude/model` | model id rule or empty | empty |
| claudeEndpoint | `providers/claude/endpoint` | URL text; empty = official API origin | empty |
| workspaceId | `providers/claude/workspaceId` | `wrkspc_[A-Za-z0-9]{1,64}` or empty | empty |
| localModel | `providers/local/model` | model id rule or empty | empty |
| localEndpoint | `providers/local/endpoint` | URL text | empty |
| limits.maxOutputTokens | `providers/limits/maxOutputTokens` | 1..64000 | 1024 |
| limits.timeoutSeconds | `providers/limits/timeoutSeconds` | 1..600 | 60 |
| limits.maxRequestsPerSession | `providers/limits/maxRequestsPerSession` | 0..10000 (0 = none) | 0 |

Invalid stored values load as their defaults (and an invalid kind loads as offline).

Model id rule: 1..128 chars, first `[A-Za-z0-9]`, rest `[A-Za-z0-9._:/@-]`.

## MigrationReport

`fromVersion` (0 = unversioned/legacy, -1 = empty), `toVersion`, `changed` (bool), `unsupported` (bool),
`secretsErased` (int), `secretsMoved` (int), `actions` (QStringList of key names and verbs, no values).

## LocalProfile (MG-170, existing)

`network/localProfiles` via `saveNetworkSettings`; host is a canonical private IP literal, port 1..65535.

## State transitions

legacy/unversioned -> migrate -> v1; v1 -> migrate -> v1 (no change); v>1 -> unchanged (offline in memory).
