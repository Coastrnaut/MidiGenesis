# Contract: Song factory panel (MG-3661)

Object names are the test contract; each control has the accessible name in quotes.

## Pages (QTabWidget `factoryTabs`; Ctrl+Tab and Ctrl+Shift+Tab move between pages)

Keyboard: every button and field has an Alt mnemonic unique among the visible controls (shown underlined), and a tab
stop. No new Ctrl shortcut is added: the studio window already owns Ctrl+S, Ctrl+R and others, and a second binding
would make both ambiguous. `factoryRunDir` "Run folder" (Alt+D) sits above the pages and is shared by Run and Songs.

| Page | Controls (objectName: accessible name) |
|------|----------------------------------------|
| Briefs | `factoryProfile` "Profile", `factoryCount` "Number of briefs", `factorySeed` "Seed", `factoryBuild` "Build pool", `factoryImport` "Import TSV pool", `factoryOpenPool` "Open pool file", `factoryCheck` "Check pool", `factorySavePool` "Save pool", `factoryPoolTable` "Briefs", `factoryPoolProblems` "Pool problems" |
| Sheets | `factorySheets` "Prompt sheets", `factoryBriefPick` "Brief", `factoryPrompt` "Outbound prompt (read only)", `factoryVariant` "Twist variant" |
| Run | `factoryArmFile` "Arm file", `factoryChooseArm` "Choose the arm file", `factoryPoolFile` "Pool file", `factoryChoosePool` "Choose the pool file", `factoryArmFacts` "Arm" (label, route, model, effort, maximum tokens, Claude Code version; read only), `factoryJobs` "Jobs", `factoryCap` "Cell cap (0 = no cap)", `factoryPilot` "Pilot cells (0 = no pilot)", `factoryPlan` "Plan", `factoryPlanTable` "Plan", `factoryCellRequest` "Cell request text (read only)", `factoryPlanSha` "Plan sha256", `factoryApprove` "Approve this plan", `factoryFive` "Five-hour usage percent", `factoryWeekly` "Weekly usage percent", `factoryUseReadings` "Use these readings", `factoryReading` "Usage reading", `factoryStart` "Start", `factoryPause` "Pause", `factoryResume` "Resume", `factoryStop` "Stop", `factoryCells` "Cells", `factoryRerun` "Rerun this cell", `factoryRunState` "Run state" |
| Songs | `factoryAuthor` "Your name", `factorySongs` "Songs", `factoryRefreshSongs` "Refresh the songs", `factoryOpenFolder` "Open record folder", `factoryNotes` "Notes (read only)", `factoryListen` "Listening note", `factoryListenWhere` "Where in the song (optional)", `factoryAddListen` "Add listening note", `factoryDecisionRule` "Decision rule", `factoryDecisionValue` "Decision value", `factoryDecisionReason` "Reason", `factoryAddDecision` "Record decision", `factoryRebuildChart` "Recorded chart", `factoryRebuildMidi` "MIDI file", `factoryRebuildDialect` "Chart dialect", `factoryRebuildReason` "Rebuild reason", `factoryRebuild` "Rebuild MIDI", `factoryPicks` "Play-first picks" |

## Behaviour

- Every action posts `statusPosted(text, assertive)`; refusals are assertive and start with the code.
- Build/Import/Check/Save call the MG-3653 functions; Save writes the pool document as `factory pool` does (`dump(1)` plus a line end), is enabled only for a
  pool that checks clean, and never overwrites a file (`factory.exists`). Open pool file shows any pool document and its problems.
- The prompt view is `assemblePrompt(sheet, brief)` text, read only; the variant label is `id sha256`.
- Plan reads the arm (`readArm`) and the pool (`mg::factory::readCellsOrBriefPool`, the CLI's reader, now in orchestration) and
  runs the runner with dry run, as `factory plan` does; it shows every cell's request sha256 and text and the plan sha256.
  A refusal shows its code.
- Approve is enabled only when a plan is shown; it calls `writeConsent(runDir, planSha)`.
- Start runs `runFactory` on a worker thread with the injected resolver and `RunOptions{runDir, jobs, capCells}`.
  Start/Plan/Approve are disabled while running. A refusal (`consent.required`, `factory.route_unavailable`,
  `factory.usage_unknown`, ...) is shown and nothing else is started.
- Pause sets PAUSE, Stop sets STOP, Resume clears both (as `factory resume`); Start then runs on. Rerun calls the runner with `rerunCell = N` for the
  selected held, failed or uncertain cell only.
- Songs: list from `listSongs`; Open folder uses QDesktopServices on the folder (local file URL); notes from
  `renderNotes`; Add listening note → `appendEvent(kind listen, person, author)` then `writeNotes`; Record decision →
  `appendDecision` (value as text, like `factory decision add --value`); Rebuild → `rebuildMidi` with the recorded chart and MIDI of the song; picks from `readPicks`.

## Injection (tests)

- `FactoryPanel(QWidget* parent, QString settingsFile)`; the Run page (`FactoryRunPage(Routes, ...)`, `Routes` with the
  signature of `mg::ai::factory::RouteResolver`; the studio's resolver gives the scripted mock, or the connected Claude Code route built by MG-3665's
  `mg::qt::makeFactoryCliRoute`, the route `midigenesis_ws factory` also builds) is added with `setRunPage`. Until then the Run tab says the runner is not in this
  build and offers no controls.
- `setFilePicker(...)` replaces the file dialogs (tests return scratch paths).
- `setSynchronous(bool)` runs Start on the calling thread (tests).
- `setOpenFolder(std::function<void(QString)>)` replaces the desktop open (tests record the path).
