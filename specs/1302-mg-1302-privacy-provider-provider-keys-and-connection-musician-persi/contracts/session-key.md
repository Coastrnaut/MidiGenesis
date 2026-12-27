# Contract: MG-1302 session-only key

## mg::ai (claude_connect.h)
- `enum class KeyCustodyChoice { SessionOnly, WorkOffline, LocalModel };`
- `std::string keyCustodyChoiceName(KeyCustodyChoice)` → `session_only | work_offline | local_model`.
- `std::vector<KeyCustodyChoice> keyCustodyChoices(const ConnectError&)`: StoreFailed → the three in that order; else empty.
- `connectRecoveryOffers` unchanged (MG-1300).

## mg::qt (credentials.h)
- `class SessionCredentialStore final : public CredentialStore` with `read`, `write`, `remove`, `backendName`, and
  `bool holds(const QString& target) const`. Memory only; wipes on replace, remove and destruction.

## mg::qt (claude_connect_service.h)
- `mg::ai::ConnectResult commitSessionOnly(std::string_view key, const mg::ai::ValidationOutcome& v,
  std::shared_ptr<SessionCredentialStore> session, std::shared_ptr<ConsentStore> consent, QString settingsFile = {},
  QString target = kClaudeCredentialTarget)`: refuses (`connect.provider_error` via `ClaudeConnector::commit`) when `v` is
  not usable; sends nothing; on success the key is only in `session`.

## Test
| Test | Program | Checks |
|------|---------|--------|
| backlog.cap_0016.ac01_keep_key_session_only_without_keyrin | mg_qt_tests session_key_check | unavailable and locked keyring → 3 choices in order; session-only commit connects, 0 model requests after the failed connect, 0 keyring stores after the choice, status notice; settings and consent saved without key text; 0 files with the canary; fresh objects → no key, route reports no key; working keyring → stored as before, no session choice; plants: two-choice dialog and a store that writes a file both fail |
