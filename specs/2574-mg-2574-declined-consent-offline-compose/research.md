# Research: MG-2574

## Decision 1: a new reason rather than reusing `consent_revoked` or `declined`
- **Decision**: new `consent_declined`.
- **Rationale**: `declined` means the person declined the AI offer itself (choice becomes Offline, stored); `consent_revoked`
  means a grant was withdrawn. Declining one consent prompt keeps the AI choice and must ask again next time (FR-005).
- **Alternatives**: reuse `declined` (rejected: it stores the offline choice and stops future offers).

## Decision 2: where to record it
- **Decision**: in `StudioAiConnection::route`, the single place every studio entry point asks for consent.
- **Rationale**: one choke point; the song flow and contextual actions both use it.

## Decision 3: appending to `kAllFallbackReasons`
- **Decision**: append at the end; existing tests index positions 2..6 and iterate the whole list.
