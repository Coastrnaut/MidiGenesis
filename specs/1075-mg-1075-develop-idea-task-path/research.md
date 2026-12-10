# Research: Develop-idea task path (MG-1075)

## R1 Import path
- **Decision**: `MainWindow::importMidiFile(path)`: `readFileBytes` -> `midi::readSmf` -> `midi::smfToComposition`;
  title = file base name; `doc->setComposition(c, "Import MIDI")` (one undoable change; attached mode commits a version
  through the document bridge). Unsaved changes: Save / Discard / Cancel question first (existing pattern of New).
- **Rationale**: the core import already sets `source = smf-import` and per-track `engine = import`; no new parser.
- **Alternatives**: opening the file as a new song workspace (more steps, not needed for the task).

## R2 Accept path
- **Decision**: accept = check `doc->revisionToken() == proposal.baseToken` (refuse with `ws.service.stale` wording and
  the regenerate hint otherwise), then `doc->setComposition(proposal.result, "Add bass and drums")`, then
  `ProposalSet::markAccepted`. In attached mode the document bridge is the workspace's compare-and-commit path (its
  observed token is checked again by the workspace service), so `ws::acceptFromSet` is not called beside the document.
- **Rationale**: Studio 2.0 rule "single durable Song Workspace Service ... no competing mutable scores": the document
  is the window's one writer; calling the service directly would bypass the document's undo and observed token.
- **Alternatives**: `ws::acceptFromSet` directly (needs a document refresh and loses the window undo step).

## R3 Hook bars and new tracks
- **Decision**: Qt-free `hookBars(c, lockedTracks)` -> [firstBar, lastBar+1) over locked tracks with notes, else the
  first track with notes; `ensureAccompanimentTracks(c)` adds "Bass" (role bass, program 33) and "Drums" (channel 9)
  only when no track has that role; the proposal regenerates exactly the added track ids.
- **Rationale**: FR-004; matches MG-1060 US3 (empty bass/drums tracks regenerated around a locked hook).

## R4 Scope display wording
- **Decision**: Qt-free `scopeDisplay(proposal, c)` returns lines:
  "Changes: Bass, Drums in bars 1-4." / "Protected: Lead (locked, 16 notes unchanged)." / "Not protected: <names>
  (not locked)." / "Strategies: Bass bass_root_fifth (role default (no recorded engine)), ..." / and after accept
  "Undo takes back: Bass, Drums in bars 1-4."
- **Rationale**: FR-005; one tested source for the words.

## R5 Stale message
- **Decision**: "Not accepted: the song changed after this proposal was made (it was based on version <a>, the song is
  now at <b>). Nothing was changed. Make a new proposal on the current version." plus a "Make a new proposal" button;
  the proposal is marked out of date (`ProposalSet` member stale through a rejectAll-free path: a local flag, since the
  core set has no "stale without accept" transition; the panel keeps the state).
- **Rationale**: FR-007 cause + action; no automatic retry.

## R6 Test fixture
- **Decision**: the test builds a 4-bar lead hook (16 notes, fixed pitches) as a Composition and writes it with the
  existing SMF writer to a temp folder; the oracle reads that file back with `readSmf` independently of the import path
  and compares (start, duration, pitch, velocity, channel).
- **Rationale**: owned synthetic hook; no copied music.
