# Research: MG-4707

## R1. One check versus per-door checks
- **Decision**: one function from the document, passed to the shared send layers.
- **Rationale**: the fault is exactly that one door (composer session) has the check and the rest do not.
- **Alternatives**: rely on the request journal only — most studio doors do not record journal intents, so it would
  not cover them.

## R2. Refusal code
- **Decision**: `persistence.paused` for the send doors; the journal keeps its own `ws.journal.persistence`; the factory
  uses `factory.event_unsaved` beside its existing record-write stop.

## R3. In-flight answers
- **Decision**: not cancelled (would waste a paid answer); saved by the existing paths when saving works again.

## R4. Workbench
- **Decision**: buttons follow `wsPreview_->saved` when attached; detached workbench (no song folder) unchanged.
