# Research: Another song asks first

All places read at 88736bf494 (the base of the branch).

## R1. Which functions end the Undo history of an unsaved song?

- `StudioDocument::load` (document.cpp): new history, `dirty_ = false`. Callers: `MainWindow::openProject` only, which is called by
  File > Open... (mainwindow.cpp, actionOpen), `openLibraryEntry` and `StartScreenDialog::openSelectedRecent`.
- `StudioDocument::attachWorkspace` -> `attachImpl` (path and dirty cleared, the folder's history shown). Callers: the window's
  constructor (nothing unsaved yet), `openSelectedRecent`, `QuickStartWizard::createSong`, `AiNewSongWindow::storeChartSong` (called by
  the new-song window and by Open in the view for several songs).
- `loadSong`, `setComposition` and `takeClassic` push a step: Undo brings the song back. Callers of `replaceSong`: Compose (a result for
  this song, not asked), New (asks), Import MIDI and song texts (ask), a library bundle (does not ask), and `recover()` at start.

**Decision**: the door is in these two functions, and the bundle asks through the same question.
**Alternatives**: a question in each caller (four places forgot it until now); a question in `MainWindow` around both functions (the wizard and
the AI window hold only the document).

## R2. When does the question come in `attachWorkspace`?

**Decision**: before the folder is touched. `attachImpl` creates the folder and writes the start record of the session; a Cancel after
that would leave marks in a song that was not opened. The price: a folder that turns out to be damaged was asked about for nothing. The
answer Discard changes nothing by itself, so the song is still there.

## R3. The AI's song and the question

`AiVerbPanel::keepLastReply` keeps the text in the panel, in a file only for Claude Code. That is not safe storage. **Decision**: write the
song folder first, without the document. The chart import needs only a `WorkspaceService`. Revision order (empty song, then the
chart), author and model are the same, because the same function (`importChart`) writes them.
**Alternative**: ask before storing and keep the reply in the panel on Cancel. Rejected: the paid song would exist only in a window.

## R4. The recovery journal

`closeEvent` clears this window's journal only in the branch for a song without a folder. After Discard and the opening of a folder the
journal of the discarded song would stay and be offered at the next start. **Decision**: clear it when changes were given up and the
other song is shown. `clearJournal()` without force touches only a journal this window wrote (MG-345). After Save, `save` has
cleared it.

## R5. Waiting edits of a folder song

`load` in a folder calls `commitEdit` (which queues the project behind the waiting edits) and then `flushPending`. When the store
fails, the project stays shown and waits, although the window says it was not opened. `loadSong` (MG-3935) stores the waiting
edits first and refuses before anything changes. **Decision**: use it. MG-4259 and MG-4265 change what a refused store does with the
edits; both work below this call.

## R6. MG-4049 (fix/recheck-studio-2)

It moves the open of a folder into `MainWindow::openSongWorkspace`, which calls `doc_->attachWorkspace(dir, title, observer)`, and changes
one line in `openSelectedRecent`. The door is inside `attachWorkspace`, so that way asks too, without a change there. Its
code `doc.open.cancelled` ("nothing was changed") is used for Cancel, so its notice about a refused open does not appear.

## R7. A song that changes while the question is open

The box runs an event loop, so a Compose job can finish. MG-4077 compares the song after its question for the same reason.
**Decision**: compare `revisionToken()`, which grows with every change of a song without a folder.

## R8. Reproduction on unchanged code

See the logs in C:/GIT/MidiGenesis-tmp/spec6-logs/mg4349/ (`02-build-unchanged.log`, `03-red-unchanged.log`).
