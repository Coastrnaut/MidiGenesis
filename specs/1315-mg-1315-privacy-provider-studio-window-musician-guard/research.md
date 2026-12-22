# Research: MG-1315

## R1 One detection rule

- **Decision**: expose the existing rule as `composer::locationRisk(path)` and make `checkLocation` use it.
- **Rationale**: FR-005; `syncFolderName` (quickstart.cpp:70: onedrive, "onedrive - *", dropbox, google drive, icloud drive,
  iclouddrive, box) and the share prefix test (:144) stay in one place.
- **Alternatives**: a second list in the shell (drifts); asking the OS for sync clients (no portable API; out of scope).

## R2 Where the memory lives

- **Decision**: in `MainWindow` (one per studio window, one session), as a Qt-free `shell::SyncedOpenNotices` member.
- **Rationale**: FR-008 (session only); Qt-free so the planted every-open tracker is testable without a window.
- **Alternatives**: QSettings (persists; rejected by FR-008); the notification center's coalescing (counts repeats
  instead of preventing them; the acceptance counts warnings).

## R3 Path normalisation

- **Decision**: separators to `/`, trailing separators removed, ASCII lower case on Windows only; no file-system calls.
- **Rationale**: Edge Case 1; deterministic in tests.

## R4 Which opens

- **Decision**: only successful `openProject` calls of a song workspace (`doc_->attached()` true after `load`).
- **Rationale**: every way of opening a song reaches `openProject` (File > Open :805, library :2284, recent list via the
  start screen and shell); classic `.mgproj` files load detached (no archive export, :895-897).

## R5 Guidance text

- **Decision**: "'<name>' is a synchronised folder: syncing a live song database can damage it. Keep the live song on a
  local disk; to move, back up or share it, use File > Export Portable Archive... (and File > Import Portable Archive
  as New Workspace... to bring it back)." Network share: "This song is on a network share: ..." with the same guidance.
- **Rationale**: FR-004; the two menu labels exist (mainwindow.cpp:894, :905, without the mnemonic `&`). The GUI test
  reads the File menu's action texts and checks the notice names them.
