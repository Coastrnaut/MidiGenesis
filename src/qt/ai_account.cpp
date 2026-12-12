// MG-591 AI key and account management (see the header). No network objects; the credential store is the only place a
// key is written.
#include "midigenesis/qt/ai_account.h"

#include <QUrl>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/lmstudio_log.h"
#include "midigenesis/qt/localserver.h"

namespace mg::qt {

QString keyStateText(KeyState s) {
    switch (s) {
        case KeyState::None: return QStringLiteral("No Claude key is stored. Claude stays off until you add one.");
        case KeyState::Stored: return QStringLiteral("A Claude key is stored in Windows Credential Manager. It is never shown.");
        case KeyState::Invalid: return QStringLiteral("The stored Claude key is not in a valid format. Replace or remove it.");
    }
    return {};
}

AiAccountService::AiAccountService(std::shared_ptr<CredentialStore> store, QString target)
    : store_(store ? std::move(store) : makePlatformCredentialStore()), target_(std::move(target)) {}

KeyState AiAccountService::keyState() const {
    const auto v = store_->read(target_);
    if (!v || v->isEmpty()) return KeyState::None;
    return validateApiKey(*v).ok() ? KeyState::Stored : KeyState::Invalid;
}

QString AiAccountService::backendName() const { return store_->backendName(); }

Result<bool> AiAccountService::replaceKey(const QString& key) {
    auto v = validateApiKey(key);
    if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
    mg::ai::registerSessionSecret(v.value().toStdString());
    auto w = store_->write(target_, v.value());
    if (!w.ok())
        return Result<bool>::fail("cred.write", redactSecrets(QString::fromStdString(w.error().message), {v.value()}).toStdString());
    return true;
}

KeyTestResult AiAccountService::testKey(const KeyTester& tester) const {
    const auto v = store_->read(target_);
    if (!v || v->isEmpty()) return {false, QStringLiteral("key.missing"), QStringLiteral("No Claude key is stored; add one first.")};
    if (!validateApiKey(*v).ok())
        return {false, QStringLiteral("key.invalid_format"), QStringLiteral("The stored key is not in a valid format; replace it.")};
    if (!tester)
        return {false, QStringLiteral("key.no_tester"),
                QStringLiteral("The key check with Claude is not available in this build; the key is stored but untested.")};
    KeyTestResult r = tester(*v);
    r.message = redactSecrets(r.message, {*v});
    r.code = redactSecrets(r.code, {*v});
    return r;
}

Result<bool> AiAccountService::removeKey() {
    const bool had = store_->read(target_).has_value();
    auto r = store_->remove(target_);
    if (store_->read(target_).has_value())
        return Result<bool>::fail("cred.remove_failed", "the stored key is still present after the delete; remove it in Windows Credential Manager");
    if (!r.ok() && had) return Result<bool>::fail("cred.remove_failed", r.error().message);
    return had;
}

ProviderSettings AiAccountService::removeLocalConnection(ProviderSettings s, bool* tokenDeleted) {
    bool deleted = false;
    if (!s.localEndpoint.trimmed().isEmpty()) {
        const QString target = compatibleTokenTarget(s.localEndpoint.trimmed());
        const bool had = store_->read(target).has_value();
        (void)store_->remove(target);
        deleted = had && !store_->read(target).has_value();
    }
    if (s.provider == ProviderChoice::LocalCompatible) s.provider = ProviderChoice::Offline;
    s.localEndpoint.clear();
    s.localModel.clear();
    s.local = LocalModelSettings{};
    if (tokenDeleted) *tokenDeleted = deleted;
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
    auto lv = validateLocalModelSettings(local, s.limits.maxOutputTokens);
    if (!lv.ok()) return Result<ProviderSettings>::fail(lv.error().code, lv.error().message);
    s.localEndpoint = url;
    s.localModel = id.value();
    s.local = local;
    return s;
}

mg::ai::PrivacySummaryInput privacyInputFor(const ProviderSettings& s, const mg::ai::PrivacyPolicy& policy, bool transcriptsStored) {
    mg::ai::PrivacySummaryInput in;
    in.policy = policy;
    in.transcriptsStored = transcriptsStored;
    in.statisticsOnlyRoleTools = s.statisticsOnly;  // MG-1227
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
