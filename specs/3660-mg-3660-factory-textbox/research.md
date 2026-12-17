# Research: MG-3660

## R1 Route or refuse
- Decision: probe on the click, then `currentVerbTransport()`; when a route is chosen but has no transport, refuse
  `ai.backend.unavailable` with `chosenVerbRoute()` naming the AI.
- Rationale: MG-3655's named routes already guarantee that a chosen Claude Code never falls to the API.
- Alternatives: keep `ai.verb.not_connected` (names only Claude Code; the ledger AC names `ai.backend.unavailable`).

## R2 Offline as an explicit choice
- Decision: a separate button shown only with the refusal, hidden when the text changes or Create runs again; the offline
  note starts "Made offline (no AI)."
- Rationale: the person chooses offline; nothing does it for them.

## R3 New song from the start screen
- Decision: a new-song window with an AI verbs panel over a memory workspace; on `createApplied`, read the chart source,
  dialect and writer from the staging score, make the folder, `attachWorkspace`, `importChart` on `main`.
- Rationale: the panel needs a workspace for Create; a memory workspace writes nothing to disk, so no folder exists before
  a valid reply is applied.
- Alternatives: creating the folder first and deleting it on failure (writes before a valid reply; refused by FR-005).

## R4 Folder
- Decision: parent = the shell's new-song folder (default Documents/MidiGenesis); name = `proposeFolderName` of the first
  six words, with " 2", " 3", ... until `checkLocation` has no problem.
