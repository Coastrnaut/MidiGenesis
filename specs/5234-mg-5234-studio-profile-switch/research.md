# Research: MG-5234

Read at `06b817af03`. Nothing was run on the person's places for this.

## R1 Why not environment variables?

- **Decision**: a switch in the program.
- **Rationale**: on Windows, Qt asks the system for the user's folders and keeps settings in the registry. `APPDATA`,
  `LOCALAPPDATA` and `USERPROFILE` don't move them. (On macOS and Linux `HOME` does; the packages' smoke tests use that.)
- **Alternatives**: Qt's test mode moves the folders to `qttest` inside the person's own data folder and leaves the settings
  and the key store; a second Windows user for tests is not something a build can make.

## R2 The places that ask for the person's things

| Place | What | Without a settings file it takes |
|---|---|---|
| `src/gui/mainwindow.cpp` constructor | recovery file, library, call record; the folder is always made | app local data |
| `src/gui/mainwindow.cpp` recovery copy, `src/gui/ai_answer_box.cpp`, `src/gui/quick_start_wizard.cpp`, `src/gui/studio_shell.cpp` new-song folder | suggested folders | documents |
| `src/gui/ai_connection.cpp`, `src/gui/ai_connection_wiring.cpp` | records of sends | app data |
| `src/gui/composer_session.cpp`, `src/gui/context_action_dialog.cpp` | rights records | app data |
| `src/qt/fluidsynth_loader.cpp` | sound font list | app data |
| `src/qt/auditstore.cpp`, `src/qt/key_ring_vault.cpp`, `src/qt/transcripts.cpp` | audits, key ledger, transcripts | app local data |
| `src/qt/usersettings.cpp`, `src/gui/studio_shell.cpp` `recentStore` | settings, recent songs | Qt's default settings place |
| `src/qt/credentials.cpp` | keys | the computer's key store |
| `src/workspace/consent_store.cpp`, `name_list.cpp` | consent record, name list | an environment variable, else the user's settings folder |

`src/gui/main.cpp` sets none of the window's options for these, so a start uses all of the right-hand column. Several panels
(the connect dialog, the key ring panel, the AI settings page) make their own stores and don't see the window's options.

- **Decision**: one process-wide profile that all of them ask, not only the window's options.
- **Rationale**: with the options alone, each panel that makes its own store would still reach the person's.
- **Alternative**: pass the options through every panel: more code, and the next panel can forget it.

## R3 Settings: the same file from every way in

Qt can be told once where default settings in INI form are kept. After that, settings opened without a file name and
settings opened with the profile's file name are the same file, `<folder>/MidiGenesis/MidiGenesis Studio.ini`, and the recent
songs and the consent record are beside it. The two settings scopes (user and system) are both moved.

A settings object that names the registry on purpose is not moved. The studio has one: the text size of the computer's
accessibility settings, which it only reads.

## R4 Keys

- **Decision**: a store in memory, made with the profile and returned to everyone who asks for the platform's store.
- **Rationale**: a key in a scratch folder would be a plain-text key; an entry of its own in the computer's store would be
  exactly what the feature excludes.
- The order in `makePlatformCredentialStore()`: own profile, then the test's stand-in, then the computer's. The proof
  test puts a counting store in the stand-in's place, so the count shows whether an own profile asks it.
- MG-4831 (83560a87fd) puts its closed store after the test's stand-in in the same function. Both changes fit together: the
  profile's line stays first.

## R5 The proof and the stand-in person

- **Decision**: the test runs `runStudio`, the same code as `main.cpp`, inside a test program. The stand-in person is a
  temporary folder with settings, recent songs, consent record, name list, app data and documents, plus a counting key
  store. Files are compared by name, size and SHA-256 before and after.
- A read of a file can't be seen by comparing files. Three things cover it: the key store counts requests; the stand-in's
  settings and recent songs have values that must not appear in the started window; and the guard refuses source lines that
  ask for a person's place outside the one unit.
- Control: the same start without the switch must change the stand-in's files and ask the key store.
- The real person's places are never looked at. The real program is started only with the switch.

## R6 The guard

- A file that names the studio program (`midigenesis_studio`, not `midigenesis_studio_core`, or `MG_STUDIO_EXE`) is either a
  known starter or a known mention. A line of a starter that has one of the three smoke options must also have `--profile`.
  Every start in the repository uses one of these options, because a start without them would wait for a person.
- The guard reads files only and starts nothing.

## R7 Package starts

`check-package` starts the packaged program, and the Linux and macOS builds start the packaged studio. They get the switch
with a scratch folder. The two workflow and macOS changes can't be run on this computer; CI runs them.
