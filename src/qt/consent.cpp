// MG-171 network consent: per-destination grants (session or persistent), consent-gated provider, revocable queue.
#include "midigenesis/qt/consent.h"

#include <QCryptographicHash>
#include <QSettings>

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

QStringList defaultDataCategories() {
    return {QStringLiteral("Your request text (prompt)"),
            QStringLiteral("A symbolic summary of the composition (sections, chords, notes; no audio)"),
            QStringLiteral("Names and schemas of the MidiGenesis tools the model may call")};
}

QString consentKey(const ConsentRequest& r) { return r.providerName + "|" + r.destination + "|" + r.model; }

QString describeConsentRequest(const ConsentRequest& r) {
    QString s = QStringLiteral("Destination: %1\nProvider: %2\nModel: %3\nData sent: %4\n").arg(r.destination, r.providerName, r.model, r.dataCategories.join("; "));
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
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
}
}  // namespace

ConsentStore::ConsentStore(QString settingsFile) : settingsFile_(std::move(settingsFile)) {}

ConsentScope ConsentStore::grantFor(const ConsentRequest& r) const {
    const QString key = consentKey(r);
    if (auto it = session_.find(key); it != session_.end()) return it->second;
    auto s = open(settingsFile_);
    return s->value(settingsKeyFor(key)).toString() == key ? ConsentScope::Persistent : ConsentScope::None;
}

void ConsentStore::grant(const ConsentRequest& r, ConsentScope scope) {
    const QString key = consentKey(r);
    if (scope == ConsentScope::None) { revoke(r); return; }
    if (scope == ConsentScope::Session) { session_[key] = ConsentScope::Session; return; }
    session_.erase(key);
    auto s = open(settingsFile_);
    s->setValue(settingsKeyFor(key), key);  // only the destination/provider/model identity, never secrets
    s->sync();
}

void ConsentStore::revoke(const ConsentRequest& r) {
    const QString key = consentKey(r);
    session_.erase(key);
    auto s = open(settingsFile_);
    s->remove(settingsKeyFor(key));
    s->sync();
    notify(key);
}

void ConsentStore::revokeAll() {
    std::vector<QString> keys;
    for (const auto& [k, v] : session_) keys.push_back(k);
    session_.clear();
    auto s = open(settingsFile_);
    s->beginGroup("consent");
    for (const auto& k : s->childKeys()) keys.push_back(s->value(k).toString());
    s->remove("");
    s->endGroup();
    s->sync();
    for (const auto& k : keys) notify(k);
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
