# Contract: composer session panel (MG-221)

`mg::gui::ComposerSessionPanel(StudioDocument*, QWidget*)` is declared in `src/gui/composer_session.h`.

## Configuration

- `setPlanSupplier(std::function<QString()>)`
- `setProviderSupplier(ProviderSupplier)`
- `setConsent(qt::ConsentStore*, ConsentPrompter)`

## Actions

| Action | Behaviour |
|---|---|
| `bool startFromBrief()` | Refused while a session runs |
| `bool startFromPlan()` | Refused while a session runs, when there is no plan, or when the plan is invalid |
| `void cancel()` | Cancels the session |
| `bool approveRow(int)` | Refused unless the row is staged or re-staged |
| `bool rejectRow(int)` | Refused unless the row is staged or re-staged |
| `bool isRunning() const` | Reports whether a run is in progress |

## Observers

- `statusText()`
- `providerModeText()`
- `coordinator()`
- `state()`
- widget accessors
- the `sessionUpdated()` signal

## MainWindow

- `composerSession()` returns the panel.
- The dock is named `dockComposerSession`.
