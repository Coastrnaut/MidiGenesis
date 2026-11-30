# Contract: mg::qt network policy
- `PolicyDecision evaluateEndpoint(const QString& url, const NetworkSettings& s)` — pure, no I/O, no DNS.
- `NetworkSettings loadNetworkSettings(QSettings&)` / `void saveNetworkSettings(QSettings&, const NetworkSettings&)`.
- `const std::vector<AllowlistEntry>& knownProviderEntries()`.
- `Result<QUrl> validateLoopbackUrl(const QString&)` = evaluateEndpoint(url, {LocalOnly, {}}) mapped to Result (kept for callers).
- Provider requests MUST call evaluateEndpoint before creating a network object; redirects never followed.
