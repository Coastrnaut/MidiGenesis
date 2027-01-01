// MG-3655: the Claude API verb transport. See api_verb_transport.h.
#include "api_verb_transport.h"

#include <QApplication>
#include <QMessageBox>
#include <QMetaObject>
#include <QThread>

#include <algorithm>
#include <filesystem>

#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/consent_withdrawals.h"

namespace mg::gui {

ApiRouteVerbTransport::ApiRouteVerbTransport(std::shared_ptr<ai::apiroute::ApiVerbRoute> route, ConsentRunner runner, CurrentRoute current,
                                             LimitReached limitReached, ModelHeld modelHeld)
    : route_(std::move(route)), runner_(std::move(runner)), current_(std::move(current)), limitReached_(std::move(limitReached)),
      modelHeld_(std::move(modelHeld)) {}

QString ApiRouteVerbTransport::label() const {
    const auto& o = route_->options();
    QString l = QStringLiteral("Claude API %1 (key %2)").arg(QString::fromStdString(o.model), QString::fromStdString(o.keyLabel));
    if (route_->isMock()) l += QStringLiteral(" mock");
    return l;
}

bool ApiRouteVerbTransport::isMock() const { return route_->isMock(); }
std::int64_t ApiRouteVerbTransport::waitBeforeSendMs() const { return route_->waitBeforeSendMs(); }
bool ApiRouteVerbTransport::replaced() const { return route_->retired() && !route_->stopping(); }

bool ApiRouteVerbTransport::keptInSongRecord() const {
    const auto& layers = route_->options().chainLayers;
    return std::find(layers.begin(), layers.end(), "persistent_audit") != layers.end();
}

std::vector<ai::apiroute::UnusedAnswer> ApiRouteVerbTransport::keptAnswers(const std::string& projectId) const {
    // FR-014: songs without a workspace share one key; their answers are never put back into a song.
    if (!route_ || projectId.empty() || projectId == ai::apiroute::kSharedSongKey) return {};
    auto out = ai::apiroute::unusedAnswers(route_->options().folder, projectId);
    // MG-5284 (FR-009): and those of the new song this song was, found through its completed `song-stored` mark
    for (auto& a : ai::apiroute::storedSongAnswers(route_->options().folder, projectId)) out.push_back(std::move(a));
    return out;
}

std::vector<ai::apiroute::UnusedAnswer> ApiRouteVerbTransport::newSongAnswers() const {
    return route_ ? ai::apiroute::newSongAnswers(route_->options().folder) : std::vector<ai::apiroute::UnusedAnswer>{};
}
ai::apiroute::UnreadAnswers ApiRouteVerbTransport::newSongAnswersUnread() const {
    return route_ ? ai::apiroute::newSongAnswersUnread(route_->options().folder) : ai::apiroute::UnreadAnswers{};
}
std::filesystem::path ApiRouteVerbTransport::answersFolder() const { return route_ ? route_->options().folder : std::filesystem::path(); }
ConsentMover ApiRouteVerbTransport::consentMover() const {
    if (!route_) return {};
    return {"claude-api " + pathToUtf8(route_->options().folder), [folder = route_->options().folder, store = route_->options().consentStore](const std::string& from, const std::string& to) {
                return ai::apiroute::moveConsent(folder, store, from, to);
            }};
}

void ApiRouteVerbTransport::setProject(const std::string& projectId, const QString& projectDir) {
    (void)projectDir;  // the route keeps its records in its own data folder, per project
    std::lock_guard<std::mutex> l(m_);
    projectId_ = projectId;
}

void ApiRouteVerbTransport::setSongStored(bool stored) {
    std::lock_guard<std::mutex> l(m_);
    songStored_ = stored;
}

void ApiRouteVerbTransport::setSongTitle(const std::string& title) {
    std::lock_guard<std::mutex> l(m_);
    songTitle_ = title;
}

std::string ApiRouteVerbTransport::projectId() const {
    std::lock_guard<std::mutex> l(m_);
    return projectId_.empty() ? std::string(ai::apiroute::kSharedSongKey) : projectId_;
}

bool askApiConsentBox(const ai::apiroute::Preview& p, const QString& songName) {
    const QString text = QString::fromStdString(ai::apiroute::consentText(p, songName.toStdString()));  // MG-4437: the text the consent is compared with
    QMessageBox box(QMessageBox::Question, QObject::tr("Claude API for this song"), text, QMessageBox::Yes | QMessageBox::No);
    box.setDefaultButton(QMessageBox::No);
    box.setTextFormat(Qt::PlainText);  // MG-5020: a title that looks like markup must not change the question
    return box.exec() == QMessageBox::Yes;
}

QString shownSongName(const std::string& title, const std::string& projectId) {
    constexpr qsizetype kMaxShown = 120;
    QString name = QString::fromStdString(title).simplified();
    if (name.isEmpty()) return QString::fromStdString(projectId);
    if (name.size() <= kMaxShown) return name;
    name.truncate(name[kMaxShown - 1].isHighSurrogate() ? kMaxShown - 1 : kMaxShown);  // never half a character
    return name + QStringLiteral("...");
}

namespace {
OpenCallsNoticeSink& openCallsSink() {
    static OpenCallsNoticeSink sink;
    return sink;
}
}  // namespace

void setOpenCallsNoticeSink(OpenCallsNoticeSink sink) { openCallsSink() = std::move(sink); }

void showOpenCallsNotice(QWidget* parent, const std::string& text) {
    if (text.empty()) return;
    const QString all = QString::fromStdString(text);
    const qsizetype cut = all.indexOf(QLatin1Char('\n'));
    const QString title = cut < 0 ? all : all.left(cut);
    const QString body = cut < 0 ? QString() : all.mid(cut + 1).trimmed();
    if (openCallsSink()) {
        openCallsSink()(title, body);
        return;
    }
    QMessageBox box(QMessageBox::Warning, title, body, QMessageBox::Ok, parent);
    box.setObjectName(QStringLiteral("openApiCallsBox"));
    box.exec();
}

bool ApiRouteVerbTransport::askConsent(const ai::apiroute::Preview& p) {
    const std::string id = projectId();
    QString song;
    {
        std::lock_guard<std::mutex> l(m_);
        song = shownSongName(songTitle_, id);
    }
    return runner_ ? runner_(p, song) : askApiConsentBox(p, song);
}

// MG-5284 (FR-004, M4): the facts of a request for its opening line, codes and numbers only. Ticks are the first and last tick of
// the Section edit's range [begin, end).
namespace {
ai::apiroute::RequestFacts requestFacts(const ai::verbs::VerbRequest& r) {
    namespace v = ai::verbs;
    ai::apiroute::RequestFacts f;
    f.verb = r.brief ? std::string("brief") : std::string(v::verbName(r.verb));
    if (r.brief || r.verb == v::Verb::Ask) return f;
    f.branch = r.branch;
    if (r.verb == v::Verb::Create) {
        f.dialect = mg::chart::dialectName(r.dialect);
        return f;
    }
    f.baseRevision = r.baseRevision;
    if (r.verb == v::Verb::GlobalChange) {
        for (const v::Field field : r.scope.permittedFields) f.fields.emplace_back(v::fieldName(field));
        return f;
    }
    const std::string& occ = r.scope.occurrenceId;  // "s<k>"
    if (occ.size() > 1 && occ.size() < 12 && occ[0] == 's' && occ.find_first_not_of("0123456789", 1) == std::string::npos)
        f.occurrence = std::stoll(occ.substr(1));
    f.lanes = r.scope.lanes;
    if (r.scope.end > r.scope.begin) f.ticks = std::make_pair(static_cast<std::int64_t>(r.scope.begin), static_cast<std::int64_t>(r.scope.end) - 1);
    return f;
}
}  // namespace

VerbSendResult ApiRouteVerbTransport::send(const ai::verbs::VerbRequest& prepared) {
    VerbSendResult out;
    ai::verbs::VerbRequest request = prepared;
    if (modelHeld_) {  // MG-2576: no session goes on with a retired model, however long ago it was built
        if (const auto held = modelHeld_()) {
            out.failureCode = held->code;
            out.failureText = held->message;
            return out;
        }
        request.lastCheck = [own = prepared.lastCheck, held = modelHeld_]() -> Status {
            if (own)
                if (Status st = own(); !st.ok()) return st;
            const auto why = held();
            return why ? Status(*why) : okStatus();
        };
    }
    if (current_) {  // MG-4106: the settings may have changed since the preview the person confirmed
        bool same = false;
        const auto check = [this, &same] { same = current_() == route_; };
        if (!qApp || QThread::currentThread() == qApp->thread()) check();
        else QMetaObject::invokeMethod(qApp, check, Qt::BlockingQueuedConnection);
        if (!same) {
            route_->refuseNewSends();  // MG-4260: a send of another window on the same session goes on
            out.failureCode = "route.api.retired";
            out.failureText = "the AI settings or the open song changed after this preview was made; nothing was sent; prepare the change again";
            return out;
        }
    }
    const std::string project = projectId();
    bool stored = true;  // ruling 450: read with the project, at the start of this send
    {
        std::lock_guard<std::mutex> l(m_);
        stored = songStored_;
    }
    // MG-4707 FR-002: nothing paid starts while the song cannot be saved. Ruling 488: the new-song window has no song folder yet; the route
    // keeps its answer in the data folder and looks whether that can be written before it sends (MG-5231 FR-005).
    const auto paidPause = [stored] { return stored ? qt::paidRequestPause() : qt::paidWorkPause(); };
    if (const auto paused = paidPause()) {
        out.failureCode = qt::kPersistencePausedCode;
        out.failureText = *paused;
        return out;
    }
    if (const auto no = ai::privateRefusal(request.content)) {  // MG-4338: before every question, record and cost
        out.failureCode = no->code;
        out.failureText = no->message;
        return out;
    }
    if (auto rights = ai::sendrights::checkSend(request.material, request.rights, request.textSha256); !rights.ok()) {
        out.failureCode = rights.error().code;  // MG-3449: before consent, the journal and any provider call
        out.failureText = rights.error().message;
        return out;
    }
    if (!route_->stopped()) {
        // MG-4314: asked first, so a text that is too long leaves no consent question, rights record or call record behind.
        if (const auto refusal = route_->refusalBeforeSend(request.text)) {
            out.failureCode = refusal->code;
            out.failureText = refusal->message;
            return out;
        }
    }
    if (!route_->stopped()) {  // MG-5228: before every question; nothing is paid for while an earlier call's record can't be saved
        if (const auto no = route_->keptRecordProblem()) {
            out.failureCode = no->code;
            out.failureText = no->message;
            return out;
        }
    }
    if (!stored && !route_->stopped()) {  // ruling 488: before every question; the person reads which place can't be written
        if (const auto no = route_->answerPlaceProblem(project)) {
            out.failureCode = no->code;
            out.failureText = no->message;
            return out;
        }
    }
    // MG-4833: the person decides before the consent, about one cost record at a time.
    for (std::filesystem::path decided; !route_->stopped();) {
        const auto problem = route_->costRecordProblem(project);
        if (!problem) break;
        bool startNew = false;
        const auto ask = [this, &startNew, &problem] {
            const QString text = QString::fromStdString(problem->error.message);
            startNew = costRecordRunner_ ? costRecordRunner_(text)
                                         : QMessageBox::question(nullptr, QObject::tr("Cost record of the Claude API"),
                                                                 text + QStringLiteral("\n\n") + QObject::tr("Start a new cost record?"),
                                                                 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
        };
        if (!problem->file.empty() && problem->file != decided) {  // a new record that doesn't count either is no way out
            if (!qApp || QThread::currentThread() == qApp->thread()) ask();
            else QMetaObject::invokeMethod(qApp, ask, Qt::BlockingQueuedConnection);
        }
        decided = problem->file;
        const Status made = startNew ? route_->startNewCostRecord(problem->file) : Status(problem->error);
        if (!made.ok()) {
            out.failureCode = made.error().code;
            out.failureText = made.error().message;
            return out;
        }
    }
    ai::apiroute::Payer payer;  // MG-4337: the account whose consent is checked here is the only one that may pay below
    const bool checked = !route_->stopped();
    if (checked) {
        const auto now = route_->payerNow();
        if (!now.ok()) {
            out.failureCode = now.error().code;
            out.failureText = now.error().message;
            return out;
        }
        payer = now.value();
    }
    if (checked && !route_->consentCovers(project, payer)) {
        auto pv = route_->preview(request.text);
        if (!pv.ok()) {
            out.failureCode = pv.error().code;
            out.failureText = pv.error().message;
            return out;
        }
        ai::apiroute::Preview question = pv.value();
        if (payer) question.accountName = payer->name;  // shown in the question, stored nowhere
        bool allowed = false;
        if (!qApp || QThread::currentThread() == qApp->thread()) allowed = askConsent(question);
        else QMetaObject::invokeMethod(qApp, [this, &allowed, &question] { allowed = askConsent(question); }, Qt::BlockingQueuedConnection);
        if (!allowed) {
            out.failureCode = "route.api.consent_declined";
            out.failureText = "the Claude API was not allowed for this song; nothing was sent";
            return out;
        }
        if (auto s = route_->grantConsent(project, payer); !s.ok()) {
            out.failureCode = s.error().code;
            // MG-4365: a record of withdrawals that can't be read says so; a yes would not count then.
            out.failureText = s.error().code.rfind("ws.consent.", 0) == 0 ? ws::withNothingSent(s.error())
                                                                          : std::string("the consent could not be saved; nothing was sent");
            return out;
        }
        if (const auto changed = route_->payerProblem(payer)) {  // while the question was open; the yes stays for the named account
            out.failureCode = changed->code;
            out.failureText = changed->message;
            return out;
        }
    }
    if (request.lastCheck) {  // MG-4740: the song may have changed while the consent question was open; before the record of rights
        if (const Status st = request.lastCheck(); !st.ok()) {
            out.failureCode = st.error().code;
            out.failureText = st.error().message;
            return out;
        }
    }
    if (!route_->stopped()) {  // MG-4776
        std::string title;
        {
            std::lock_guard<std::mutex> l(m_);
            title = songTitle_;
        }
        ai::apiroute::noteSongTitle(route_->options().folder, project, title);
    }
    if (request.material.imported() && !route_->stopped()) {
        // MG-3449: the person's Yes is recorded with this request, beside the route's call records, before the send.
        const std::filesystem::path dir = route_->options().folder / "projects" / ai::apiroute::projectKey(project);
        if (auto s = ai::sendrights::appendRecord(dir, request.material, *request.rights, label().toStdString(), kWindowRecordWait); !s.ok()) {
            out.failureCode = s.error().code;
            out.failureText = s.error().message;
            return out;
        }
    }
    // MG-4707 FR-002 (research recheck): asked again after the consent question, directly before the request leaves.
    if (const auto paused = paidPause()) {
        out.failureCode = qt::kPersistencePausedCode;
        out.failureText = *paused;
        return out;
    }
    const ai::apiroute::SendOutcome o = checked ? route_->send(project, request.text, request.content, payer, stored, request.lastCheck, requestFacts(request))
                                                : route_->send(project, request.text, request.content, stored, request.lastCheck, requestFacts(request));
    if (!o.callRecordId.empty()) {  // MG-4803
        std::lock_guard<std::mutex> l(m_);
        sentFor_[o.callRecordId] = outcomeKey_[o.callRecordId] = ai::apiroute::projectKey(project);
    }
    out.callRecordId = o.callRecordId;
    out.cancelled = o.cancelled;
    out.requestLeft = o.requestLeft;
    if (o.cancelled && o.providerCalled && o.requestLeft)  // MG-4865
        out.callNote = QObject::tr("The request had been sent to the Claude API (%1) and may be charged.").arg(QString::fromStdString(o.callRecordId)).toStdString();
    out.ok = o.ok;
    out.reply = o.reply;
    out.replyFile = o.answerFile;  // MG-5231: the route stored it before it came back
    out.replyFileComplete = o.answerStored;
    out.replyStoreFailed = !o.reply.empty() && !o.answerStored;  // MG-5231: the write failed after the answer came
    out.recordedExchange = o.recordedExchange;
    if (o.callRecordLost)  // MG-5228: said beside the result, in the words that Claude Code has (MG-4774)
        out.repeatsNote = o.reply.empty() ? "The record of this call couldn't be saved." : "The answer is here, but the record of this call couldn't be saved.";
    if ((!o.ok && !o.cancelled) || o.failureCode == "route.api.stopped_by_settings") {  // MG-4260: a setting stopped it
        out.failureCode = o.failureCode;
        out.failureText = o.shownText.empty() ? o.failureText : o.shownText;
    }
    const bool noRoom = o.failureCode == "journal.over_pot" || o.failureCode == "journal.over_global";
    if (limitReached_ && (noRoom || o.providerCalled)) limitReached_(route_, noRoom);  // MG-4866
    return out;
}

void ApiRouteVerbTransport::cancel() { route_->cancel(); }

void ApiRouteVerbTransport::answerKept(const std::string& callRecordId, const std::string& way) {
    std::string key;
    {
        std::lock_guard<std::mutex> l(m_);
        const auto sent = sentFor_.find(callRecordId);
        if (sent == sentFor_.end()) return;
        key = sent->second;
    }
    // A line that can't be written leaves the call to be named at the next opening: once too often, never silently lost.
    if (!ai::apiroute::recordAnswer(route_->options().folder, key, callRecordId, way).ok()) return;
    std::lock_guard<std::mutex> l(m_);
    sentFor_.erase(callRecordId);  // one line per answer: the first way counts
}

void ApiRouteVerbTransport::recordOutcome(const ai::verbs::VerbOutcome& o) {
    // Beside the call records (FR-014 of MG-3589): one line per verb outcome, names and codes only.
    Json j = Json::object();
    j["schema"] = "mg.studio_api_outcome/1";
    j["call_record_id"] = o.callRecordId;
    j["outcome"] = o.kind;
    j["code"] = o.code;
    j["version_id"] = o.versionId;
    j["arm"] = route_->armLabel();
    // MG-5284 (M5): to the record of the answer it is about: a brought-back answer's own key, else the song this transport sent it for,
    // never the song it serves now.
    std::string key = o.key;
    if (key.empty()) {
        std::lock_guard<std::mutex> l(m_);
        const auto sent = outcomeKey_.find(o.callRecordId);
        key = sent != outcomeKey_.end() ? sent->second : ai::apiroute::projectKey(projectId_);
    }
    const std::filesystem::path dir = route_->options().folder / "projects" / key;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    RecordAppendOptions wait;
    wait.lockWait = std::chrono::seconds(2);  // this runs in the window's own thread
    (void)appendRecordLine(dir / "outcomes.jsonl", j.dump(), wait);  // MG-4774
}

void installApiVerbTransport(std::function<bool()> chosen, std::function<std::shared_ptr<ai::apiroute::ApiVerbRoute>()> route,
                             std::function<void()> probe, ApiRouteVerbTransport::ConsentRunner runner,
                             ApiRouteVerbTransport::LimitReached limitReached, ApiRouteVerbTransport::ModelHeld modelHeld,
                             std::function<std::string()> unavailable) {
    VerbRoute r;
    r.chosen = std::move(chosen);
    r.transport = [route, runner, limitReached, modelHeld]() -> std::shared_ptr<VerbTransport> {
        auto rt = route ? route() : nullptr;
        if (!rt) return nullptr;
        return std::make_shared<ApiRouteVerbTransport>(rt, runner, route, limitReached, modelHeld);
    };
    r.probe = std::move(probe);
    r.unavailable = std::move(unavailable);  // MG-4650 (finding 13)
    setVerbRoute("api", std::move(r));
}

}  // namespace mg::gui
