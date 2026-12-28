// MG-171 network consent: per-destination grants (session or persistent), consent-gated provider, revocable queue.
#include "midigenesis/qt/consent.h"

#include <algorithm>
#include <utility>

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
using WhenHeld = mg::ws::ConsentStoreFile::WhenHeld;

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
    shared_ = std::make_shared<mg::ws::ConsentStoreFile>(mg::ws::resolveConsentStorePath(settingsFile_.toStdString()));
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

std::optional<ConsentStore::SessionGrant> ConsentStore::sessionGrant(const QString& key) const {
    std::lock_guard<std::mutex> l(sessionMutex_);
    const auto it = session_.find(key);
    return it == session_.end() ? std::nullopt : std::optional<SessionGrant>(it->second);
}

namespace {
mg::ws::ConsentSubject subjectFor(const ConsentRequest& r) {
    const auto p = partsOf(r);
    return mg::ws::ConsentSubject::providerGrant(p.provider, p.destination, p.model);
}
// MG-4365: a consent for this session counts by the same rule as a stored one.
bool stillStands(const mg::ws::ConsentWithdrawals& record, const mg::ws::ConsentSubject& subject, std::int64_t after) {
    const auto view = record.read();
    return view.ok() && view.value().standing(subject, after) == mg::ws::ConsentStanding::Counts;
}
}  // namespace

ConsentScope ConsentStore::grantFor(const ConsentRequest& r) const {
    const bool imported = !r.importedOrigin.isEmpty();
    if (const auto session = sessionGrant(consentKey(r))) {
        // MG-2530: imported material needs the rights confirmation given with the session grant.
        mg::ws::ConsentGrant g;
        if (session->rights) g.rights = mg::ws::kConsentRightsStatement;
        if (mg::ws::consentCoversMaterial(g, imported) && stillStands(shared_->withdrawals(), subjectFor(r), session->after)) return ConsentScope::Session;
    }
    return savedGrantCounts(r) ? ConsentScope::Persistent : ConsentScope::None;
}

bool ConsentStore::savedGrantCounts(const ConsentRequest& r) const {
    const auto p = partsOf(r);
    const auto g = shared_->findProvider(p.provider, p.destination, p.model, r.textVersion);
    return g.ok() && g.value() && mg::ws::consentCoversMaterial(*g.value(), !r.importedOrigin.isEmpty());  // a damaged store is not consent
}

ConsentCheck ConsentStore::standaloneCheck(const ConsentRequest& r) const {
    const auto file = shared_;
    if (grantFor(r) == ConsentScope::Session)
        if (const auto session = sessionGrant(consentKey(r)))
            return [file, subject = subjectFor(r), after = session->after] { return stillStands(file->withdrawals(), subject, after); };
    return [file, p = partsOf(r), version = r.textVersion, imported = !r.importedOrigin.isEmpty()] {
        const auto g = file->findProvider(p.provider, p.destination, p.model, version);
        return g.ok() && g.value() && mg::ws::consentCoversMaterial(*g.value(), imported);
    };
}

std::optional<mg::Error> ConsentStore::withdrawalsProblem() const {
    const auto view = shared_->withdrawals().read();
    return view.ok() ? std::nullopt : std::optional<mg::Error>(view.error());
}

mg::Result<bool> ConsentStore::isStored(const ConsentRequest& r, const std::string& recordedAt) const {
    const auto s = shared_->loadWithoutWithdrawals();
    if (!s.ok()) return s.error();
    const auto p = partsOf(r);
    return std::any_of(s.value().grants.begin(), s.value().grants.end(), [&](const mg::ws::ConsentGrant& g) {
        return g.kind == "provider" && g.provider == p.provider && g.destination == p.destination && g.model == p.model && g.recordedAt == recordedAt;
    });
}

mg::ws::ConsentStanding ConsentStore::standingSince(const ConsentRequest& r, const mg::ws::YesMoment& yes) const {
    const auto view = shared_->withdrawals().read();
    return view.ok() ? view.value().since(subjectFor(r), yes) : mg::ws::ConsentStanding::InDoubt;
}

void ConsentStore::grant(const ConsentRequest& r, ConsentScope scope, const std::optional<mg::ws::YesMoment>& yes) {
    const QString key = consentKey(r);
    if (scope == ConsentScope::None) { revoke(r); return; }
    auto& last = lastGrants_[key] = LastGrant{sessionGrant(key), {}, false};
    // MG-2530: the rights confirmation is recorded only for imported material the person confirmed; a grant without it
    // replaces an earlier confirmed grant whole (fail closed).
    const bool rights = !r.importedOrigin.isEmpty() && r.rightsConfirmed;
    {
        std::lock_guard<std::mutex> l(sessionMutex_);
        session_.erase(key);
    }
    if (scope == ConsentScope::Session) {
        const auto note = shared_->withdrawals().noteForNewConsent(shared_->highestNote(), yes ? std::optional(yes->highest) : std::nullopt);
        if (!note.ok()) {  // MG-4365: whether it would count can't be known, so there is no grant
            lastError_ = QString::fromStdString(note.error().code);
            return;
        }
        {
            std::lock_guard<std::mutex> l(sessionMutex_);
            session_[key] = SessionGrant{rights, note.value()};
        }
        shared_->withdrawals().rememberYes(subjectFor(r), yes ? std::optional(yes->order) : std::nullopt);
        lastError_.clear();
        return;
    }
    const auto p = partsOf(r);
    // only the destination/provider/model identity and the rights statement id, never secrets
    const auto now = mg::ws::utcNow();
    auto st = shared_->recordProvider(p.provider, p.destination, p.model, "studio", now, "recorded", {}, r.textVersion,
                                      rights ? mg::ws::kConsentRightsStatement : "", yes);
    lastError_ = st.ok() ? QString() : QString::fromStdString(st.error().code);
    last.recordedAt = mg::ws::formatUtc(now);
    last.mayBeStored = true;
    if (!st.ok()) {  // MG-4855: what the store holds counts, not what it answered; no consent is read from a damaged one
        const auto there = isStored(r, last.recordedAt);
        last.mayBeStored = there.ok() ? there.value() : there.error().code != "ws.consent.store_damaged";
    }
}

namespace {
WithdrawalResult resultOf(const mg::ws::ConsentStoreFile::Withdrawn& w, const mg::ws::ConsentStoreFile& file, bool hadConsent) {
    WithdrawalResult r;
    r.hadConsent = hadConsent;
    if (!w.stored.ok()) r.notStored = w.stored.error();
    if (!w.cleared.ok()) r.leftover = QString::fromStdWString(file.path().filename().wstring());
    return r;
}
// "" when both steps went well.
QString errorCodeOf(const mg::ws::ConsentStoreFile::Withdrawn& w) {
    return w.stored.ok() && w.cleared.ok() ? QString() : QString::fromStdString((w.stored.ok() ? w.cleared : w.stored).error().code);
}
}  // namespace

WithdrawalResult ConsentStore::revoke(const ConsentRequest& r) {
    const QString key = consentKey(r);
    const auto p = partsOf(r);
    // MG-4365: nothing before the withdrawal waits. A file that can't be read at this moment may hold the consent.
    const auto session = sessionGrant(key);
    const auto kept = shared_->findProvider(p.provider, p.destination, p.model, r.textVersion, WhenHeld::GiveUp);
    const bool had = !kept.ok() || kept.value() || (session && stillStands(shared_->withdrawals(), subjectFor(r), session->after)) ||
                     shared_->withdrawals().holdsUnstored();  // MG-4353: pressed again
    stoppedRequest_ = false;
    // What runs is stopped as soon as the withdrawal is in force, before the old entry is removed: that can wait for another program.
    const auto w = shared_->withdraw(mg::ws::Withdrawal::of(p.provider, p.destination, p.model, "studio"), [&] {
        {
            std::lock_guard<std::mutex> l(sessionMutex_);
            session_.erase(key);
        }
        tellRevoked({key});
    });
    lastError_ = errorCodeOf(w);
    auto s = open(settingsFile_);
    s->remove(settingsKeyFor(key));  // an older build must not honour a revoked grant either
    s->sync();
    tellOver();
    auto result = resultOf(w, *shared_, had);
    result.stopped = stoppedRequest_;
    return result;
}

WithdrawalResult ConsentStore::revokeAll() {
    // MG-4365: nothing before the withdrawal waits. Mock and replay consents of the command line count too. A file that can't be read
    // at this moment may hold some: "there was none" would be a guess, and the listeners hear the empty key.
    const auto stored = shared_->load(WhenHeld::GiveUp);
    std::vector<QString> keys;
    if (stored.ok()) {
        for (const auto& g : stored.value().grants)
            if (g.kind == "provider") keys.push_back(QString::fromStdString(g.provider + "|" + g.destination + "|" + g.model));
    } else {
        keys.push_back(QString());
    }
    bool had = !stored.ok() || !stored.value().grants.empty() || shared_->withdrawals().holdsUnstored();
    stoppedRequest_ = false;
    // What runs is stopped as soon as the withdrawal is in force, before the old entries are removed: that can wait for another program.
    const auto w = shared_->withdraw(mg::ws::Withdrawal::all("studio"), [&] {
        {
            std::lock_guard<std::mutex> l(sessionMutex_);
            for (const auto& [k, v] : session_) keys.push_back(k);
            had = had || !session_.empty();
            session_.clear();
        }
        {
            std::lock_guard<std::recursive_mutex> l(listenersMutex_);
            for (const auto& [id, listener] : listeners_)
                if (!listener.key.isEmpty()) keys.push_back(listener.key);
        }
        tellRevoked(keys);
    });
    lastError_ = errorCodeOf(w);
    auto s = open(settingsFile_);
    s->beginGroup("consent");
    s->remove("");  // read at the start (importLegacy); an older build must not honour them either
    s->endGroup();
    s->sync();
    tellOver();
    auto result = resultOf(w, *shared_, had);
    result.stopped = stoppedRequest_;
    return result;
}

void ConsentStore::undoGrant(const ConsentRequest& r) {
    const QString key = consentKey(r);
    const LastGrant last = std::exchange(lastGrants_[key], LastGrant{});
    {
        std::lock_guard<std::mutex> l(sessionMutex_);
        session_.erase(key);
        if (last.replaced) session_[key] = *last.replaced;  // a withdrawal since then still ends it: SessionGrant::after
    }
    lastError_.clear();
    if (last.mayBeStored) {
        const auto p = partsOf(r);
        const auto st = shared_->forgetProvider(p.provider, p.destination, p.model, last.recordedAt);
        const auto there = isStored(r, last.recordedAt);
        if (!there.ok() || there.value())
            lastError_ = QString::fromStdString(!st.ok() ? st.error().code : !there.ok() ? there.error().code : std::string("ws.consent.store_io"));
    }
    auto s = open(settingsFile_);
    s->remove(settingsKeyFor(key));
    s->sync();
    // Ruling 493: the permission from before the grant counts again, so nothing was taken back and no running job is stopped.
    // A withdrawal by the person since then has told the listeners itself.
    if (last.replaced && stillStands(shared_->withdrawals(), subjectFor(r), last.replaced->after)) return;
    tellRevoked({key});
    tellOver();
}

// MG-4218 FR-008: no window asks for a mock or replay grant today. The studio's own consents per song, for Claude Code and for the
// tab AI verbs with the Claude API, are kept elsewhere and are not tied to the song's place: MG-4937. A later caller in the window
// that checks a mock or replay grant must use this function with the song's folder.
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

int ConsentStore::addRevocationListener(std::function<void(const QString&)> fn, const QString& key) {
    std::lock_guard<std::recursive_mutex> l(listenersMutex_);
    const int id = nextListener_++;
    listeners_[id] = Listener{std::move(fn), {}, key};
    return id;
}

int ConsentStore::addWithdrawalOverListener(std::function<void()> fn) {
    std::lock_guard<std::recursive_mutex> l(listenersMutex_);
    const int id = nextListener_++;
    listeners_[id] = Listener{{}, std::move(fn), {}};
    return id;
}

void ConsentStore::removeRevocationListener(int id) {
    std::lock_guard<std::recursive_mutex> l(listenersMutex_);
    listeners_.erase(id);
}

std::vector<int> ConsentStore::listenerIds() const {
    std::vector<int> ids;
    for (const auto& [id, listener] : listeners_) ids.push_back(id);
    return ids;
}

// MG-4353: a listener can remove others, so each is looked up again; its function is copied, because it can remove itself.
void ConsentStore::tellRevoked(std::vector<QString> keys) {
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::lock_guard<std::recursive_mutex> l(listenersMutex_);
    const auto ids = listenerIds();
    for (const auto& key : keys)
        for (const int id : ids)
            if (const auto it = listeners_.find(id); it != listeners_.end())
                if (const auto fn = it->second.revoked) fn(key);
}

void ConsentStore::tellOver() {
    std::lock_guard<std::recursive_mutex> l(listenersMutex_);
    for (const int id : listenerIds())
        if (const auto it = listeners_.find(id); it != listeners_.end())
            if (const auto fn = it->second.over) fn();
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
        if (running_ > 0) store_.noteStoppedRequest();
        inner_.cancel();  // aborts the request in flight (the transports poll their cancel flag)
    }, mine);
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
            if (const auto why = store_.withdrawalsProblem())  // MG-4365: a yes would not count either; say what is wrong
                return failedResponse(inner_, makeFailure(FailureKind::ConsentRequired, why->code, mg::ws::withNothingSent(*why)));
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
    ++running_;
    auto r = inner_.send(req);
    --running_;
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
