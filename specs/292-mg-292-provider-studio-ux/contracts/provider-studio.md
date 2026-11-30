# Contract: Provider studio (UI + service)

## mg::qt (service layer, no widgets)
- `TransportCounters transportCounters()` - snapshot; increments only inside guardedPostJson / systemHostResolver.
- `StudioProviderPrefs loadStudioProviderPrefs(QSettings&)`, `void saveStudioProviderPrefs(QSettings&, const StudioProviderPrefs&)`.
- `Result<std::optional<double>> parsePrice(const QString&)` - blank -> nullopt; codes price.invalid, price.range.
- `Result<StudioProviderPrefs> validateStudioProviderPrefs(const StudioProviderPrefs&)` - codes prefs.*.
- `mg::ai::PriceTable priceTableFor(const StudioProviderPrefs&)`, `mg::ai::BudgetLimits budgetLimitsFor(const StudioProviderPrefs&)`.
- `QString worstCaseCostText(const StudioProviderPrefs&, const QString& model, int maxOutputTokens)`.

## mg::gui::ProviderStudio (QWidget)
- Construct with `ModelManager*`, `qt::ConsentStore*`, settings file. Construction never contacts anything.
- `mode()/setMode(Mode)`; `checkStatus() -> ActionOutcome`; `revokeConsent()`, `revokeAllConsent()`;
  `switchAccount(selection)`, `loadKeyFile(path)`; `setPrices(in, out, currency)`, `setBudget(...)`;
  `setTranscriptRetention(days)`, `setSharing(title, tracks)`, `deleteAllTranscripts()`;
  `setConsentPrompter(fn)`, `setOverCapApprover(fn)`, `setTranscriptDirectory(dir)`.
- Text accessors for tests: `statusText()`, `consentStateText()`, `credentialText()`, `costText()`, `lastCheckText()`.
- Invariants: Local/Claude actions call the prompter unless a grant exists; declined -> 0 transport attempts;
  non-empty gate reason -> no prompt and 0 attempts; Mock -> scripted provider, text contains "mock", 0 attempts.

## MainWindow
- `ProviderStudio* providerStudio() const` - panel in a dock "Provider studio"; shares the window's ConsentStore.
