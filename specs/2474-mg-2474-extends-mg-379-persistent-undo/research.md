# Research: MG-2474

## R1 Gesture boundaries in the stored history
- Decision: drive `EditAutosave` with `AutosaveOptions` debounce > 0 so `completed()` queues; `flush()` stores every
  pending step as one version each in one transaction (`DocumentBridge::editSequence` -> `WorkspaceService::commitSequence`,
  document_bridge.h:48-53). Also the async path (`setAsyncStore(true)`, `takeDue(now, true)`, answer the job).
- Rationale: these are the paths the studio uses for its edits; MG-379's check uses single `edit()` calls only.

## R2 Restart
- Decision: destroy autosave, bridge and service; `WorkspaceService::open(store)` and `DocumentBridge::attach` again,
  as workspace_persistent_undo_check.cpp lines 131-133 do.

## R3 Playable identity
- Decision: bytes of `midi::writeSmf(midi::compositionToSmf(head))` (equal to the full-song production export with
  default options, production_midi.h header) plus a field list: tempo map, meter, per-track program and channel, notes.
- Rationale: what playback and Export read; separate from the undo path, which compares envelope content ids.
- Alternatives: envelope hash only (rejected: that is the "partial evidence" AC-2 names).

## R4 Actors
- Decision: person via the bridge; "assistant" commits to a draft branch with an agent actor and the person approves
  through a merge; "another window" = a second WorkspaceService on the same store committing to main (stale-token refusal
  then a fresh token, as MG-379's check does).
