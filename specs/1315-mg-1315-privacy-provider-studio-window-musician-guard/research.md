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

- **Decision**: the document's `projectOpened` signal (MG-404) when `doc_->attached()`, plus one check after the
  studio shell (and its notice hub) exists for the workspace attached at startup.
- **Rationale**: every song-workspace attach goes through `StudioDocument::attachWorkspace` and emits `projectOpened`
  only on success (document.cpp:1161); `openProject` (File > Open, library) loads classic `.mgproj` files, which load
  detached and have no archive export (mainwindow.cpp:895-897).
- **Alternatives**: hooking `openProject` (misses every workspace open; first draft, corrected at checklist review);
  hooking each caller of `attachWorkspace` (four places, easy to miss a fifth).

## R5 Guidance text

- **Decision**: "'<name>' is a synchronised folder: syncing a live song database can damage it. Keep the live song on a
  local disk; to move, back up or share it, use File > Export Portable Archive...". (The first draft also named File > Import
  Portable Archive as New Workspace...; the spec's Assumptions dropped it.) Network share: "This song is on a network share: ..." with the same guidance.
- **Rationale**: FR-004; the menu label exists (mainwindow.cpp, `actionExportArchive`, without the mnemonic `&`). The GUI test
  reads the File menu's action text and checks that the notice names it.
