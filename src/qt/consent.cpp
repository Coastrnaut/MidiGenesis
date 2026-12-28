// MG-171 network consent: per-destination grants (session or persistent), consent-gated provider, revocable queue.
#include "midigenesis/qt/consent.h"

#include <algorithm>

#include <QCryptographicHash>
#include <QSettings>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

QStringList defaultDataCategories() {
    return {QStringLiteral("Your request text (prompt)"),
            QStringLiteral("A symbolic summary of the composition (sections, chords, notes; no audio)"),
            QStringLiteral("Names and schemas of the MidiGenesis tools the model may call")};
}

QStringList localServerDataCategories() {
    QStringList c = defaultDataCategories();
    c << QStringLiteral("Also: ") + QString::fromStdString(mg::ai::localCriticContentText());
    return c;
}

QString consentKey(const ConsentRequest& r) { return r.providerName + "|" + r.destination + "|" + r.model; }

QString describeConsentRequest(const ConsentRequest& r) {
    QString s = QStringLiteral("Destination: %1\n").arg(r.destination);
    // MG-2334: a server on another computer says so, and whether the request travels unencrypted.
    if (r.otherComputer) s += QStringLiteral("Where: another computer on your local network (%1)\n").arg(hostAndPort(r.destination));
    if (r.unencrypted) s += QStringLiteral("Sent unencrypted over your local network: other devices on it could read it.\n");
    s += QStringLiteral("Provider: %1\nModel: %2\nData sent: %3\n").arg(r.providerName, r.model, r.dataCategories.join("; "));
    for (const QString& line : r.outboundFields) s += line + "\n";  // MG-2528
    s += QStringLiteral("A song with a part marked private is never sent.\n");  // MG-4342
    s += QStringLiteral("Limits: up to %1 output tokens per request").arg(r.maxOutputTokensPerRequest);
    s += r.maxRequestsPerSession > 0 ? QStringLiteral(", %1 requests per session").arg(r.maxRequestsPerSession) : QStringLiteral(", no per-session request limit");
    if (!r.costNote.isEmpty()) s += "\nCost: " + r.costNote;
    if (!r.localServerLogNote.isEmpty()) s += "\nLocal server log: " + r.localServerLogNote;
    return s;
}

namespace {
QString settingsKeyFor(const QString& consent) {
    return "consent/" + QString::fromLatin1(QCryptographicHash::hash(consent.toUtf8(), QCryptographicHash::Sha256).toHex().left(32));
}
std::unique_ptr<QSettings> open(const QString& file) {
    return qt::openUserSettings(file);
}
}  // namespace

ConsentStore::ConsentStore(QString settingsFile) : settingsFile_(std::move(settingsFile)) {
    shared_ = std::make_unique<mg::ws::ConsentStoreFile>(mg::ws::resolveConsentStorePath(settingsFile_.toStdString()));
    importLegacy();
}

QString ConsentStore::storePath() const { return QString::fromStdWString(shared_->path().wstring()); }

namespace {
struct KeyParts {
    std::string provider, destination, model;
};
KeyParts partsOf(const ConsentRequest& r) { return {r.providerName.toStdString(), r.destination.toStdString(), r.model.toStdString()}; }
}  // namespace

// MG-896: legacy persistent grants (settings consent/<hash> = provider|destination|model) are imported once.
void ConsentStore::importLegacy() {
    auto s = open(settingsFile_);
    s->beginGroup("consent");
    const QStringList keys = s->childKeys();
    std::vector<std::pair<QString, QString>> legacy;
    for (const auto& k : keys) legacy.emplace_back(k, s->value(k).toString());
    s->endGroup();
    for (const auto& [hashKey, value] : legacy) {
        const QStringList parts = value.split('|');
        if (parts.size() != 3 || parts[0].isEmpty() || parts[1].isEmpty()) continue;           // damaged: never consent
        if (settingsKeyFor(value) != "consent/" + hashKey) continue;                          // key does not match its value
        const std::string marker = "settings:consent/" + hashKey.toStdString();
        auto st = shared_->recordProvider(parts[0].toStdString(), parts[1].toStdString(), parts[2].toStdString(), "studio",
                                          mg::ws::utcNow(), "imported", marker, mg::ws::kFirstConsentTextVersion);
        if (!st.ok()) lastError_ = QString::fromStdString(st.error().code);
    }
}

ConsentScope ConsentStore::grantFor(const ConsentRequest& r) const {
    const QString key = consentKey(r);
    const bool imported = !r.importedOrigin.isEmpty();
    if (auto it = session_.find(key); it != session_.end()) {
        // MG-2530: imported material needs the rights confirmation given with the session grant.
        mg::ws::ConsentGrant g;
        if (auto rt = sessionRights_.find(key); rt != sessionRights_.end() && rt->second) g.rights = mg::ws::kConsentRightsStatement;
        if (mg::ws::consentCoversMaterial(g, imported)) return it->second;
    }
    const auto p = partsOf(r);
    auto g = shared_->findProvider(p.provider, p.destination, p.model, r.textVersion);
    if (!g.ok() || !g.value()) return ConsentScope::None;  // a damaged store is not consent
    return mg::ws::consentCoversMaterial(*g.value(), imported) ? ConsentScope::Persistent : ConsentScope::None;
}

void ConsentStore::grant(const ConsentRequest& r, ConsentScope scope) {
    const QString key = consentKey(r);
    if (scope == ConsentScope::None) { revoke(r); return; }
    // MG-2530: the rights confirmation is recorded only for imported material the person confirmed; a grant without it
    // replaces an earlier confirmed grant whole (fail closed).
    const bool rights = !r.importedOrigin.isEmpty() && r.rightsConfirmed;
    if (scope == ConsentScope::Session) {
        session_[key] = ConsentScope::Session;
        sessionRights_[key] = rights;
        return;
    }
    session_.erase(key);
    sessionRights_.erase(key);
    const auto p = partsOf(r);
    // only the destination/provider/model identity and the rights statement id, never secrets
    auto st = shared_->recordProvider(p.provider, p.destination, p.model, "studio", mg::ws::utcNow(), "recorded", {}, r.textVersion,
                                      rights ? mg::ws::kConsentRightsStatement : "");
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
}

void ConsentStore::revoke(const ConsentRequest& r) {
    const QString key = consentKey(r);
    session_.erase(key);
    sessionRights_.erase(key);
    const auto p = partsOf(r);
    auto st = shared_->revokeProvider(p.provider, p.destination, p.model);
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
    auto s = open(settingsFile_);
    s->remove(settingsKeyFor(key));  // an older build must not honour a revoked grant either
    s->sync();
    notify(key);
}

void ConsentStore::revokeAll() {
    std::vector<QString> keys;
    for (const auto& [k, v] : session_) keys.push_back(k);
    session_.clear();
    sessionRights_.clear();
    if (auto pg = shared_->providerGrants(); pg.ok())
        for (const auto& g : pg.value())
            keys.push_back(QString::fromStdString(g.provider + "|" + g.destination + "|" + g.model));
    auto st = shared_->revokeAll();
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
    auto s = open(settingsFile_);
    s->beginGroup("consent");
    for (const auto& k : s->childKeys()) keys.push_back(s->value(k).toString());
    s->remove("");
    s->endGroup();
    s->sync();
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    for (const auto& k : keys) notify(k);
}

// MG-4218 FR-008: no window asks this today. The studio window checks provider consents, which belong to the person and not to a
// song; a later caller in the window that checks a song consent must use this function with the song's folder.
bool ConsentStore::songGrant(mg::ws::WorkspaceService& song, const QString& scope, const QString& songFolder) {
    if (songFolder.isEmpty()) {  // MG-4218: the folder is required (an empty place would match a copy)
        lastError_ = QStringLiteral("ws.consent.place_required");
        return false;
    }
    auto place = mg::ws::songPlaceOf(songFolder.toUtf8().toStdString());  // MG-4218
    if (!place.ok()) {
        lastError_ = QString::fromStdString(place.error().code);
        return false;
    }
    if (!place.value().known()) {  // a folder without the song's database file has no place
        lastError_ = QStringLiteral("ws.consent.place_required");
        return false;
    }
    auto g = mg::ws::findSongConsent(*shared_, song, scope.toStdString(), !song.readOnly(), mg::ws::utcNow(), place.value());
    if (!g.ok()) {
        lastError_ = QString::fromStdString(g.error().code);
        return false;
    }
    return g.value().has_value();
}

bool ConsentStore::songGrantInMemory(mg::ws::WorkspaceService& song, const QString& scope) {
    auto g = mg::ws::findSongConsent(*shared_, song, scope.toStdString(), !song.readOnly(), mg::ws::utcNow(), {});
    if (!g.ok()) {
        lastError_ = QString::fromStdString(g.error().code);
        return false;
    }
    return g.value().has_value();
}

mg::Status ConsentStore::recordRightsAnswer(mg::ws::WorkspaceService& song, const std::string& origin, bool yes) {
    auto st = mg::ws::recordRightsAnswer(*shared_, song, origin, yes, "studio", mg::ws::utcNow());
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
    return st;
}

std::optional<bool> ConsentStore::rightsAnswer(mg::ws::WorkspaceService& song, const std::string& origin) {
    auto r = mg::ws::findRightsAnswer(*shared_, song, origin);
    lastError_ = r.ok() ? QString() : QString::fromStdString(r.error().code);
    if (!r.ok() || !r.value()) return std::nullopt;
    return r.value()->yes;
}

int ConsentStore::addRevocationListener(std::function<void(const QString&)> fn) {
    const int id = nextListener_++;
    listeners_[id] = std::move(fn);
    return id;
}
void ConsentStore::removeRevocationListener(int id) { listeners_.erase(id); }
void ConsentStore::notify(const QString& key) {
    auto copy = listeners_;
    for (auto& [id, fn] : copy) fn(key);
}

ConsentCheck consentCheckFor(ConsentStore& store, ConsentRequest request) {
    return [&store, request = std::move(request)] { return store.grantFor(request) != ConsentScope::None; };
}

ConsentGatedProvider::ConsentGatedProvider(mg::ai::ModelProvider& inner, ConsentStore& store, ConsentRequest request, bool alwaysRequire)
    : inner_(inner), store_(store), request_(std::move(request)), alwaysRequire_(alwaysRequire) {
    const QString mine = consentKey(request_);
    listener_ = store_.addRevocationListener([this, mine](const QString& key) {
        if (key != mine) return;
        revoked_ = true;
        inner_.cancel();  // aborts the request in flight (the transports poll their cancel flag)
    });
}
ConsentGatedProvider::~ConsentGatedProvider() { store_.removeRevocationListener(listener_); }

mg::ai::StructuredResponse ConsentGatedProvider::send(const mg::ai::StructuredRequest& req) {
    using namespace mg::ai;
    if (alwaysRequire_ || inner_.capabilities().requiresConsent) {
        if (revoked_) return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, "consent.revoked", "consent was revoked; nothing was sent"));
        // MG-4036: a network grant is never a rights confirmation; imported material needs its song's confirmation.
        if (!sendrights::checkRequest(req.material).ok())
            return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, "consent.rights_required",
                                                      "you have not confirmed you may send this imported song to " +
                                                          request_.destination.toStdString() + "; nothing was sent"));
        if (store_.grantFor(request_) == ConsentScope::None) {
            // MG-2530: a grant exists but does not record the person's rights confirmation for this imported material.
            ConsentRequest own = request_;
            own.importedOrigin.clear();
            if (!request_.importedOrigin.isEmpty() && store_.grantFor(own) != ConsentScope::None)
                return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, "consent.rights_required",
                                                          "you have not confirmed you may send this imported material to " +
                                                              request_.destination.toStdString() + "; nothing was sent"));
            return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, "consent.required",
                                                      "allow network use for " + request_.destination.toStdString() + " first; nothing was sent"));
        }
        if (request_.maxOutputTokensPerRequest > 0 && req.maxTokens > request_.maxOutputTokensPerRequest)
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "consent.max_tokens", "the request exceeds the consented output-token limit"));
        if (request_.maxRequestsPerSession > 0 && sent_ >= request_.maxRequestsPerSession)
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "consent.max_requests", "it could go past your request limit of " + std::to_string(request_.maxRequestsPerSession) + " (used " + std::to_string(sent_) +
                                                                                                  " on this connection, this request up to 1); nothing was sent. The limit "
                                                                                                  "is set in " + (request_.requestsPlace.empty() ? std::string("AI settings (Models panel)") : request_.requestsPlace)));
    }
    ++sent_;  // before the send, so that a second request at the same time sees it
    auto r = inner_.send(req);
    if (!r.ok && failedBeforeSending(r.failure)) --sent_;  // MG-4735: refused further in; it never left
    if (revoked_ && !r.ok && r.failure.kind == FailureKind::Cancelled) r.failure.message = "cancelled: consent was revoked";
    return r;
}

ProviderWorkQueue::ProviderWorkQueue(ConsentGatedProvider& provider) : provider_(provider) {}

void ProviderWorkQueue::enqueue(mg::ai::StructuredRequest req, Done done) { queue_.emplace_back(std::move(req), std::move(done)); }

void ProviderWorkQueue::runAll() {
    while (!queue_.empty()) {
        auto [req, done] = std::move(queue_.front());
        queue_.pop_front();
        const auto r = provider_.send(req);  // refuses with consent.revoked once revoked: queued work never starts
        if (done) done(r);
    }
}

}  // namespace mg::qt
