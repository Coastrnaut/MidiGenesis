# Research: MG-4846

- **Decision**: use `writeFilesTogether`. **Rationale**: it prepares every file before the first change, puts files back and names the
  state of each. **Alternatives**: checking the names first (does not see a write-protected file or a full disk); a backup beside
  each file (leaves files the person did not ask for).
- **Decision**: a test makes a later file impossible to write in three ways: a folder of that name, a missing folder, and on Windows a
  write-protected file. **Rationale**: the first two fail before any file is replaced; the third fails after the first file was replaced, so it proves
  that the file is put back. On Linux and macOS a write-protected file can be replaced; there the injected failure of the core check proves it.
- **Decision**: the names of all files go into the message at the command line, not into the shared writer. **Rationale**: the messages of
  the commands of MG-4754 and MG-4759 stay as specified there.
- **Decision**: `recipes compose` prints its MIDI report after a successful write only. **Rationale**: after a failure there is no new
  MIDI file that it could describe.
