// MG-989 Secret Service credential store: the portable policy over a SecretServiceBackend (the QtDBus transport on
// Linux, a mock in tests). Same key validation and codes as the Windows store; every refusal is an error, never a
// file. Contract: specs/989-mg-989-linux-credential-store/contracts/credential-seam.md.
#include "midigenesis/qt/credentials.h"

#include <utility>

#include "midigenesis/ai/credential_guard.h"

namespace mg::qt {

namespace {
void wipe(QByteArray& b) {
    if (!b.isEmpty()) b.fill('\0');
    b.clear();
}

std::string unavailableMessage() {
    return "no desktop keyring (freedesktop Secret Service, for example GNOME Keyring or KWallet) is reachable; the key was not "
           "saved. Start or install a keyring and try again.";
}
std::string lockedMessage() {
    return "the desktop keyring is locked; unlock it (for example by signing in to the desktop) and try again. The key was not saved.";
}
std::string detailOf(const SecretReply& r, const QStringList& secrets) {
    const QString d = redactSecrets(r.detail.isEmpty() ? QStringLiteral("no detail") : r.detail, secrets);
    return d.toStdString();
}
}  // namespace

SecretServiceCredentialStore::SecretServiceCredentialStore(std::shared_ptr<SecretServiceBackend> backend) : backend_(std::move(backend)) {}

std::optional<QString> SecretServiceCredentialStore::read(const QString& target) const {
    if (!backend_ || mg::ai::credentialRefusal(target.toStdString())) return std::nullopt;
    SecretReply r = backend_->lookup(target);
    std::optional<QString> out;
    if (r.status == SecretStatus::Ok && !r.secret.isEmpty()) out = QString::fromUtf8(r.secret);
    wipe(r.secret);
    return out;
}

Result<bool> SecretServiceCredentialStore::holds(const QString& target) const {
    if (mg::ai::credentialRefusal(target.toStdString())) return false;  // MG-4741: as for a read, "nothing stored"
    if (!backend_) return Result<bool>::fail("cred.secret_service_unavailable", "the desktop keyring could not be reached");
    SecretReply r = backend_->lookup(target);
    wipe(r.secret);
    if (r.status == SecretStatus::Ok) return true;
    if (r.status == SecretStatus::NotFound) return false;
    if (r.status == SecretStatus::Unavailable) return Result<bool>::fail("cred.read_failed", "no desktop keyring can be reached; start or install one");
    if (r.status == SecretStatus::Locked) return Result<bool>::fail("cred.read_failed", "the desktop keyring is locked; unlock it");
    return Result<bool>::fail("cred.read_failed", "the desktop keyring could not say whether a key is stored");
}

Result<bool> SecretServiceCredentialStore::write(const QString& target, const QString& secret) {
    auto v = validateStoredSecret(target, secret);
    if (!v) return Result<bool>::fail(v.error().code, v.error().message);
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    if (!backend_) return Result<bool>::fail("cred.secret_service_unavailable", unavailableMessage());
    QByteArray blob = v.value().toUtf8();
    SecretReply r = backend_->store(target, blob);
    wipe(blob);
    wipe(r.secret);
    switch (r.status) {
        case SecretStatus::Ok: return true;
        case SecretStatus::Locked: return Result<bool>::fail("cred.secret_service_locked", lockedMessage());
        case SecretStatus::Unavailable:
        case SecretStatus::NotFound: return Result<bool>::fail("cred.secret_service_unavailable", unavailableMessage());
        case SecretStatus::Failed: break;
    }
    return Result<bool>::fail("cred.write_failed", "the desktop keyring refused to store the key (" + detailOf(r, {v.value()}) + ")");
}

Result<bool> SecretServiceCredentialStore::remove(const QString& target) {
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    if (!backend_) return false;
    SecretReply r = backend_->clear(target);
    wipe(r.secret);
    switch (r.status) {
        case SecretStatus::Ok: return true;
        case SecretStatus::NotFound:
        case SecretStatus::Unavailable: return false;
        case SecretStatus::Locked:
            return Result<bool>::fail("cred.secret_service_locked",
                                      "the desktop keyring is locked; unlock it (for example by signing in to the desktop) and try again. "
                                      "Nothing was deleted.");
        case SecretStatus::Failed: break;
    }
    return Result<bool>::fail("cred.delete_failed", "the desktop keyring could not delete the key (" + detailOf(r, {}) + ")");
}

}  // namespace mg::qt
