// MG-171 network consent: per-destination grants (session or persistent), consent-gated provider, revocable queue.
#include "midigenesis/qt/consent.h"

#include <algorithm>

#include <QCryptographicHash>
#include <QSettings>

#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

QStringList defaultDataCategories() {
    return {QStringLiteral("Your request text (prompt)"),
            QStringLiteral("A symbolic summary of the composition (sections, chords, notes; no audio)"),
            QStringLiteral("Names and schemas of the MidiGenesis tools the model may call")};
}

QStringList statisticsOnlyDataCategories() {
    auto c = defaultDataCategories();
    c[1] = QStringLiteral("Statistics about the composition (sections, chords, counts and ranges; no notes, no audio)");
    return c;
}

namespace {
// The provider name a grant is stored under (MG-1227: statistics-only grants have their own).
QString grantProvider(const ConsentRequest& r) {
    return r.statisticsOnly ? r.providerName + QLatin1String(mg::ws::kStatisticsOnlyGrantSuffix) : r.providerName;
}
ConsentRequest inMode(ConsentRequest r, bool statisticsOnly) {
    r.statisticsOnly = statisticsOnly;
    return r;
}
}  // namespace

QString consentKey(const ConsentRequest& r) { return grantProvider(r) + "|" + r.destination + "|" + r.model; }

QString describeConsentRequest(const ConsentRequest& r) {
    QString s = QStringLiteral("Destination: %1\nProvider: %2\nModel: %3\nData sent: %4\n").arg(r.destination, r.providerName, r.model, r.dataCategories.join("; "));
    s += QStringLiteral("Limits: up to %1 output tokens per request").arg(r.maxOutputTokensPerRequest);
    s += r.maxRequestsPerSession > 0 ? QStringLiteral(", %1 requests per session").arg(r.maxRequestsPerSession) : QStringLiteral(", no per-session request limit");
    if (r.statisticsOnly) s += "\nStatistics only: " + QString::fromLatin1(mg::ai::kStatisticsOnlyStatement);
    if (!r.costNote.isEmpty()) s += "\nCost: " + r.costNote;
    if (!r.localServerLogNote.isEmpty()) s += "\nLocal server log: " + r.localServerLogNote;
    return s;
}

namespace {
QString settingsKeyFor(const QString& consent) {
    return "consent/" + QString::fromLatin1(QCryptographicHash::hash(consent.toUtf8(), QCryptographicHash::Sha256).toHex().left(32));
}
std::unique_ptr<QSettings> open(const QString& file) {
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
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
KeyParts partsOf(const ConsentRequest& r) { return {grantProvider(r).toStdString(), r.destination.toStdString(), r.model.toStdString()}; }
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
                                          mg::ws::utcNow(), "imported", marker);
        if (!st.ok()) lastError_ = QString::fromStdString(st.error().code);
    }
}

ConsentScope ConsentStore::grantFor(const ConsentRequest& r) const {
    const QString key = consentKey(r);
    if (auto it = session_.find(key); it != session_.end()) return it->second;
    const auto p = partsOf(r);
    auto g = shared_->findProvider(p.provider, p.destination, p.model);
    if (g.ok() && g.value()) return ConsentScope::Persistent;  // a damaged store is not consent
    return r.statisticsOnly ? grantFor(inMode(r, false)) : ConsentScope::None;  // MG-1227: consent to more covers less
}

void ConsentStore::grant(const ConsentRequest& r, ConsentScope scope) {
    const QString key = consentKey(r);
    if (scope == ConsentScope::None) { revoke(r); return; }
    if (scope == ConsentScope::Session) { session_[key] = ConsentScope::Session; return; }
    session_.erase(key);
    const auto p = partsOf(r);
    // only the destination/provider/model identity, never secrets
    auto st = shared_->recordProvider(p.provider, p.destination, p.model, "studio", mg::ws::utcNow());
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
}

void ConsentStore::revoke(const ConsentRequest& r) {
    lastError_.clear();
    for (const bool statisticsOnly : {false, true}) {  // MG-1227: revoking ends sending in both modes
        const ConsentRequest one = inMode(r, statisticsOnly);
        const QString key = consentKey(one);
        session_.erase(key);
        const auto p = partsOf(one);
        auto st = shared_->revokeProvider(p.provider, p.destination, p.model);
        if (!st.ok()) lastError_ = QString::fromStdString(st.error().code);
        auto s = open(settingsFile_);
        s->remove(settingsKeyFor(key));  // an older build must not honour a revoked grant either
        s->sync();
        notify(key);
    }
}

void ConsentStore::revokeAll() {
    std::vector<QString> keys;
    for (const auto& [k, v] : session_) keys.push_back(k);
    session_.clear();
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

bool ConsentStore::songGrant(mg::ws::WorkspaceService& song, const QString& scope) {
    auto g = mg::ws::findSongConsent(*shared_, song, scope.toStdString(), !song.readOnly(), mg::ws::utcNow());
    if (!g.ok()) {
        lastError_ = QString::fromStdString(g.error().code);
        return false;
    }
    return g.value().has_value();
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
        if (store_.grantFor(request_) == ConsentScope::None)
            return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, "consent.required",
                                                      "allow network use for " + request_.destination.toStdString() + " first; nothing was sent"));
        if (request_.maxOutputTokensPerRequest > 0 && req.maxTokens > request_.maxOutputTokensPerRequest)
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "consent.max_tokens", "the request exceeds the consented output-token limit"));
        if (request_.maxRequestsPerSession > 0 && sent_ >= request_.maxRequestsPerSession)
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "consent.max_requests", "the consented number of requests for this session is used up"));
    }
    ++sent_;
    auto r = inner_.send(req);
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
