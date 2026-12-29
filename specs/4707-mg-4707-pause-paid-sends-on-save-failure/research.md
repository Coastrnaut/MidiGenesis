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

## Code facts at 3fc1a5524d (moved from the spec, 2026-12-28)

- The rule exists in one door only: the composer session refuses to start a provider run while
  `StudioDocument::criticalPersistenceAvailable()` is false (`src/gui/composer_session.cpp:596-602`, MG-833). The check
  reads the document's save tracker (`src/gui/document.cpp:445`, `ws::SaveTracker::criticalPersistenceAvailable`,
  `src/workspace/durability.cpp:164`).
- Generate > Compose with Claude (`src/gui/mainwindow.cpp:2157-2164`, then `composeWithProvider` at `:2208-2245`) checks the
  provider gate, private marks and consent, never the save state.
- The request journal refuses a new paid intent while saving fails (`src/workspace/request_journal.cpp:489-491`,
  `ws.journal.persistence`), but only with a tracker set through `RequestJournal::setSaveTracker`
  (`include/midigenesis/workspace/request_journal.h:200`). Nothing in `src/` calls it; the journals the studio makes
  (`src/gui/composer_tabs.h:31`, `src/gui/document.cpp:1644`) have no tracker, so the check never runs.
- The studio's other paid doors send through the verb transports (`src/gui/ai_verb_panel.cpp:631`,
  `src/gui/brief_editor.cpp:708`, `src/gui/ai_song_flow.cpp:259`; transports installed at
  `src/gui/api_verb_transport.h:55` and `src/gui/cli_verb_transport.h:56`) or the AI connection
  (`src/gui/ai_connection.cpp:525, 646`); none reads the save state.
- The Provider studio (`src/gui/provider_studio.cpp`) makes a real test call through the provider chain
  (`ProviderStudio::runProvider`, send at `:1359`) and sends a Claude batch (`ProviderStudio::sendBatch`, send at `:717`);
  neither reads the save state. Its mock test call (`runMock`, `:1233-1244`) sends nothing paid.
- The Claude Code route sends at `src/qt/cli_studio_route.cpp:793` and ignores whether its call record was written
  (`:842`, `appendLine` result dropped).
- The song factory refuses a send when the cell's record cannot be written (`src/ai/factory/factory_run.cpp:1325-1328`,
  "no record, no send") but drops the result of the `start` event append that comes just before the send (`:1330`;
  `appendEvent` returns false when the entry is not there, `src/ai/factory/factory_watch.cpp:263-270`).
- A read-only song folder is not a save failure today. The composer session's start checks only
  `criticalPersistenceAvailable()` (`src/gui/composer_session.cpp:595`, `src/gui/document.cpp:445`), and when an answer
  arrives in a read-only workspace `keepAnswerNow` returns "nothing durable here" and the run goes on
  (`composer_session.cpp:1255`), so the composer keeps sending paid requests whose answers cannot be stored
  (`:1206`, `persistsHere` at `:1407-1411` is false).
- Workbench: when a preview is computed but could not be saved as a candidate, the panel says
  "Not saved: ... Approval is not possible." (`src/gui/composer_workbench.cpp:503-504`), yet `refreshButtons`
  (`:681-693`) enables Approve and Audition from the preview alone. Audition then plays the unsaved preview (`:637-650`).
