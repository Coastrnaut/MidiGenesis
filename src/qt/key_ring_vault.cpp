// MG-871 key-ring credential vault over the MG-169 Windows Credential Manager store. See
// include/midigenesis/qt/key_ring_vault.h.
#include "midigenesis/qt/key_ring_vault.h"

#include <QStandardPaths>

#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"

namespace mg::qt {

CredentialKeyVault::CredentialKeyVault(std::shared_ptr<CredentialStore> store, QString prefix) : store_(std::move(store)), prefix_(std::move(prefix)) {}

mg::Status CredentialKeyVault::put(const std::string& label, const std::string& secret) {
    if (auto s = mg::ai::validateKeyLabel(label); !s.ok()) return s;
    if (!store_) return mg::Status::fail("cred.unsupported", "no secure credential store is available");
    QString key = QString::fromStdString(secret);
    auto v = validateApiKey(key);
    if (!v) return mg::Status::fail(v.error().code, v.error().message);
    mg::ai::registerSessionSecret(v.value().toStdString());
    auto w = store_->write(targetFor(label), v.value());
    key.fill(QChar(u'x'));
    if (!w) return mg::Status::fail(w.error().code, redactSecrets(QString::fromStdString(w.error().message)).toStdString());
    return mg::okStatus();
}

mg::Result<bool> CredentialKeyVault::remove(const std::string& label) {
    if (auto s = mg::ai::validateKeyLabel(label); !s.ok()) return s.error();
    if (!store_) return mg::Result<bool>::fail("cred.unsupported", "no secure credential store is available");
    auto r = store_->remove(targetFor(label));
    if (!r) return mg::Result<bool>::fail(r.error().code, r.error().message);
    return r.value();
}

bool CredentialKeyVault::has(const std::string& label) const { return read(label).has_value(); }

bool CredentialKeyVault::holdsSecret(const std::string& label, const std::string& secret) const {
    auto k = read(label);
    if (!k) return false;
    std::string stored = k->toStdString();
    k->fill(QChar(u'x'));
    bool same = stored.size() == secret.size();
    unsigned char diff = 0;
    for (std::size_t i = 0; same && i < stored.size(); ++i) diff |= static_cast<unsigned char>(stored[i] ^ secret[i]);
    same = same && diff == 0;
    mg::ai::wipeString(stored);
    return same;
}

std::optional<QString> CredentialKeyVault::read(const std::string& label) const {
    if (!store_ || !mg::ai::validateKeyLabel(label).ok()) return std::nullopt;
    auto k = store_->read(targetFor(label));
    if (!k) return std::nullopt;
    auto v = validateApiKey(*k);
    if (!v) return std::nullopt;
    mg::ai::registerSessionSecret(v.value().toStdString());
    return v.value();
}

CredentialSource makeKeyRingCredentialSource(std::shared_ptr<CredentialKeyVault> vault, std::shared_ptr<mg::ai::KeyRingSession> session) {
    return [vault, session]() -> std::optional<QString> {
        if (!vault || !session) return std::nullopt;
        const std::string label = session->activeLabel();
        if (label.empty()) return std::nullopt;
        return vault->read(label);
    };
}

mg::Result<CredentialSource> connectCredentialSource(const QString& keyRingLabel, std::shared_ptr<CredentialKeyVault> vault,
                                                     const std::function<CredentialSource()>& oldRoute) {
    const std::string label = keyRingLabel.toStdString();
    const auto plan = mg::ai::connectKeyPlan(label, vault && vault->has(label));
    if (plan.oldRoute) return oldRoute ? oldRoute() : CredentialSource{};
    if (!plan.refusal.ok()) return plan.refusal.error();
    return CredentialSource([vault, label] { return vault->read(label); });
}

QString defaultKeyRingLedgerPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/keyring-ledger.json");
}

}  // namespace mg::qt
