# Contract: AI key and account management (MG-591)

## Core (`include/midigenesis/ai/privacy_summary.h`)

```cpp
PrivacySummary describeWhatIsSent(const PrivacySummaryInput& in);
std::string privacySummaryText(const PrivacySummary& s);   // "To whom: ...", one "- " line per statement, retention facts
```

## Service (`include/midigenesis/qt/ai_account.h`)

```cpp
using KeyTester = std::function<KeyTestResult(const QString& key)>;   // MG-587 seam
class AiAccountService {
    AiAccountService(std::shared_ptr<CredentialStore> store, QString target = kClaudeCredentialTarget);
    KeyState keyState() const;
    Result<bool> replaceKey(const QString& key);        // cred.* shape errors, cred.write
    KeyTestResult testKey(const KeyTester& tester) const;
    Result<bool> removeKey();                           // Ok(true) deleted, Ok(false) none, cred.remove_failed
    ProviderSettings removeLocalConnection(ProviderSettings s, bool* tokenDeleted = nullptr);
    Result<ProviderSettings> updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model, int contextTokens) const;
};
mg::ai::PrivacySummaryInput privacyInputFor(const ProviderSettings& s, const mg::ai::PrivacyPolicy& policy, bool transcriptsStored = false);
```

## Page (`src/gui/ai_settings_page.h`)

Object names: `aiSettingsPage`, `aiKeyInput` (password echo), `aiKeyReplace`, `aiKeyTest`, `aiKeyRemove`,
`aiKeyState`, `aiKeyStatus`, `aiLocalEndpoint`, `aiLocalModel`, `aiLocalContext`, `aiLocalDetect`,
`aiLocalUseDetected`, `aiLocalSave`, `aiLocalRemove`, `aiLocalStatus`, `aiPrivacySummary` (read-only, Tab moves
focus). Deps: credential store, settings file, key tester, detection runner, privacy policy source, alert poster,
detect-on-open flag. Opening the page (first show) starts one MG-589 detection with trigger `AiSettingsOpened`.

## Entry (`src/gui/ai_connection_wiring.h`)

`aiSettingsButton` ("AI settings") in the status bar next to `aiConnectionStatus`; opens a non-modal window with the
page (`openAiSettings()` returns it).
