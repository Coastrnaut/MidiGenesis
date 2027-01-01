#pragma once
// Secure API credentials (MG-169). Keys live only in the Windows Credential Manager (generic credential,
// per-user, local machine persistence) - never in projects, QSettings, logs, test fixtures or exports. A
// development-only environment override exists but is off unless the caller explicitly enables it. Every
// text that might carry a key (errors, diagnostics, logs) goes through redactSecrets().
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>

#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"

namespace mg::qt {

inline constexpr const char* kClaudeCredentialTarget = "MidiGenesis/claude-api-key";
inline constexpr const char* kDevKeyEnvironmentVariable = "MIDIGENESIS_DEV_ANTHROPIC_API_KEY";
inline constexpr int kMinApiKeyLength = 20;
inline constexpr int kMaxApiKeyLength = 512;
// MG-4613: the token of a local or compatible server is stored under this prefix + <host>:<port>, 1..512 characters.
inline constexpr const char* kCompatibleTokenPrefix = "MidiGenesis/compatible-token/";
inline constexpr int kMaxCompatibleTokenLength = 512;

// Length and characters only (never a network call): printable ASCII without spaces or control characters, length
// 20..512. Returns an error code: cred.empty, cred.too_short, cred.too_long, cred.bad_chars. A Claude key needs
// validateClaudeApiKey, a server's token validateCompatibleToken.
Result<QString> validateApiKey(const QString& key);
// MG-4060: the full shape check of a Claude key (mg::ai::validateClaudeKey): also cred.wrong_provider and
// cred.web_address. The message never contains the value.
Result<QString> validateClaudeApiKey(const QString& key);
// MG-4613: a server's token: 1..512 characters from ! to ~ after trimming; cred.token_invalid. A server's own token may be
// short, so the 20 characters of a key do not count for it.
Result<QString> validateCompatibleToken(const QString& token);
// MG-4613: the one check of every credential store before it writes: validateCompatibleToken for a target under
// kCompatibleTokenPrefix, validateApiKey for every other target. Returns what is to be stored (trimmed).
Result<QString> validateStoredSecret(const QString& target, const QString& secret);

// MG-1302: a Claude key that is kept in the memory of one studio window only, never in a file or a key store, and the record that
// the last key was such a key. The record (usersettings.h, kStoredSessionKey) holds no part of the key; one that can't be read
// counts as set. While it is set, readClaudeKey hands out no stored key until the person confirms it. Any thread. Forgetting
// overwrites the value held here; it can't promise that no copy stays in the computer's memory.
class SessionOnlyKey {
public:
    explicit SessionOnlyKey(QString settingsFile = {}) : settingsFile_(std::move(settingsFile)) {}
    ~SessionOnlyKey() { (void)forget(); }
    SessionOnlyKey(const SessionOnlyKey&) = delete;
    SessionOnlyKey& operator=(const SessionOnlyKey&) = delete;
    std::optional<QString> held() const;
    Result<bool> keep(const QString& key);  // writes the record first; without it the key is not kept
    bool forget();                          // true: a key was held
    bool storedKeyMayBeUsed() const;
    QString recordPlace() const;            // where the record lies, for the person
    Result<bool> confirmStoredKey();        // clears the record and forgets a held key
    // The record alone: while it is on, a stored key waits for the person's yes. Connecting writes it before anything else.
    Result<bool> setRecord(bool on) const;
    // Which key of this window is held: 1, 2, ... in the order they were kept; 0: none.
    std::uint64_t number() const;
    // Amendment 001: with which kind of key a provider batch (by the name of its record) was sent. The note lies in the settings, never
    // in the song, and holds no part of the key. None: no note, and none was lost; so the key was not one of a session. Unknown: the
    // settings can't be read, or they were damaged once and this batch has no note.
    enum class BatchKey { None, Session, Other, Unknown };
    // None takes the note away. Session fails when the next start would not find the note.
    Result<bool> noteBatch(const QString& recordKey, BatchKey sentWith) const;
    BatchKey batchKey(const QString& recordKey) const;

private:
    QString settingsFile_;
    mutable std::mutex m_;
    QString key_;
    std::uint64_t kept_ = 0;
};

class CredentialStore {
public:
    virtual ~CredentialStore() = default;
    // MG-1302: set once by the window that uses this store, before anything reads a key. Null elsewhere (command line, tests).
    void useSessionKey(std::shared_ptr<SessionOnlyKey> k) { session_ = std::move(k); }
    SessionOnlyKey* sessionKey() const { return session_.get(); }
    virtual std::optional<QString> read(const QString& target) const = 0;
    // MG-4683: whether anything is stored, a damaged value included. A fault when the store cannot say.
    virtual Result<bool> holds(const QString& target) const { return read(target).has_value(); }
    virtual Result<bool> write(const QString& target, const QString& secret) = 0;  // validates first
    virtual Result<bool> remove(const QString& target) = 0;                       // true if something was deleted
    virtual QString backendName() const = 0;

private:
    std::shared_ptr<SessionOnlyKey> session_;
};

// MG-5429 (ruling 639): how often this program has replaced or removed the key under this name since it started. In memory only, and
// nothing of a key is in it. A window that has named the account without reading its key compares the number at the press. A key that is
// stored again unchanged doesn't count. A change by another program isn't seen here. Any thread.
std::uint64_t keyChanges(const QString& target);
void noteKeyChange(const QString& target);  // beside every write or removal that doesn't go through writeClaudeKey

// MG-4060: the one way to write a Claude key to a store. The full shape check comes first; on a refusal the store is not
// touched, so the old key stays. On success the key is registered for masking and written once, trimmed. A store error
// keeps its code; its text is masked. The only other write is the connect rollback, which puts the previous value back.
Result<bool> writeClaudeKey(CredentialStore& store, const QString& target, const QString& key);
// MG-4060: the one way to read a stored Claude key for a request. cred.none: nothing is stored; another cred.* code: the
// stored value is not a Claude key (it is left in place and must not be sent). MG-4855: kKeyStoreUnreadableCode: the store
// could not say whether a key is stored, so nobody is asked to enter one.
inline constexpr const char* kKeyStoreUnreadableCode = "cred.read_failed";
std::string keyStoreUnreadableText(const std::string& reason);  // the sentence of that code, also after a removal (MG-4855)
// MG-1302: for kClaudeCredentialTarget the window's session-only key comes first. kKeyNotConfirmedCode: a key is stored, but the
// last one was kept for one session only and the person has not confirmed the stored one; nothing is sent with it.
inline constexpr const char* kKeyNotConfirmedCode = "cred.not_confirmed";
inline constexpr const char* kKeyNotConfirmedText =
    "your last Claude key was kept for one session only, and a Claude key is stored on this computer now. Nothing is sent with it until "
    "you confirm it: press \"Use the stored key\" in the AI settings, or enter a key again";
Result<QString> readClaudeKey(const CredentialStore& store, const QString& target);
// MG-1302: whether the message of this code is a sentence for the person by itself (no key is missing or malformed).
bool keyErrorIsItsOwnSentence(const std::string& code);
// MG-1302: writeClaudeKey for a key that the person just entered: it is confirmed by that. kKeyNotConfirmedCode: it is stored, but
// the record could not be cleared; its message is a whole sentence for the person.
Result<bool> enterClaudeKey(CredentialStore& store, const QString& target, const QString& key);

// MG-4741: every platform store below asks mg::ai::credentialRefusal before it uses its backend. With MG_NO_LIVE_CALLS=1
// only targets below "MidiGenesis/test/" reach it: any other read answers "nothing stored", and a write or delete fails
// with cred.live_refused (specs/4741-mg-4741-credential-store-test-guard/contracts/credential-guard.md).

// The system calls of the Windows store, so that tests can count them without a real store.
class WindowsCredentialApi {
public:
    virtual ~WindowsCredentialApi() = default;
    virtual std::optional<QString> read(const QString& target) = 0;
    virtual unsigned long write(const QString& target, const QString& key) = 0;  // 0 or the Windows error number
    virtual unsigned long remove(const QString& target) = 0;                     // 0 or the Windows error number
    // MG-4683: whether anything is stored, a damaged value too: 0, ERROR_NOT_FOUND (1168) or another error number.
    virtual unsigned long find(const QString& target) { return read(target) ? 0 : 1168; }
};
// CredReadW/CredWriteW/CredDeleteW (CRED_TYPE_GENERIC, CRED_PERSIST_LOCAL_MACHINE); null outside Windows.
std::shared_ptr<WindowsCredentialApi> makeWindowsCredentialApi();

// Windows Credential Manager.
class WindowsCredentialStore : public CredentialStore {
public:
    explicit WindowsCredentialStore(std::shared_ptr<WindowsCredentialApi> api = makeWindowsCredentialApi());
    std::optional<QString> read(const QString& target) const override;
    Result<bool> holds(const QString& target) const override;
    Result<bool> write(const QString& target, const QString& secret) override;
    Result<bool> remove(const QString& target) override;
    QString backendName() const override { return "Windows Credential Manager"; }

private:
    std::shared_ptr<WindowsCredentialApi> api_;
};

// MG-989 credential-store seam. Linux keeps keys in the freedesktop Secret Service (GNOME Keyring, KWallet, ...)
// over the session D-Bus; the portable store policy below talks to it through a SecretServiceBackend so tests can
// replace the keyring with a mock. Contract: specs/989-mg-989-linux-credential-store/contracts/credential-seam.md.
enum class SecretStatus { Ok, NotFound, Unavailable, Locked, Failed };
struct SecretReply {
    SecretStatus status = SecretStatus::Unavailable;
    QByteArray secret;  // only for a successful lookup; the consumer zeroes it
    QString detail;     // diagnostic text, never the secret
};
// Items carry the attributes {application: "MidiGenesis", target: <target>} and the label <target>.
class SecretServiceBackend {
public:
    virtual ~SecretServiceBackend() = default;
    virtual SecretReply lookup(const QString& target) = 0;                       // Ok + secret, NotFound, Unavailable, Locked, Failed
    virtual SecretReply store(const QString& target, const QByteArray& secret) = 0;  // replaces an existing item
    virtual SecretReply clear(const QString& target) = 0;                        // Ok when something was deleted
};
inline constexpr const char* kSecretServiceApplication = "MidiGenesis";
inline constexpr int kSecretServiceTimeoutMs = 5000;

// The Secret Service store: validates (validateStoredSecret) first; refuses with cred.secret_service_unavailable
// (no keyring), cred.secret_service_locked (locked, never prompts), cred.write_failed / cred.delete_failed. Never
// writes a file.
class SecretServiceCredentialStore : public CredentialStore {
public:
    explicit SecretServiceCredentialStore(std::shared_ptr<SecretServiceBackend> backend);
    std::optional<QString> read(const QString& target) const override;
    Result<bool> holds(const QString& target) const override;
    Result<bool> write(const QString& target, const QString& secret) override;
    Result<bool> remove(const QString& target) override;
    QString backendName() const override { return "Secret Service"; }

private:
    std::shared_ptr<SecretServiceBackend> backend_;
};

// The production keyring transport: the QtDBus Secret Service client on Linux builds with Qt D-Bus; elsewhere a
// backend that always answers Unavailable.
std::shared_ptr<SecretServiceBackend> makeSecretServiceBackend();

// docs/lab/macos.md MAC-SEC-001: the macOS Keychain store. Same policy shape as the Secret Service store, over the
// same backend interface (a mock in tests): validates (validateStoredSecret) first; refuses with
// cred.keychain_unavailable (no usable keychain), cred.keychain_locked (locked, or this program may not use the item
// without asking: it never prompts), cred.write_failed / cred.delete_failed. Never writes a file.
class KeychainCredentialStore : public CredentialStore {
public:
    explicit KeychainCredentialStore(std::shared_ptr<SecretServiceBackend> backend);
    std::optional<QString> read(const QString& target) const override;
    Result<bool> holds(const QString& target) const override;
    Result<bool> write(const QString& target, const QString& secret) override;
    Result<bool> remove(const QString& target) override;
    QString backendName() const override { return "macOS Keychain"; }

private:
    std::shared_ptr<SecretServiceBackend> backend_;
};

// The production Keychain transport on macOS: generic-password items {service: <service>, account: <target>,
// label: <target>} in the default (login) keychain, never synchronized, with user interaction turned off for each
// call. Elsewhere a backend that always answers Unavailable. Tests pass a throwaway service name.
std::shared_ptr<SecretServiceBackend> makeKeychainBackend(const QString& service = QString::fromLatin1(kSecretServiceApplication));

// The platform credential store: Windows Credential Manager on Windows, the macOS Keychain store on macOS, the Secret
// Service store elsewhere. MG-4831: in a test run (MG_NO_LIVE_CALLS=1) it is a store of the same type that holds nothing, saves
// nothing and never asks the computer's own store.
std::shared_ptr<CredentialStore> makePlatformCredentialStore();
// Tests only (MG-4741): what makePlatformCredentialStore returns from now on; an empty function restores the platform's
// own store. Lets a test open a window that names no store over a stand-in.
void setPlatformCredentialStoreForTests(std::function<std::shared_ptr<CredentialStore>()> make);
// Tests only (MG-4831): a stand-in for the computer's own store, used exactly where the real one would be; an empty function
// restores the real one.
void setComputersCredentialStoreForTests(std::function<std::shared_ptr<CredentialStore>()> make);

struct CredentialPolicy {
    QString target = kClaudeCredentialTarget;
    bool allowDevEnvironmentOverride = false;  // development only; never enabled by the studio by default
};

// Where the key came from (for UI/status text; never the key itself).
enum class CredentialOrigin { None, CredentialManager, DevEnvironment };

// Builds the CredentialSource used by ClaudeMessagesProvider: the dev environment override (only when
// allowed and well-formed) wins, otherwise the stored credential. Invalid stored values are treated as missing.
CredentialSource makeCredentialSource(std::shared_ptr<CredentialStore> store, CredentialPolicy policy, CredentialOrigin* origin = nullptr);

// Replaces every occurrence of the given secrets and of key-like tokens (sk-ant-..., Bearer <token>,
// x-api-key: <token>) with a fixed marker. Safe to call on any diagnostic text.
QString redactSecrets(const QString& text, const QStringList& secrets = {});
// MG-1080 FR-001: a provider failure message as the adapters keep it: redactSecrets with the listed secrets, then the
// privacy redaction (paths, e-mails, credential fields, session secrets). Offline; no length bound (records bound later).
std::string scrubFailureMessage(const std::string& message, const QStringList& secrets = {});
inline constexpr const char* kRedactionMarker = "[REDACTED]";

}  // namespace mg::qt
