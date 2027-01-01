// MG-591 AI key and account management (see the header). No network objects; the credential store is the only place a
// key is written.
#include "midigenesis/qt/ai_account.h"

#include <QDateTime>
#include <QUrl>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/auditstore.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/lmstudio_log.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::qt {

QString keyStateText(KeyState s) {
    switch (s) {
        case KeyState::None: return QStringLiteral("No Claude key is stored. Claude stays off until you add one.");
        case KeyState::Stored: return keyStoreWords(QStringLiteral("A Claude key is stored in Windows Credential Manager. It is never shown."));
        case KeyState::Invalid: return QStringLiteral("The stored value is not a usable Claude key and is never sent. Replace or remove it.");
        case KeyState::Unreadable:
            return QStringLiteral("This computer's key store can't be read right now, so MidiGenesis can't tell whether a Claude key is stored. No stored key is used until the key store can be read. Unlock the key store if it is locked, and try again.");
        case KeyState::SessionOnly: return QString::fromLatin1(mg::ai::kSessionOnlyKeyText);
        case KeyState::NotConfirmed: {
            const QString text = QString::fromLatin1(kKeyNotConfirmedText);
            return text.left(1).toUpper() + text.mid(1) + QLatin1Char('.');
        }
    }
    return {};
}

AiAccountService::AiAccountService(std::shared_ptr<CredentialStore> store, QString target)
    : store_(store ? std::move(store) : makePlatformCredentialStore()), target_(std::move(target)) {}

KeyState AiAccountService::keyState() const {
    if (target_ == QLatin1String(kClaudeCredentialTarget) && store_->sessionKey() && store_->sessionKey()->held()) return KeyState::SessionOnly;
    const auto v = readClaudeKey(*store_, target_);
    if (!v.ok() && v.error().code == kKeyNotConfirmedCode) return KeyState::NotConfirmed;
    if (v.ok()) return KeyState::Stored;
    if (v.error().code == kKeyStoreUnreadableCode) return KeyState::Unreadable;
    return v.error().code == "cred.none" ? KeyState::None : KeyState::Invalid;
}

QString AiAccountService::backendName() const { return store_->backendName(); }

Result<bool> AiAccountService::replaceKey(const QString& key) {
    return enterClaudeKey(*store_, target_, key);
}

bool AiAccountService::forgetSessionKey() { return store_->sessionKey() && store_->sessionKey()->forget(); }

Result<bool> AiAccountService::confirmStoredKey() { return store_->sessionKey() ? store_->sessionKey()->confirmStoredKey() : Result<bool>(true); }

KeyTestResult AiAccountService::testKey(const KeyTester& tester) const {
    KeyTestResult r = checkStoredKey(tester);
    recordKeyCheck(r);
    return r;
}

std::vector<KeyCheckEntry> AiAccountService::keyCheckEntries() const {
    std::lock_guard<std::mutex> lock(checksMutex_);
    return checks_;
}

void AiAccountService::setKeyCheckAudit(std::shared_ptr<AuditStore> store, bool encrypt) {
    std::lock_guard<std::mutex> lock(checksMutex_);
    checkAudit_ = std::move(store);
    encryptCheckAudit_ = encrypt;
}

// MG-1367 AC-3: the time, the provider kind, the code and the HTTP status; the key and the message are left out.
void AiAccountService::recordKeyCheck(const KeyTestResult& result) const {
    const QDateTime now = QDateTime::currentDateTimeUtc();
    KeyCheckEntry entry{now.toString(Qt::ISODateWithMs), QStringLiteral("claude"), result.code, result.httpStatus, false};
    std::lock_guard<std::mutex> lock(checksMutex_);
    if (checkAudit_) {
        mg::ai::SessionAudit audit;
        audit.sessionId = "key-check-" + now.toString(QStringLiteral("yyyyMMdd'T'HHmmsszzz'Z'")).toStdString();
        audit.createdUtc = entry.utc.toStdString();
        mg::ai::AuditRecord record;
        record.seq = 1;
        record.provider = record.providerKind = entry.providerKind.toStdString();
        if (!result.ok) record.failureCode = entry.code.toStdString();
        record.failureStatus = entry.httpStatus;
        audit.records.push_back(std::move(record));
        const auto written = checkAudit_->save(audit, encryptCheckAudit_);
        entry.saved = written.ok() && written.value();
    }
    if (checks_.size() == kMaxKeyCheckEntries) checks_.erase(checks_.begin());
    checks_.push_back(std::move(entry));
}

KeyTestResult AiAccountService::checkStoredKey(const KeyTester& tester) const {
    const auto v = readClaudeKey(*store_, target_);
    if (!v.ok() && v.error().code == "cred.none")
        return {false, QStringLiteral("key.missing"), QStringLiteral("No Claude key is stored; add one first.")};
    if (!v.ok() && v.error().code == kKeyStoreUnreadableCode)
        return {false, QStringLiteral("key.unreadable"), keyStateText(KeyState::Unreadable)};
    if (!v.ok() && v.error().code == kKeyNotConfirmedCode)
        return {false, QStringLiteral("key.not_confirmed"), keyStateText(KeyState::NotConfirmed)};
    if (!v.ok())
        return {false, QStringLiteral("key.invalid_format"),
                QStringLiteral("The stored key is not usable (%1); nothing was sent. Replace or remove it.").arg(QString::fromStdString(v.error().message))};
    if (!tester)
        return {false, QStringLiteral("key.no_tester"),
                QStringLiteral("The key check with Claude is not available in this build; the key is stored but untested.")};
    KeyTestResult r = tester(v.value());
    r.message = redactSecrets(r.message, {v.value()});
    r.code = redactSecrets(r.code, {v.value()});
    return r;
}

Result<bool> AiAccountService::removeKey() {
    // MG-4855: a stored value that can't be read out counts as stored, before the delete and after it.
    const auto stored = [this]() -> Result<bool> {
        if (store_->read(target_).has_value()) return true;
        const auto held = store_->holds(target_);
        return !held.ok() && held.error().code == "cred.unsupported" ? Result<bool>(false) : held;
    };
    const auto before = stored();
    noteKeyChange(target_);
    auto r = store_->remove(target_);
    if (!r.ok() && r.error().code == mg::ai::kCredentialRefusedCode) return r;  // MG-4741: a refused read looked like "no key"
    const auto after = stored();
    if (after.ok() && after.value())
        return Result<bool>::fail("cred.remove_failed", keyStoreWords(QStringLiteral("the stored key is still present after the delete; remove it in Windows Credential Manager")).toStdString());
    if ((r.ok() && r.value()) || (before.ok() && before.value() && after.ok())) return true;  // it said so, or the key was there and is gone
    if (!r.ok()) return Result<bool>::fail("cred.remove_failed", r.error().message);  // MG-4823: also when a locked store cannot be read
    if (!after.ok()) return Result<bool>::fail(kKeyStoreUnreadableCode, keyStoreUnreadableText(after.error().message));  // it deleted nothing and can't say what it holds
    return false;
}

// MG-4613: each target deleted and read back; StillStored when one of them is left or can't be deleted.
TokenRemoval AiAccountService::removeTokens(const QStringList& targets) {
    bool deleted = false, left = false;
    for (const QString& target : targets) {
        const bool had = store_->read(target).has_value();
        const auto removed = store_->remove(target);
        if (!removed.ok() || store_->read(target).has_value()) left = true;
        else if (had || removed.value()) deleted = true;
    }
    return left ? TokenRemoval::StillStored : deleted ? TokenRemoval::Deleted : TokenRemoval::None;
}

ProviderSettings AiAccountService::removeLocalConnection(ProviderSettings s, TokenRemoval* token) {
    const TokenRemoval outcome = s.localEndpoint.trimmed().isEmpty() ? TokenRemoval::None : removeTokens(compatibleTokenTargets(s.localEndpoint.trimmed()));
    if (token) *token = outcome;
    if (s.provider == ProviderChoice::LocalCompatible) s.provider = ProviderChoice::Offline;
    if (outcome == TokenRemoval::StillStored) return s;
    s.localEndpoint.clear();
    s.localModel.clear();
    s.local = LocalModelSettings{};
    return s;
}

Result<ProviderSettings> AiAccountService::updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model, int contextTokens) const {
    const QString url = endpoint.trimmed();
    if (auto v = validateLoopbackUrl(url); !v.ok())
        return Result<ProviderSettings>::fail("local.endpoint", "the local server address must be on this computer (127.0.0.1, ::1 or localhost)");
    auto id = validateModelId(model);
    if (!id.ok()) return Result<ProviderSettings>::fail(id.error().code, id.error().message);
    LocalModelSettings local = s.local;
    local.contextTokens = contextTokens;
    if (url != s.localEndpoint.trimmed()) local.supportsGrammar = false;  // MG-1254: stated about the old server
    // MG-4430: a stored context length that a later output limit does not fit does not stop the save of another field.
    auto lv = contextTokens == s.local.contextTokens ? Result<LocalModelSettings>(local) : validateLocalModelSettings(local, s.limits.maxOutputTokens);
    if (!lv.ok()) return Result<ProviderSettings>::fail(lv.error().code, lv.error().message);
    s.localEndpoint = url;
    s.localModel = id.value();
    s.local = local;
    return s;
}

Result<LocalConnectionSave> AiAccountService::updateLocalConnection(ProviderSettings s, const QString& endpoint, const QString& model,
                                                                    int contextTokens, std::optional<QString> token) {
    const ProviderSettings old = s;
    const QString oldUrl = s.localEndpoint.trimmed();
    auto saved = updateLocalConnection(std::move(s), endpoint, model, contextTokens);
    if (!saved.ok()) return Result<LocalConnectionSave>::fail(saved.error().code, saved.error().message);
    LocalConnectionSave out;
    out.settings = saved.value();
    const QString newUrl = out.settings.localEndpoint;
    const QString oldTarget = oldUrl.isEmpty() ? QString() : compatibleTokenTarget(oldUrl), newTarget = compatibleTokenTarget(newUrl);
    const bool moved = !oldUrl.isEmpty() && oldTarget != newTarget;
    if (token && !token->trimmed().isEmpty()) {  // the new token first: until it is stored, the old one is the only one
        auto w = writeCompatibleToken(*store_, newUrl, *token);
        if (!w.ok()) {
            out.tokenRefusal = w.error().code;
            if (moved) {
                out.settings = old;
                out.oldConnectionKept = true;
            }
            return out;
        }
        out.tokenStored = true;
    }
    const QStringList here = compatibleTokenTargets(newUrl);
    if (out.tokenStored) {  // the same server under another spelling: the new token replaces that one
        QStringList others = here;
        others.removeAll(newTarget);
        if (removeTokens(others) == TokenRemoval::StillStored) out.tokenLeftFor = newTarget;
    }
    if (moved && !here.contains(oldTarget)) {  // another server
        const TokenRemoval r = removeTokens(compatibleTokenTargets(oldUrl));
        if (r == TokenRemoval::Deleted) out.tokenRemovedFor = oldTarget;
        else if (r == TokenRemoval::StillStored) out.tokenLeftFor = oldTarget;
    }
    return out;
}

bool AiAccountService::hasLocalToken(const ProviderSettings& s) const {
    if (s.localEndpoint.trimmed().isEmpty()) return false;
    const auto v = store_->read(compatibleTokenTarget(s.localEndpoint.trimmed()));
    return v && !v->trimmed().isEmpty();
}

mg::ai::PrivacySummaryInput privacyInputFor(const ProviderSettings& s, const mg::ai::PrivacyPolicy& policy, bool transcriptsStored) {
    mg::ai::PrivacySummaryInput in;
    in.policy = policy;
    in.transcriptsStored = transcriptsStored;
    switch (s.provider) {
        case ProviderChoice::Claude: {
            in.provider = mg::ai::ProviderKind::Claude;
            in.remote = true;
            const QUrl u(s.claudeEndpoint.trimmed().isEmpty() ? QString::fromLatin1(kAnthropicApiBase) : s.claudeEndpoint.trimmed());
            in.destination = u.host().toStdString();
            in.model = s.claudeModel.toStdString();
            break;
        }
        case ProviderChoice::LocalCompatible: {
            in.provider = mg::ai::ProviderKind::LocalCompatible;
            in.remote = !endpointIsLoopback(s.localEndpoint);
            const QUrl u(s.localEndpoint.trimmed());
            in.destination = (u.port() > 0 ? QStringLiteral("%1:%2").arg(u.host()).arg(u.port()) : u.host()).toStdString();
            in.model = s.localModel.toStdString();
            in.localServerLog = probeLmStudioPromptLogSetting().setting;  // read-only; Unknown when not readable
            break;
        }
        case ProviderChoice::Offline: in.provider = mg::ai::ProviderKind::Offline; break;
    }
    return in;
}

}  // namespace mg::qt
