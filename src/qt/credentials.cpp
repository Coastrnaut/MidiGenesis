// MG-169 secure API credentials: Windows Credential Manager store, dev-only environment override, redaction.
#include "midigenesis/qt/credentials.h"

#include <QByteArray>
#include <QMap>
#include <QSettings>
#include <QtGlobal>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace mg::qt {

Result<QString> validateApiKey(const QString& raw) {
    const QString key = raw.trimmed();
    if (key.isEmpty()) return Result<QString>::fail("cred.empty", "the API key is empty");
    if (key.size() < kMinApiKeyLength) return Result<QString>::fail("cred.too_short", "the API key is too short to be valid");
    if (key.size() > kMaxApiKeyLength) return Result<QString>::fail("cred.too_long", "the API key is too long to be valid");
    for (QChar c : key)
        if (c.unicode() < 0x21 || c.unicode() > 0x7e) return Result<QString>::fail("cred.bad_chars", "the API key contains spaces or characters that are not allowed");
    return key;
}

Result<QString> validateCompatibleToken(const QString& raw) {
    const QString token = raw.trimmed();
    bool allowed = !token.isEmpty() && token.size() <= kMaxCompatibleTokenLength;
    for (const QChar c : token) allowed = allowed && c.unicode() >= 0x21 && c.unicode() <= 0x7e;
    if (!allowed)
        return Result<QString>::fail("cred.token_invalid", "a server token has 1 to 512 characters from ! to ~, without spaces");
    return token;
}

Result<QString> validateStoredSecret(const QString& target, const QString& secret) {
    return target.startsWith(QLatin1String(kCompatibleTokenPrefix)) ? validateCompatibleToken(secret) : validateApiKey(secret);
}

Result<QString> validateClaudeApiKey(const QString& raw) {
    std::string utf8 = raw.trimmed().toStdString();
    auto v = mg::ai::validateClaudeKey(utf8);
    mg::ai::wipeString(utf8);
    if (!v) return Result<QString>::fail(v.error().code, v.error().message);
    QString key = QString::fromStdString(v.value());
    mg::ai::wipeString(v.value());
    return key;
}

namespace {
std::mutex keyChangesLock;
QMap<QString, std::uint64_t>& keyChangeCounts() {
    static QMap<QString, std::uint64_t> counts;
    return counts;
}
}  // namespace

std::uint64_t keyChanges(const QString& target) {
    const std::lock_guard lock(keyChangesLock);
    return keyChangeCounts().value(target);
}

void noteKeyChange(const QString& target) {
    const std::lock_guard lock(keyChangesLock);
    ++keyChangeCounts()[target];
}

Result<bool> writeClaudeKey(CredentialStore& store, const QString& target, const QString& key) {
    auto v = validateClaudeApiKey(key);
    if (!v) return Result<bool>::fail(v.error().code, v.error().message);
    mg::ai::registerSessionSecret(v.value().toStdString());
    // Counted before the write: whoever reads the new key after it also sees the new number.
    if (const auto before = store.read(target); !before || before->trimmed() != v.value()) noteKeyChange(target);
    auto w = store.write(target, v.value());
    if (!w) return Result<bool>::fail(w.error().code, redactSecrets(QString::fromStdString(w.error().message), {v.value()}).toStdString());
    return true;
}

std::string keyStoreUnreadableText(const std::string& reason) {
    return "this computer's key store can't be read right now, so it is not known whether a Claude key is stored; "
           "unlock the key store if it is locked, and try again (" + reason + ")";
}

std::optional<QString> SessionOnlyKey::held() const {
    const std::lock_guard lock(m_);
    return key_.isEmpty() ? std::nullopt : std::optional<QString>(QString(key_.constData(), key_.size()));  // a copy of its own: forget() overwrites
}

bool SessionOnlyKey::forget() {
    const std::lock_guard lock(m_);
    const bool had = !key_.isEmpty();
    if (had) noteKeyChange(QString::fromLatin1(kClaudeCredentialTarget));
    key_.fill(QChar(0));
    key_.clear();
    return had;
}

Result<bool> SessionOnlyKey::setRecord(bool on) const {
    const auto s = openUserSettings(settingsFile_);
    QStringList names = storedRecord(*s);
    if (names.contains(kStoredSessionKey) != on) {
        names.removeAll(kStoredSessionKey);
        if (on) names << kStoredSessionKey;
        if (!settingsLeftAlone()) setStoredRecord(*s, names);
        s->sync();
    }
    if (storedRecord(*s).contains(kStoredSessionKey) == on) return true;
    return Result<bool>::fail("cred.record_failed", "the note about the session's key can't be written beside the settings " + s->fileName().toStdString());
}

QString SessionOnlyKey::recordPlace() const { return storedRecordPlace(*openUserSettings(settingsFile_)); }

Result<bool> SessionOnlyKey::keep(const QString& key) {
    auto v = validateClaudeApiKey(key);
    if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
    if (auto r = setRecord(true); !r.ok()) return r;
    mg::ai::registerSessionSecret(v.value().toStdString());
    (void)forget();
    noteKeyChange(QString::fromLatin1(kClaudeCredentialTarget));
    const std::lock_guard lock(m_);
    key_ = QString(v.value().constData(), v.value().size());
    ++kept_;
    return true;
}

std::uint64_t SessionOnlyKey::number() const {
    const std::lock_guard lock(m_);
    return key_.isEmpty() ? 0 : kept_;
}

Result<bool> SessionOnlyKey::noteBatch(const QString& recordKey, BatchKey sentWith) const {
    const auto s = openUserSettings(settingsFile_);
    const QString name = QLatin1String(kSessionKeyBatches) + QLatin1Char('/') + recordKey;
    const bool on = sentWith != BatchKey::None, session = sentWith == BatchKey::Session;
    const auto written = [&] { return s->contains(name) == on && (!on || s->value(name).toBool() == session); };
    if (!written() && !settingsLeftAlone()) {
        if (on) s->setValue(name, session);
        else s->remove(name);
    }
    s->sync();
    if (s->status() == QSettings::NoError && written() && !(session && settingsForThisRunOnly(*s))) return true;
    return Result<bool>::fail("cred.record_failed", "the note about the batch's key can't be written in the settings " + s->fileName().toStdString());
}

SessionOnlyKey::BatchKey SessionOnlyKey::batchKey(const QString& recordKey) const {
    const auto s = openUserSettings(settingsFile_);
    const QString name = QLatin1String(kSessionKeyBatches) + QLatin1Char('/') + recordKey;
    if (s->contains(name)) return s->value(name).toBool() ? BatchKey::Session : BatchKey::Other;
    return s->contains(kBatchNotesLostKey) || s->status() != QSettings::NoError || settingsTextDamaged(*s) ? BatchKey::Unknown : BatchKey::None;
}

bool SessionOnlyKey::storedKeyMayBeUsed() const { return !storedRecord(*openUserSettings(settingsFile_)).contains(kStoredSessionKey); }

Result<bool> SessionOnlyKey::confirmStoredKey() {
    auto r = setRecord(false);
    if (r.ok()) (void)forget();
    return r;
}

bool keyErrorIsItsOwnSentence(const std::string& code) { return code == kKeyStoreUnreadableCode || code == kKeyNotConfirmedCode; }

Result<bool> enterClaudeKey(CredentialStore& store, const QString& target, const QString& key) {
    auto w = writeClaudeKey(store, target, key);
    if (!w.ok() || !store.sessionKey()) return w;
    if (const auto c = store.sessionKey()->confirmStoredKey(); !c.ok()) {
        // While a key of this session is in use, the settings show no button "Use the stored key".
        if (store.sessionKey()->held())
            return Result<bool>::fail(kKeyNotConfirmedCode, "The new key is not used yet: the key is stored, but it is not used yet: " + c.error().message);
        return Result<bool>::fail(kKeyNotConfirmedCode, "The new key is stored, but it isn't used yet: a note beside the settings could not be written (" +
                                                            store.sessionKey()->recordPlace().toStdString() + "). Press \"Use the stored key\" to try again.");
    }
    return w;
}

Result<QString> readClaudeKey(const CredentialStore& store, const QString& target) {
    const SessionOnlyKey* session = target == QLatin1String(kClaudeCredentialTarget) ? store.sessionKey() : nullptr;  // MG-1302
    if (session)
        if (const auto own = session->held()) return validateClaudeApiKey(*own);
    const auto stored = store.read(target);
    if (!stored) {  // MG-4855: only "not found" means that there is no key
        const auto there = store.holds(target);
        if (!there.ok() && there.error().code != "cred.unsupported")
            return Result<QString>::fail(kKeyStoreUnreadableCode, keyStoreUnreadableText(there.error().message));
        if (there.ok() && there.value()) return Result<QString>::fail("cred.unreadable", "the stored value is empty or can't be read");
    }
    if (!stored || stored->isEmpty()) return Result<QString>::fail("cred.none", "no Claude key is stored");
    auto v = validateClaudeApiKey(*stored);
    if (v) mg::ai::registerSessionSecret(v.value().toStdString());
    if (v && session && !session->storedKeyMayBeUsed()) return Result<QString>::fail(kKeyNotConfirmedCode, kKeyNotConfirmedText);
    return v;
}

#ifdef _WIN32
namespace {
class SystemCredentialApi final : public WindowsCredentialApi {
public:
    std::optional<QString> read(const QString& target) override {
        PCREDENTIALW cred = nullptr;
        if (!CredReadW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0, &cred)) return std::nullopt;
        std::optional<QString> out;
        if (cred->CredentialBlobSize > 0 && cred->CredentialBlob)
            out = QString::fromUtf8(reinterpret_cast<const char*>(cred->CredentialBlob), static_cast<qsizetype>(cred->CredentialBlobSize));
        if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
        CredFree(cred);
        return out;
    }
    unsigned long write(const QString& target, const QString& key) override {
        QByteArray blob = key.toUtf8();
        const QString user = QStringLiteral("MidiGenesis");
        CREDENTIALW c{};
        c.Type = CRED_TYPE_GENERIC;
        c.TargetName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(target.utf16()));
        c.CredentialBlobSize = static_cast<DWORD>(blob.size());
        c.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
        c.Persist = CRED_PERSIST_LOCAL_MACHINE;
        c.UserName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(user.utf16()));
        const BOOL ok = CredWriteW(&c, 0);
        const DWORD err = ok ? 0 : GetLastError();
        SecureZeroMemory(blob.data(), static_cast<SIZE_T>(blob.size()));
        return ok ? 0 : (err ? err : ERROR_GEN_FAILURE);
    }
    unsigned long find(const QString& target) override {  // MG-4683: a damaged or empty value counts as found
        PCREDENTIALW cred = nullptr;
        if (CredReadW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0, &cred)) {
            if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
            CredFree(cred);
            return 0;
        }
        const DWORD err = GetLastError();
        return err ? err : ERROR_GEN_FAILURE;
    }
    unsigned long remove(const QString& target) override {
        if (CredDeleteW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0)) return 0;
        const DWORD err = GetLastError();
        return err ? err : ERROR_GEN_FAILURE;
    }
};
}  // namespace
std::shared_ptr<WindowsCredentialApi> makeWindowsCredentialApi() { return std::make_shared<SystemCredentialApi>(); }
#else
std::shared_ptr<WindowsCredentialApi> makeWindowsCredentialApi() { return nullptr; }
#endif

namespace {
constexpr unsigned long kNotFound = 1168;  // ERROR_NOT_FOUND
}

WindowsCredentialStore::WindowsCredentialStore(std::shared_ptr<WindowsCredentialApi> api) : api_(std::move(api)) {}

std::optional<QString> WindowsCredentialStore::read(const QString& target) const {
    if (!api_ || mg::ai::credentialRefusal(target.toStdString())) return std::nullopt;
    return api_->read(target);
}

Result<bool> WindowsCredentialStore::holds(const QString& target) const {
    if (!api_) return Result<bool>::fail("cred.unsupported", "secure credential storage is only available on Windows");
    if (mg::ai::credentialRefusal(target.toStdString())) return false;  // MG-4741: as for a read, "nothing stored"
    const unsigned long err = api_->find(target);
    if (err == 0) return true;
    if (err == kNotFound) return false;
    return Result<bool>::fail("cred.read_failed", "the Windows Credential Manager could not be asked (error " + std::to_string(err) + ")");
}

Result<bool> WindowsCredentialStore::write(const QString& target, const QString& secret) {
    if (!api_) return Result<bool>::fail("cred.unsupported", "secure credential storage is only available on Windows");
    auto v = validateStoredSecret(target, secret);
    if (!v) return Result<bool>::fail(v.error().code, v.error().message);
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    if (const unsigned long err = api_->write(target, v.value()))
        return Result<bool>::fail("cred.write_failed", "the Windows Credential Manager refused to store the key (error " + std::to_string(err) + ")");
    return true;
}

Result<bool> WindowsCredentialStore::remove(const QString& target) {
    if (!api_) return false;
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    const unsigned long err = api_->remove(target);
    if (err == 0) return true;
    if (err == kNotFound) return false;
    return Result<bool>::fail("cred.delete_failed", "the Windows Credential Manager could not delete the key (error " + std::to_string(err) + ")");
}

namespace {
using MakeStore = std::function<std::shared_ptr<CredentialStore>()>;
MakeStore& platformStoreForTests() {
    static MakeStore make;
    return make;
}
MakeStore& computersStoreForTests() {
    static MakeStore make;
    return make;
}

#ifdef _WIN32
// MG-4831: holds nothing and keeps nothing; Windows is not asked.
class ClosedCredentialApi final : public WindowsCredentialApi {
public:
    std::optional<QString> read(const QString&) override { return std::nullopt; }
    unsigned long write(const QString&, const QString&) override { return ERROR_NOT_SUPPORTED; }
    unsigned long remove(const QString&) override { return kNotFound; }
};
#endif

std::shared_ptr<CredentialStore> closedStore() {
#ifdef _WIN32
    return std::make_shared<WindowsCredentialStore>(std::make_shared<ClosedCredentialApi>());
#elif defined(__APPLE__)
    return std::make_shared<KeychainCredentialStore>(nullptr);
#else
    return std::make_shared<SecretServiceCredentialStore>(nullptr);
#endif
}
}  // namespace
void setPlatformCredentialStoreForTests(MakeStore make) { platformStoreForTests() = std::move(make); }
void setComputersCredentialStoreForTests(MakeStore make) { computersStoreForTests() = std::move(make); }

// MG-989: the one place that picks the platform's credential store.
std::shared_ptr<CredentialStore> makePlatformCredentialStore() {
    if (const StudioProfile* own = studioProfile()) return own->keys;  // MG-5234: never the computer's
    if (const auto& make = platformStoreForTests()) return make();
    if (mg::ai::noLiveCalls()) return closedStore();  // MG-4831: a test run gets no real store, also not for a test name
    if (const auto& make = computersStoreForTests()) return make();
#ifdef _WIN32
    return std::make_shared<WindowsCredentialStore>();
#elif defined(__APPLE__)
    return std::make_shared<KeychainCredentialStore>(makeKeychainBackend());
#else
    return std::make_shared<SecretServiceCredentialStore>(makeSecretServiceBackend());
#endif
}

CredentialSource makeCredentialSource(std::shared_ptr<CredentialStore> store, CredentialPolicy policy, CredentialOrigin* origin) {
    if (origin) *origin = CredentialOrigin::None;
    // Resolve the origin eagerly for status text; the key itself is fetched lazily on every use.
    auto fetch = [store, policy](CredentialOrigin* o) -> std::optional<QString> {
        if (policy.allowDevEnvironmentOverride && qEnvironmentVariableIsSet(kDevKeyEnvironmentVariable)) {
            auto v = validateClaudeApiKey(qEnvironmentVariable(kDevKeyEnvironmentVariable));
            if (v) { mg::ai::registerSessionSecret(v.value().toStdString()); if (o) *o = CredentialOrigin::DevEnvironment; return v.value(); }
        }
        if (store) {
            if (auto v = readClaudeKey(*store, policy.target)) {
                if (o) *o = CredentialOrigin::CredentialManager;
                return v.value();
            }
        }
        if (o) *o = CredentialOrigin::None;
        return std::nullopt;
    };
    if (origin) (void)fetch(origin);
    return [fetch] { return fetch(nullptr); };
}

std::string scrubFailureMessage(const std::string& message, const QStringList& secrets) {
    return mg::ai::redactText(redactSecrets(QString::fromStdString(message), secrets).toStdString(), mg::ai::PrivacyPolicy{});
}

QString redactSecrets(const QString& text, const QStringList& secrets) {
    // MG-1031: the Credential profile of the boundary secret scanner on the UTF-8 text. Listed values are trimmed and
    // kept from 4 characters (as before); every key loaded in this process (key-file accounts, the credential store)
    // is masked too; then sk-ant- tokens, "bearer <token>" and "x-api-key: <value>" (prefix kept).
    static_assert(std::string_view(kRedactionMarker) == "[REDACTED]");
    std::vector<std::string> listed;
    for (const auto& s : secrets)
        if (s.trimmed().size() >= 4) listed.push_back(s.trimmed().toStdString());
    const QByteArray utf8 = text.toUtf8();
    const std::string masked = mg::ai::secretscan::maskKeys(std::string_view(utf8.constData(), static_cast<std::size_t>(utf8.size())),
                                                            mg::ai::secretscan::MaskProfile::Credential, listed);
    return QString::fromStdString(masked);
}

}  // namespace mg::qt
