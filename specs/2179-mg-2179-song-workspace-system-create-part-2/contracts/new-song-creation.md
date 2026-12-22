# Contract: one new-song creation step (MG-2179)

- Every in-scope route creates a song only through `composer::createNewSong`.
- The created song: title rule of data-model.md; one branch `main`; first version = empty score, no plan, default
  constraints, no locks, reason "workspace created"; event `workspace.created` with the existing fields plus
  `newSong.route`.
- CLI: `midigenesis_ws create DIR --title T` output, exit codes and refusals unchanged. `studio song create --input FILE`
  output unchanged except an untitled file now gives the song title "Untitled song" (was "studio"); the command reference
  says so.
- GUI: wizard and AI window messages unchanged; the AI chart remains the second version.
