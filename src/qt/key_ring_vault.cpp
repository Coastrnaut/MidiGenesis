// MG-871 key-ring credential vault over the MG-169 Windows Credential Manager store. See
// include/midigenesis/qt/key_ring_vault.h.
#include "midigenesis/qt/key_ring_vault.h"

#include <QStandardPaths>

#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"

namespace mg::qt {

CredentialKeyVault::CredentialKeyVault(std::shared_ptr<CredentialStore> store, QString prefix) : store_(std::move(store)), prefix_(std::move(prefix)) {}

mg::Status CredentialKeyVault::put(const std::string& label, const std::string& secret) {
    if (auto s = mg::ai::validateKeyLabel(label); !s.ok()) return s;
    if (!store_) return mg::Status::fail("cred.unsupported", "no secure credential store is available");
    QString key = QString::fromStdString(secret);
    auto w = writeClaudeKey(*store_, targetFor(label), key);
    key.fill(QChar(u'x'));
    if (!w) return mg::Status::fail(w.error().code, w.error().message);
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

mg::Result<bool> CredentialKeyVault::stored(const std::string& label) const {
    if (auto s = mg::ai::validateKeyLabel(label); !s.ok()) return s.error();
    if (!store_) return mg::Result<bool>::fail("cred.unsupported", "no secure credential store is available");
    return store_->holds(targetFor(label));
}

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

std::optional<bool> CredentialKeyVault::holdsMarked(const std::string& label, const std::string& mark) const {
    auto k = read(label);
    if (!k) return std::nullopt;
    std::string stored = k->toStdString();
    k->fill(QChar(u'x'));
    const bool same = mg::ai::keyHasMark(stored, mark);
    mg::ai::wipeString(stored);
    return same;
}

std::optional<QString> CredentialKeyVault::read(const std::string& label) const {
    if (!store_ || !mg::ai::validateKeyLabel(label).ok()) return std::nullopt;
    auto v = readClaudeKey(*store_, targetFor(label));
    if (!v) return std::nullopt;
    return v.value();
}

CredentialSource makeKeyRingCredentialSource(std::shared_ptr<CredentialKeyVault> vault, std::shared_ptr<mg::ai::KeyRingSession> session) {
    return [vault, session]() -> std::optional<QString> {
        if (!vault || !session) return std::nullopt;
        const mg::ai::KeyRingLedger ledger = session->snapshot();
        const mg::ai::RingKey* entry = ledger.find(ledger.active);
        if (!entry) return std::nullopt;
        auto key = vault->read(entry->label);
        if (!key || entry->mark.empty()) return key;
        // MG-4882: the very key that would be sent is compared, not only the one the preflight saw.
        std::string text = key->toStdString();
        const bool own = mg::ai::keyHasMark(text, entry->mark);
        mg::ai::wipeString(text);
        if (own) return key;
        key->fill(QChar(u'x'));
        return std::nullopt;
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
    if (!mg::ai::defaultKeyRingRecordAllowed(kKeyRingCredentialPrefix)) return {};  // MG-4741
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/keyring-ledger.json");
}

}  // namespace mg::qt
