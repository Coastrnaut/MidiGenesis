# Contract: dock consolidation (MG-399, studio2 only)

| Old dock | Merged dock | Tab | Command (unchanged id and key) |
|---|---|---|---|
| dockModels | dockProviders "AI providers" | Setup | actionShowModels |
| dockProviderStudio | dockProviders | Provider studio | actionShowProviderStudio |
| dockComposerSession | dockComposer "AI composer" | Session | actionShowComposerSession |
| dockComposerWorkbench | dockComposer | Workbench | actionComposerWorkbench |

| Models control | Provider studio control | Decision | Evidence / reason |
|---|---|---|---|
| claudeAccounts | studioAccounts | hidden | test_dock_consolidation parityAccounts (same ModelManager account pool) |
| switchAccount | studioSwitchAccount | hidden | parityAccounts (both call ModelManager::switchAccount) |
| keyFilePath | studioKeyFilePath | hidden | parityKeyFile (same ProviderSettings::keyFilePath) |
| loadKeyFile | studioLoadKeyFile | hidden | parityKeyFile (both call ModelManager::loadKeyFile) |
| providerMaxRequests | studioMaxRequests | kept | different settings: provider request limit per session (consent check) vs session budget |
| providerMaxTokens | studioMaxTokens | kept | output tokens per request vs session token budget |
| providerStatus | studioStatus | kept | gate status of the configured provider vs mode summary |

Redirect: `MainWindow::showPanel(old)` in studio2 shows the merged dock, raises it, selects the tab and focuses its
first focusable child; returns without showing the old dock. Classic: no redirect installed.
