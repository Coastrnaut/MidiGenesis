# Contract: Claude connect seams (for MG-585/586 and MG-588/591)

## Core (`midigenesis/ai/claude_connect.h`, namespace `mg::ai`, Qt-free)

```cpp
Result<std::string> validateKeyShape(std::string_view key);          // trims; code connect.key_format
std::string redactKey(std::string text, std::string_view key);       // key and key-like tokens -> [REDACTED]
Result<ClaudeModelsPage> parseModelsPage(std::string_view body, int indexBase);
std::string modelsPageQuery(std::string_view afterId);               // "limit=1000[&after_id=...]"
ModelSelection selectNewestOpus(const std::vector<ListedClaudeModel>&);
ModelSelection selectBestAvailable(const std::vector<ListedClaudeModel>&);

class ClaudeModelsPort {          // one page per call; must not log the key
  virtual ModelsPageResponse fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>& cancel) = 0;
  virtual bool isMock() const = 0;
};
class ClaudeConnectCommitPort {   // window thread
  virtual Status storeKey(const std::string& key) = 0;
  virtual Status recordConsent(const ListedClaudeModel& m) = 0;
  virtual Status applyProfile(const ListedClaudeModel& m) = 0;
  virtual void rollback() = 0;    // undo every step done since the last storeKey
};
class ClaudeConnector {
  ValidationOutcome validate(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel) const;
  ConnectResult commit(std::string_view key, const ValidationOutcome& v, bool acceptAlternative);
  ConnectResult connect(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel, bool acceptAlternative = false);
};
```

## Service (`midigenesis/qt/claude_connect_service.h`, namespace `mg::qt`)

```cpp
using ModelsTransport = std::function<GuardedHttpResult(const GuardedHttpRequest&, const std::atomic<bool>&)>;
struct ClaudeModelsHttpConfig { QString baseUrl; QString apiVersion; int timeoutMs; HostResolver resolver;
                                ModelsTransport transport; bool transportIsMock; };
NetworkSettings connectCheckNetwork(const QString& baseUrl);
class HttpClaudeModelsPort : public mg::ai::ClaudeModelsPort;
class StudioConnectCommitPort : public mg::ai::ClaudeConnectCommitPort {
  StudioConnectCommitPort(std::shared_ptr<CredentialStore>, std::shared_ptr<ConsentStore>, QString settingsFile = {});
};
```

## GUI (`src/gui/connect_claude_dialog.h`, namespace `mg::gui`)

```cpp
class ConnectClaudeDialog : public QDialog {
  ConnectClaudeDialog(std::shared_ptr<mg::ai::ClaudeModelsPort>, std::shared_ptr<mg::ai::ClaudeConnectCommitPort>, QWidget* parent = nullptr);
  static ConnectClaudeDialog* forStudio(QWidget* parent);  // real Credential Manager, consent store, settings
  void startConnect();               // = Connect button
  bool isBusy() const;
  QString statusText() const;
signals:
  void connected(const QString& modelId, const QString& displayName);
};
```

Object names (tests, accessibility): `connectClaudeKey`, `connectClaudeConsent`, `connectClaudeConnect`,
`connectClaudeStatus`, `connectClaudeUseOffered`.
