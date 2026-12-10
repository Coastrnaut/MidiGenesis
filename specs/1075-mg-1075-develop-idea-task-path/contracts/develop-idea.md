# Contract: develop-idea path (MG-1075)

## Qt-free (`include/midigenesis/shell/develop_idea.h`, namespace mg::shell)
- `Result<HookBars> hookBars(const Composition& c)` - locked tracks with notes, else the first track with notes;
  `shell.develop.no_hook` when no track has notes.
- `std::vector<StableId> ensureAccompanimentTracks(Composition& c)` - adds missing Bass/Drums tracks, returns added ids.
- `std::vector<std::string> scopeDisplay(const edit::ScopedProposal& p, const Composition& base)` - lines per research R4.
- `std::string undoScopeText(const edit::ScopedProposal& p, const Composition& base)`.
- `std::optional<std::string> staleMessage(std::string_view baseToken, std::string_view currentToken)` - nullopt when equal.

## Window
- Action `actionImportMidi` "Im&port MIDI..." (access key P; &M is taken by Export production &MIDI) in File; `Status MainWindow::importMidiFile(const QString& path)`;
  `setImportPathProvider(std::function<QString()>)` for automated runs. Refusals: `import.not_midi`, `import.empty`,
  `import.cancelled` (unsaved-changes question cancelled); status text in words, file name only.

## Panel (`DevelopIdeaPanel`, objectName `developIdeaPanel`, hosted in the Compose workspace)
- Controls (objectName / text): `developImport` "Import MIDI idea...", `developTracks` (list, accessible name "Tracks
  of the idea"), `developLockHook` "Lock hook", `developAccompany` "Add bass and drums", `developScope` (label),
  `developAccept` "Accept", `developReject` "Reject", `developUndo` "Undo", `developRepropose` "Make a new proposal",
  `developStatus` (label). Every control reachable with Tab; buttons press with Space.
- Accept never commits when `staleMessage` is set; nothing resent, retried or merged.
