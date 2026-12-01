# Data model: MG-399

- **MergedPanel**: dock object name (`dockProviders`, `dockComposer`), label ("AI providers", "AI composer"), ordered
  tabs (ids `setup`, `providerStudio`; `session`, `workbench`) with labels.
- **ConsolidatedDock**: old dock (`dockModels`, `dockProviderStudio`, `dockComposerSession`, `dockComposerWorkbench`),
  merged dock, tab id, show command (`actionShowModels`, `actionShowProviderStudio`, `actionShowComposerSession`,
  `actionComposerWorkbench`).
- **DuplicatePair**: kept object, twin object, hidden (bool), evidence (parity test name when hidden, reason when
  kept). Hidden: claudeAccounts, switchAccount, keyFilePath, loadKeyFile. Kept: providerMaxRequests,
  providerMaxTokens, providerStatus.
- View preferences only; nothing is stored in a song.
