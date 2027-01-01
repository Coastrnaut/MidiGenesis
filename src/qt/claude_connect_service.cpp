// MG-587 one-step Claude connect, service layer: the HTTP models port (through the single guarded transport in llm.cpp;
// this file creates no network objects) and the studio commit port (Credential Manager, consent, settings, rollback).
#include "midigenesis/qt/claude_connect_service.h"

#include <QSettings>
#include <QUrl>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

NetworkSettings connectCheckNetwork(const QString& baseUrl) {
    NetworkSettings n;
    if (endpointIsLoopback(baseUrl)) {
        n.mode = NetworkMode::LocalOnly;
        return n;
    }
    n.mode = NetworkMode::ApprovedRemote;
    const QUrl u(baseUrl.trimmed());
    const QUrl official(kAnthropicApiBase);
    const bool isOfficial = u.scheme().compare("https", Qt::CaseInsensitive) == 0 && u.host().compare(official.host(), Qt::CaseInsensitive) == 0 &&
                            u.port(443) == 443;
    if (isOfficial)
        for (const auto& e : knownProviderEntries())
            if (e.host == official.host()) n.allowlist.push_back(e);
    return n;
}

HttpClaudeModelsPort::HttpClaudeModelsPort(ClaudeModelsHttpConfig cfg) : cfg_(std::move(cfg)) {}

bool HttpClaudeModelsPort::isMock() const { return cfg_.transport && cfg_.transportIsMock; }

mg::ai::ModelsPageResponse HttpClaudeModelsPort::fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>& cancel) {
    mg::ai::ModelsPageResponse out;
    const QString secret = QString::fromStdString(key).trimmed();
    if (secret.isEmpty()) {
        out.failure = makeFailure(FailureKind::CredentialMissing, "claude.credential_missing", "no Claude API key was given");
        return out;
    }
    if (cancel.load()) {
        out.failure = makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
        return out;
    }
    QString base = cfg_.baseUrl.trimmed();
    while (base.endsWith('/')) base.chop(1);
    GuardedHttpRequest hr;
    hr.url = base + "/v1/models?" + QString::fromStdString(mg::ai::modelsPageQuery(afterId));
    hr.method = "GET";
    hr.network = connectCheckNetwork(cfg_.baseUrl);
    hr.liveNetwork = cfg_.liveNetwork ? cfg_.liveNetwork
                     : endpointIsLoopback(cfg_.baseUrl) ? NetworkSettingsSource{}
                                                       : offlineStopsSource(QString(), hr.network);  // MG-4227
    hr.timeoutMs = cfg_.timeoutMs > 0 ? std::min(cfg_.timeoutMs, kConnectModelsTimeoutMs) : kConnectModelsTimeoutMs;
    hr.maxResponseBytes = kConnectModelsMaxBytes;
    hr.resolver = cfg_.resolver;
    hr.headers = {{"anthropic-version", cfg_.apiVersion.toUtf8()}, {"authorization", "Bearer " + secret.toUtf8()}, {"accept", "application/json"}};
    const auto res = cfg_.transport ? cfg_.transport(hr, cancel) : guardedPostJson(hr, cancel);
    hr.headers.clear();  // the key leaves this function only inside the request that was sent
    auto scrub = [&secret](mg::ai::ProviderFailure f) {
        f.message = redactSecrets(QString::fromStdString(f.message), {secret}).toStdString();
        f.code = redactSecrets(QString::fromStdString(f.code), {secret}).toStdString();
        return f;
    };
    if (auto f = transportFailure(res)) {
        out.failure = scrub(*f);
        return out;
    }
    if (res.status >= 400) {
        auto header = [&](const char* n) {
            auto it = res.headers.find(n);
            return it == res.headers.end() ? QByteArray() : it->second;
        };
        out.failure = scrub(parseMessagesError(res.status, res.body, header("retry-after"), header("x-should-retry")));
        return out;
    }
    if (res.status < 200 || res.status >= 300) {
        out.failure = makeFailure(FailureKind::MalformedResponse, "models.status", "unexpected HTTP status", res.status);
        return out;
    }
    out.body = res.body.toStdString();
    return out;
}

bool isConnectSettingsKey(const QString& key) {
    return key.startsWith("providers/") || key.startsWith("network/") || key.startsWith("providerProfiles/");
}

namespace {

ProviderSettings withModel(ProviderSettings p, const mg::ai::ListedClaudeModel& m) {
    p.provider = ProviderChoice::Claude;
    p.claudeModel = QString::fromStdString(m.id);
    p.claudeEndpoint.clear();  // the official origin
    // MG-4281: the key just entered is the person's choice, also where a key file is loaded.
    if (!p.keyFilePath.isEmpty() || !p.selectedAccount.isEmpty()) p.selectedAccount = QString::fromLatin1(mg::ai::kCredentialManagerAccount);
    return p;
}

std::string permissionNotSaved(const ConsentStore& consent) {  // MG-1302: with the file, so that nobody takes it for the key store
    return "saving the permission to contact Claude failed; try to connect again; file: " + consent.storePath().toStdString();
}

}  // namespace

StudioConnectCommitPort::StudioConnectCommitPort(std::shared_ptr<CredentialStore> store, std::shared_ptr<ConsentStore> consent, QString settingsFile,
                                                 QString credentialTarget)
    : store_(std::move(store)), consent_(std::move(consent)), settingsFile_(std::move(settingsFile)), target_(std::move(credentialTarget)) {}

StudioConnectCommitPort::~StudioConnectCommitPort() = default;

std::unique_ptr<QSettings> StudioConnectCommitPort::open() const {
    return qt::openUserSettings(settingsFile_);
}

ConsentRequest StudioConnectCommitPort::requestFor(const mg::ai::ListedClaudeModel& model) const {
    auto s = open();
    return consentRequestFor(withModel(loadProviderSettings(*s), model));
}

void StudioConnectCommitPort::noteYes() {
    if (consent_) yes_ = consent_->yesNow();
}

Status StudioConnectCommitPort::yesStands(const mg::ai::ListedClaudeModel& model) {
    if (!consent_ || !yes_) return okStatus();
    const ConsentRequest req = requestFor(model);
    if (consent_->savedGrantCounts(req)) return okStatus();  // the newest word is a yes
    const auto standing = yes_->ok() ? consent_->standingSince(req, yes_->value()) : mg::ws::ConsentStanding::InDoubt;
    if (standing == mg::ws::ConsentStanding::Counts) return okStatus();
    if (standing == mg::ws::ConsentStanding::TakenBack) return Status::fail(mg::ai::kConnectConsentWithdrawn, "the consent was withdrawn");
    return Status::fail(mg::ws::kWithdrawalsUnreadable, permissionNotSaved(*consent_));
}

Status StudioConnectCommitPort::beginAttempt() {
    // A new attempt: forget the previous attempt's snapshot and take a fresh one.
    snapshotTaken_ = true;
    keyStoreRefused_ = keyWritten_ = keyTaken_ = false;
    keyMark_.clear();
    settingsWritten_ = sessionNoted_ = false;
    grantedConsent_.reset();
    previousSettings_.clear();
    previousKey_.reset();
    if (!store_) return Status::fail("connect.store_missing", "no credential store is available");
    if (!consent_) return Status::fail("connect.consent_store_missing", "no consent store is available");
    return okStatus();
}

void StudioConnectCommitPort::keepSettings() {
    auto s = open();
    for (const auto& k : s->allKeys())
        if (isConnectSettingsKey(k)) previousSettings_[k] = s->value(k);
    previousRecord_ = storedRecord(*s);
}

Status StudioConnectCommitPort::beginSessionOnly() {
    if (auto s = beginAttempt(); !s.ok()) return s;
    if (!store_->sessionKey()) return ClaudeConnectCommitPort::beginSessionOnly();
    keepSettings();
    sessionNoted_ = !previousRecord_.contains(QLatin1String(kStoredSessionKey));
    const auto r = store_->sessionKey()->setRecord(true);
    return r.ok() ? okStatus() : Status::fail(r.error().code, r.error().message);
}

Status StudioConnectCommitPort::keepForSession(const std::string& key) {
    if (!store_ || !store_->sessionKey()) return ClaudeConnectCommitPort::keepForSession(key);
    const auto r = store_->sessionKey()->keep(QString::fromStdString(key));
    return r.ok() ? okStatus() : Status::fail(r.error().code, r.error().message);
}

Status StudioConnectCommitPort::storedKeyEntered() {
    if (!store_ || !store_->sessionKey()) return okStatus();
    const auto r = store_->sessionKey()->confirmStoredKey();
    return r.ok() ? okStatus() : Status::fail(r.error().code, r.error().message);
}

Status StudioConnectCommitPort::storeKey(const std::string& key) {
    if (auto s = beginAttempt(); !s.ok()) return s;
    keyStoreRefused_ = true;  // until the store has taken the key
    previousKey_ = store_->read(target_);
    if (!previousKey_) {  // MG-4855: "can't be read" is not "nothing stored": this attempt would replace, and a later failure delete, a key
        const auto there = store_->holds(target_);
        if (!there.ok() && there.error().code != "cred.unsupported")
            return Status::fail(there.error().code, "this computer's key store can't be read right now, so an earlier key could be lost; unlock the key store if it is locked, and try to connect again (" + there.error().message + ")");
        if (there.ok() && there.value())
            return Status::fail("cred.unreadable", "something that can't be read is stored in the place of the Claude key. A failed connect couldn't put it back, so nothing was changed. Remove the stored key first.");
    }
    keepSettings();
    if (const auto usable = validateClaudeApiKey(QString::fromStdString(key)); usable.ok()) keyMark_ = mg::ai::makeKeyMark(usable.value().toStdString());
    keyWritten_ = true;  // MG-4855: before the write, because a store can take the key and still report a failure
    auto w = writeClaudeKey(*store_, target_, QString::fromStdString(key));
    if (!w.ok()) return Status::fail(w.error().code, w.error().message);
    keyTaken_ = true;
    keyStoreRefused_ = false;
    return okStatus();
}

Status StudioConnectCommitPort::recordConsent(const mg::ai::ListedClaudeModel& model) {
    if (!consent_) return Status::fail("connect.consent_store_missing", "no consent store is available");
    auto idCheck = validateModelId(QString::fromStdString(model.id));
    if (!idCheck.ok()) return Status::fail(idCheck.error().code, idCheck.error().message);
    const ConsentRequest req = requestFor(model);
    if (!consent_->savedGrantCounts(req)) {  // a new grant would replace a saved one, and rollback could not bring it back
        if (yes_ && !yes_->ok()) return yesStands(model);  // MG-5303: the moment of the press isn't known: no new permission from it
        grantedConsent_ = req;  // MG-4855: also a grant whose saving is reported as failed can be stored; rollback takes it back
        consent_->grant(req, ConsentScope::Persistent, yes_ ? std::optional(yes_->value()) : std::nullopt);
        if (const QString e = consent_->lastError(); !e.isEmpty())
            return Status::fail(e.toStdString(), permissionNotSaved(*consent_));
        if (yes_ && !consent_->savedGrantCounts(req)) {  // MG-5303: a withdrawal came since the look before the key
            const Status why = yesStands(model);
            return why.ok() ? Status::fail("ws.consent.store_io", permissionNotSaved(*consent_)) : why;
        }
    }
    return okStatus();
}

Status StudioConnectCommitPort::applyProfile(const mg::ai::ListedClaudeModel& model) {
    auto idCheck = validateModelId(QString::fromStdString(model.id));
    if (!idCheck.ok()) return Status::fail(idCheck.error().code, idCheck.error().message);
    lastNotices_.clear();
    {
        auto s = open();
        settingsWritten_ = true;
        ProviderSettings p = withModel(loadProviderSettings(*s), model);
        if (keptModels_) {  // MG-2576: the reopen check compares the saved model with this list
            p.claudeHasKeptList = true;
            p.claudeKeptModels = *keptModels_;
        }
        saveProviderSettings(*s, p);
        s->sync();
    }
    // MG-588: derive the output limit, timeout, request cap, effort and the session budget from the model's own metadata
    // (documented family table or defaults where it is silent), with the person's saved overrides re-validated.
    ProviderParameterStore params(settingsFile_);
    auto derived = params.deriveAndApply(mg::ai::metadataFromListedModel(model));
    if (!derived.ok()) return Status::fail(derived.error().code, derived.error().message);
    lastNotices_ = derived.value().notices;
    auto s = open();
    const ProviderSettings p = loadProviderSettings(*s);
    auto profile = profileFromSettings(p);
    if (!profile.ok()) return Status::fail(profile.error().code, profile.error().message);
    auto reg = loadProviderProfiles(*s);
    if (auto added = reg.add(profile.value()); !added.ok()) return Status::fail(added.error().code, added.error().message);
    NetworkSettings n = loadNetworkSettings(*s);
    n.mode = NetworkMode::ApprovedRemote;
    const QUrl official(kAnthropicApiBase);
    bool listed = false;
    for (const auto& e : n.allowlist) listed = listed || (e.host.compare(official.host(), Qt::CaseInsensitive) == 0 && e.port == 443);
    if (!listed)
        for (const auto& e : knownProviderEntries())
            if (e.host == official.host()) n.allowlist.push_back(e);
    saveNetworkSettings(*s, n);
    saveProviderProfiles(*s, reg);
    s->sync();
    if (s->status() != QSettings::NoError) return Status::fail("connect.settings_write", "the provider settings could not be written; file: " + s->fileName().toStdString());
    return okStatus();
}

void StudioConnectCommitPort::keepModelList(const std::vector<mg::ai::ListedClaudeModel>& models) { keptModels_ = models; }

std::string StudioConnectCommitPort::pinnedModel() const {
    auto s = open();
    return loadProviderSettings(*s).claudePinnedModel.toStdString();
}

std::vector<std::string> StudioConnectCommitPort::notices() const {
    std::vector<std::string> out;
    for (const auto& n : lastNotices_) out.push_back(n.toStdString());
    return out;
}

Status StudioConnectCommitPort::rollback() {
    if (!snapshotTaken_) return okStatus();
    std::string left;  // MG-4855: what is not as it was, in the person's words
    const auto say = [&left](const char* what) { left += (left.empty() ? "" : "; ") + std::string(what); };
    if (grantedConsent_ && consent_) {
        consent_->undoGrant(*grantedConsent_);  // MG-4365: the program's own undo is no withdrawal
        if (!consent_->lastError().isEmpty()) say("the permission to contact Claude may have been saved; to take it back, press Revoke all in the Provider studio");
    }
    grantedConsent_.reset();
    if (settingsWritten_) {
        auto s = open();
        for (const auto& k : s->allKeys())
            if (isConnectSettingsKey(k) && !previousSettings_.count(k)) s->remove(k);
        for (const auto& [k, v] : previousSettings_) s->setValue(k, v);
        setStoredRecord(*s, previousRecord_ + (sessionNoted_ ? QStringList{QLatin1String(kStoredSessionKey)} : QStringList()));  // MG-4379: a mode the connection had set first is "never chosen" again
        s->sync();
        if (s->status() != QSettings::NoError) say("the earlier AI settings could not be written back; check the provider, the model and the network mode");
    }
    settingsWritten_ = false;
    if (keyWritten_ && store_) {
        // What the store holds counts, not what it answered. The entry is changed only while it holds this attempt's key: another
        // window or program can have stored or removed one meanwhile (between this look and the change there is still a moment).
        const auto found = store_->read(target_);
        const auto held = found ? Result<bool>(true) : store_->holds(target_);
        const bool nothingThere = !found && (held.ok() ? !held.value() : held.error().code == "cred.unsupported");
        const bool ours = found && mg::ai::keyHasMark(found->toStdString(), keyMark_);
        if (found && !ours && found != previousKey_) {
            say("a different Claude key is stored now, probably by another window or program, and it was left in place; to use another one, enter it in the AI settings");
        } else if (nothingThere && previousKey_ && keyTaken_) {
            say("no Claude key is stored any more (another window or program may have removed it), so your earlier key was not put back; enter the key you want to use again");
        } else if (previousKey_ && found != previousKey_) {
            if (ours || nothingThere) noteKeyChange(target_), (void)store_->write(target_, *previousKey_);  // MG-4060: puts the previous value back, no new key
            if (const auto now = store_->read(target_); now != previousKey_) {
                const auto there = store_->holds(target_);
                if (now && mg::ai::keyHasMark(now->toStdString(), keyMark_))
                    say("your earlier Claude key could not be put back; the key you just entered is still stored; enter the key you want to use again");
                else if (now) say("your earlier Claude key could not be put back, and another key is stored instead; enter the key you want to use again");
                else if (there.ok() && !there.value())
                    say("your earlier Claude key could not be put back, and no Claude key is stored now; enter the key you want to use again");
                else
                    say("it is not known which Claude key is stored now, because the key store can't be read; enter the key you want to use again");
            }
        } else if (!previousKey_ && !nothingThere) {
            if (ours) noteKeyChange(target_), (void)store_->remove(target_);
            const auto there = store_->holds(target_);
            if (there.ok() ? there.value() : there.error().code != "cred.unsupported")
                say("the key you just entered could not be deleted and may still be stored; remove the stored key in the AI settings");
        }
    }
    // MG-1302: last, and only when the rest is as it was. A record that stays costs one question before a stored key is used.
    if (sessionNoted_ && left.empty() && store_ && store_->sessionKey()) (void)store_->sessionKey()->setRecord(false);
    sessionNoted_ = false;
    keyWritten_ = keyTaken_ = false;
    keyMark_.clear();
    previousKey_.reset();
    snapshotTaken_ = false;
    return left.empty() ? okStatus() : Status::fail("connect.not_put_back", left);
}

}  // namespace mg::qt
