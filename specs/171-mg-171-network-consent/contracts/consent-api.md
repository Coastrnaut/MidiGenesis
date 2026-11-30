# Contract: consent API (MG-171)

## Service layer (`midigenesis/qt/consent.h`)

```cpp
enum class ConsentScope { None, Session, Persistent };
struct ConsentRequest { QString providerName, destination; QStringList dataCategories; QString model;
                        int maxOutputTokensPerRequest = 0; int maxRequestsPerSession = 0; QString costNote; };
QStringList defaultDataCategories();
QString consentKey(const ConsentRequest&);
QString describeConsentRequest(const ConsentRequest&);
class ConsentStore { explicit ConsentStore(QString settingsFile = {}); ConsentScope grantFor(const ConsentRequest&) const;
                     void grant(const ConsentRequest&, ConsentScope); void revoke(const ConsentRequest&); void revokeAll();
                     int addRevocationListener(std::function<void(const QString&)>); void removeRevocationListener(int); };
class ConsentGatedProvider : public mg::ai::ModelProvider { ConsentGatedProvider(ModelProvider& inner, ConsentStore&, ConsentRequest); bool revoked() const; int requestsSent() const; };
class ProviderWorkQueue { explicit ProviderWorkQueue(ConsentGatedProvider&); void enqueue(StructuredRequest, Done); int pending() const; void runAll(); };
```

Failure codes: `consent.required`, `consent.revoked` (kind consent_required); `consent.max_tokens`,
`consent.max_requests` (kind limit_exceeded); an in-flight request cancelled by revocation ends with kind
`cancelled` and message "cancelled: consent was revoked".

## GUI (`src/gui/consentdialog.h`)

```cpp
class ConsentDialog : public QDialog { ConsentDialog(const qt::ConsentRequest&, QWidget* = nullptr);
    qt::ConsentScope chosenScope() const; QString summaryText() const; void allow(); void deny(); };
qt::ConsentScope requestConsent(qt::ConsentStore&, const qt::ConsentRequest&, QWidget* parent = nullptr);
```

Object names: `consentDialog`, `consentSummary`, `consentSession`, `consentPersistent`, `consentDeny`
(default), `consentAllow`; all with accessible names.

## Adapter-level check (convergence T014)

`using ConsentCheck = std::function<bool()>;` (netpolicy.h). `ClaudeConfig::consent` and `LlmEndpointConfig::consent`: when the provider requires consent and the check is empty or false, `send` fails `consent_required` / `consent.required` after the policy and request checks and before the credential is read or any connection is made. `ConsentCheck consentCheckFor(ConsentStore&, ConsentRequest)` binds the check to the store.
