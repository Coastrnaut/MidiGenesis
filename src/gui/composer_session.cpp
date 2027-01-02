// Composer session service and panel (MG-221, MG-330). See composer_session.h.
#include "composer_session.h"

#include <algorithm>
#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QCoreApplication>
#include <QEvent>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <QDateTime>
#include <atomic>
#include <chrono>
#include <thread>
#include <future>
#include <iterator>
#include <mutex>
#include <filesystem>
#include <set>
#include <utility>

#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/ai/send_rights.h"  // MG-4036
#include "midigenesis/composer/ai_song_flow.h"  // MG-4871: kRunRecordDraftKey
#include "midigenesis/core/record_append.h"
#include "midigenesis/generators/edit.h"

#include "consentdialog.h"
#include "private_line.h"
#include "midigenesis/ai/audit.h"
#include "wait_notice.h"
#include "window_thread.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/candidate_rejection.h"  // MG-2900
#include "midigenesis/orchestration/refused_answer.h"     // MG-4969
#include "midigenesis/orchestration/role_model_change.h"  // MG-4558
#include "midigenesis/orchestration/run_send_gate.h"      // MG-4749
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/decided_drafts.h"  // MG-2901
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/shell/ai_change_announcement.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/stale_edit.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

namespace {

QString q(const std::string& s) { return QString::fromStdString(s); }

const char* kSessionSeedPlan = "MGL 1\nCOMPOSITION \"Composer session\"\nTEMPO 120\nSECTION A 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE pad }\n";
constexpr const char* kSessionAgentRole = "composer";
// MG-4147: a draft is stored with the role that wrote it (an agent role is 1..24 of [a-z0-9_-]), else "composer".
std::string draftRole(const std::string& role) {
    const bool ok = !role.empty() && role.size() <= 24 &&
                    std::all_of(role.begin(), role.end(), [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-'; });
    return ok ? role : std::string(kSessionAgentRole);
}
// MG-4319: is `d` a draft of this change by its role and summary? The id alone doesn't say it: a resumed run uses the ids
// again. Records from before that have no role; their music decides.
bool sameChange(const ws::SessionProposalRecord& d, const orch::SessionProposal& p) {
    return d.role.empty() || (d.role == p.role && d.summary == p.summary.substr(0, ws::kMaxSessionText));
}
// MG-4147: the stored draft is the music shown only when the two scores are equal (notes, tracks, chords, sections and locks).
bool sameLocks(const Composition& x, const Composition& y) {
    const auto a = orch::lockSummaryOf(x), b = orch::lockSummaryOf(y);
    return a.tracks == b.tracks && a.notes == b.notes && a.chords == b.chords && a.sections == b.sections && a.regions == b.regions;
}
bool sameDraft(const Composition& draft, const Composition& shown) { return ws::sameMusic(draft, shown) && sameLocks(draft, shown); }

constexpr const char* kLeftSongCode = "composer.other_song";
constexpr const char* kNotRecordedCode = "composer.not_recorded";
std::string songHash(const Composition& c) { return sha256Hex(toJson(c).dump()); }
std::string musicHash(const Composition& c) { return songHash(orch::withLocksOf(Composition{}, c)); }  // locks don't count

// The plan and the score that a session starts with, or why it cannot start.
struct StartingScore {
    std::optional<mgl::Project> project;
    std::vector<gen::EngineSwap> swaps;  // MG-4278: the parts of `project` that another engine wrote, or that are silent
    QString why;
    bool lockInTheWay = false;
    bool locksReadable = true;  // MG-4362

    // "Cannot start: ..." or "Not resumed: ..."; a lock in the way also says what the person can do (MG-3947).
    QString refusal(const QString& problem, const QString& lock) const {
        if (!lockInTheWay) return problem.arg(why);
        if (!locksReadable) return lock.arg(why) + QLatin1Char(' ') + QObject::tr("Nothing was sent.") + QLatin1Char(' ') + LockInTheWay::wayOut(QObject::tr("start again"));
        return lock.arg(why) + QLatin1Char(' ') + QObject::tr("Nothing was sent. Unlock it, or start from a plan of the open song.");
    }
};

// MG-3947: over the locks of the open song, so that the session's changes keep what the person locked.
StartingScore compilePlan(const QString& text, const gen::PadBassGuard& guard, const Composition& song) {
    StartingScore out;
    auto parsed = mgl::parseText(text.toStdString());
    if (!parsed.ok()) {
        out.why = parsed.diagnostics.empty() ? QStringLiteral("the plan does not parse") : q(mgl::formatDiagnostic(parsed.diagnostics.front()));
        return out;
    }
    mgl::CompileOptions options;
    options.guardPadBass = guard.on;  // MG-1544: stored with the score, so every plan of the session keeps it
    options.oneNoteRiff = guard.oneNoteRiff;
    auto c = orch::compileOverSong(*parsed.document, options, song);
    if (!c.lockReason.empty()) {
        out.why = q(c.lockReason);
        out.lockInTheWay = true;
        out.locksReadable = regionLocksOf(song).ok();
        return out;
    }
    if (!c.made.ok()) {
        out.why = c.made.diagnostics.empty() ? QStringLiteral("the plan does not compile") : q(mgl::formatDiagnostic(c.made.diagnostics.front()));
        return out;
    }
    out.project.emplace();
    out.project->plan = *parsed.document;
    out.project->score = std::move(*c.made.composition);
    out.swaps = mgl::engineSwaps(c.made);
    return out;
}

QTableWidget* makeTable(QWidget* parent, const QStringList& headers, const QString& name, const QString& accessible) {
    auto* t = new QTableWidget(0, static_cast<int>(headers.size()), parent);
    t->setHorizontalHeaderLabels(headers);
    t->setObjectName(name);
    t->setAccessibleName(accessible);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    t->setCornerButtonEnabled(false);
    for (auto* b : t->findChildren<QAbstractButton*>()) b->setAccessibleName(accessible + QObject::tr(" (corner)"));  // internal corner button
    return t;
}

bool awaiting(orch::ProposalStatus s) { return s == orch::ProposalStatus::Staged || s == orch::ProposalStatus::Restaged; }

// MG-611 follow-up: the resume record of a durable run (workspace draft; no provider, consent or credential data).
constexpr const char* kResumeDraftKey = composer::kRunRecordDraftKey;
constexpr const char* kResumeSchema = "mg.composer.resume/1";
// MG-1313: a run with a role that is offline by its settings. A program that doesn't know these settings would ask the AI for the role, and
// it could be paid for; it doesn't know this name either, so it refuses to resume the run.
constexpr const char* kResumeSchemaOffline = "mg.composer.resume/2";
constexpr std::size_t kMaxResumePlanBytes = 256 * 1024;

// MG-4378: a proposal of the run is the person's own step. A run without a usable id (an older record) stores as before.
std::optional<ws::PersonsStep> personsStep(const std::string& run) {
    if (run.empty() || run.size() > 64) return std::nullopt;
    return ws::PersonsStep{ws::Actor::user(), run};
}

std::string newRunId(const std::string& previous) {
    std::string id = "c" + std::to_string(QDateTime::currentMSecsSinceEpoch());
    for (qint64 bump = 1; id == previous; ++bump) id = "c" + std::to_string(QDateTime::currentMSecsSinceEpoch() + bump);
    return id;
}

}  // namespace

// MG-832 (R6-256): the run's provider gate (see composer_session.h). Thread-safe: the run sends on its worker thread,
// Cancel and close come from the GUI thread.
class RunProviderGate : public ai::ModelProvider {
public:
    // MG-4749: `gate` decides about each request (paused: it waits; stopped or a stored stop: nothing is sent).
    // MG-4740: `locks` is the last question before each request.
    // MG-4969: `keep` stores the paid answer of another model, which the run doesn't use.
    using KeepOther = std::function<Status(const std::string& role, const ai::StructuredResponse&)>;
    // MG-5429: `keyCheck` is StructuredRequest::keyCheck of every request.
    using KeyCheck = std::function<Status(const std::string& key)>;
    RunProviderGate(std::shared_ptr<ai::ModelProvider> inner, std::shared_ptr<orch::RunSendGate> gate, std::function<Status()> locks, KeepOther keep,
                    KeyCheck keyCheck)
        : inner_(std::move(inner)), gate_(std::move(gate)), locks_(std::move(locks)), keep_(std::move(keep)), keyCheck_(std::move(keyCheck)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return inner_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    std::optional<ai::ProviderFailure> refusalBeforeSend(const ai::StructuredRequest& req) const override {  // MG-4314
        return inner_->refusalBeforeSend(req);
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (ai::mayCharge(*inner_) && !req.recorded)  // MG-4749: a paid answer always has a stored place
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::PolicyRefused, orch::kNoPlaceCode,
                                                             "the song has no place to keep this answer, so nothing was sent"));
        orch::GatedRequest one(gate_);
        if (one.ask(ai::SendAsk::WhenAllowed) != ai::SendAnswer::Yes)
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled",
                                                             "the session was cancelled before request; nothing was sent"));
        ai::StructuredRequest asked = req;
        asked.keyCheck = keyCheck_;
        asked.lastCheck = [locks = locks_, own = req.lastCheck]() -> Status {
            if (Status st = locks ? locks() : okStatus(); !st.ok()) return st;
            return own ? own() : okStatus();
        };
        if (auto f = ai::refusedAtLast(asked)) return ai::failedResponse(*this, std::move(*f));
        asked.askToSend = [&one](ai::SendAsk a) { return one.ask(a); };  // the layers inside answer before send() returns
        ai::StructuredResponse r = inner_->send(asked);
        // MG-4227: Offline chosen in this window also stops it; that call then ends as net.uncertain_delivery.
        const bool stopped = r.failure.kind == ai::FailureKind::Cancelled || (gate_->stopped() && r.failure.code == "net.uncertain_delivery");
        if (!r.ok && stopped && !ai::failedBeforeSending(r.failure)) stoppedInFlight_ = true;
        if (ai::answeredByOtherModel(r))
            if (const Status kept = keep_(req.role, r); !kept.ok()) r.failure.message += ". The answer could not be kept in the song: " + kept.error().message;
        return r;
    }
    void cancel() override {
        gate_->stop();
        if (gate_->inFlight()) inner_->cancel();  // only a request in flight is cancelled; an idle connection is left alone
    }
    void resetCancel() override { inner_->resetCancel(); }
    bool sharesTrackNames() const override { return inner_->sharesTrackNames(); }
    std::int64_t waitBeforeSendMs() const override { return gate_->inFlight() ? inner_->waitBeforeSendMs() : 0; }  // MG-4822
    bool stoppedInFlight() const { return stoppedInFlight_; }
    bool inFlight() const { return gate_->inFlight() && inner_->waitBeforeSendMs() <= 0; }  // MG-4822: held back, so not sent yet

private:
    std::shared_ptr<ai::ModelProvider> inner_;
    std::shared_ptr<orch::RunSendGate> gate_;
    std::function<Status()> locks_;
    KeepOther keep_;
    KeyCheck keyCheck_;
    std::atomic<bool> stoppedInFlight_{false};
};

// MG-4044: the open song for the run. The window's thread puts it here, the run's thread reads it.
class OpenSong {
public:
    void show(std::shared_ptr<const Composition> song) {
        std::lock_guard lock(m_);
        song_ = std::move(song);
    }
    std::shared_ptr<const Composition> get() const {
        std::lock_guard lock(m_);
        return song_;
    }

private:
    mutable std::mutex m_;
    std::shared_ptr<const Composition> song_;
};

// ======================================================================= service

ComposerSessionService::ComposerSessionService(StudioDocument* doc, QObject* parent) : QObject(parent), doc_(doc) {
    openSong_ = std::make_shared<OpenSong>();
    connect(doc_, &StudioDocument::changed, this, [this] {
        if (isRunning() && !doc_->otherSongComing()) showSongToRun();
        // MG-4045: the offered plan was checked against the song as it was. A refused edit tells of a change too, so compare.
        if (offer_ && toJson(doc_->comp()).dump() != offer_->song) {
            if (status_ == offer_->message) setStatus(tr("The song has changed since the start was refused. Start again."));
            offer_.reset();
            emit updated();
        }
    });
    const auto otherSong = [this] {
        followsSong_ = false;
        openSong_->show(nullptr);
    };
    // MG-4399: the song was saved, so what could not be saved with it before is tried again. From the event loop: never inside
    // the save that reports this.
    connect(doc_, &StudioDocument::saveStateChanged, this, [this] {
        const auto state = doc_->saveView().state;
        if (savingAnswers_ || retryQueued_ || (state != ws::SaveState::Saved && state != ws::SaveState::Clean)) return;
        if (!persistsHere() || (waitingUnstored() == 0 && unstoredRejections_.empty() && recordSaved_)) return;
        retryQueued_ = true;
        QMetaObject::invokeMethod(this, [this] {
            retryQueued_ = false;
            (void)saveUnsavedAnswers();  // MG-2900: a rejection too
        }, Qt::QueuedConnection);
    });
    connect(doc_, &StudioDocument::songLoaded, this, otherSong);
    connect(doc_, &StudioDocument::projectOpened, this, otherSong);
    // MG-4749: Open, New, Import, Undo and Redo can show another song. In a song folder it is a new version (songLoaded).
    // Another branch tells only of a change. The run asks for itself too, directly before each request (openSendGate).
    connect(doc_, &StudioDocument::changed, this, [this] {
        if (!doc_->otherSongComing()) followShownSong();
    });
    connect(doc_, &StudioDocument::songLoaded, this, &ComposerSessionService::followShownSong);
    connect(doc_, &StudioDocument::projectOpened, this, &ComposerSessionService::followShownSong);
    watcher_ = new QFutureWatcher<void>(this);
    waitNotice_ = std::make_unique<WaitNotice>([this] { return status_; }, [this](const QString& s) {
        setStatus(s);
        emit updated();
    }, [this](int seconds) {
        return tr("Waiting %1 s before the next request (%2): the provider asked for this pause after too many requests. That request has "
                  "not been sent yet; Cancel now adds no cost.")
            .arg(seconds)
            .arg(providerMode_);
    });
    connect(watcher_, &QFutureWatcher<void>::finished, this, [this] {
        waitNotice_->stop();
        endTold_ = true;
        judgeUnstoredAnswer();
        finishRefresh();
        persist();  // MG-330: outcomes are saved before they are listed as approvable in a later panel or session
        noteUnsavedAnswer();  // MG-4103 (reader K 1)
        settleResumeRecord();  // MG-611 follow-up
        if (const auto why = sendGate_ ? sendGate_->refusal() : std::nullopt; why && why->code == kLeftSongCode) leftSong_ = true;
        if (leftSong_) tellLeftSong();
        followRecord();
        (void)noteOffer();
        emit updated();
    });
    setStatus(tr("Offline by default. Start a session from a brief or from the current MGL plan."));
}

// MG-4749: another branch, or another song. An edit of the run's own song is neither: its changes are refused at Approve.
bool ComposerSessionService::awayFromItsSong() const {
    return doc_->activeBranchId() != docBranch_ || (doc_->shownSong() != runSong_ && songChangedSinceStart());
}

// After a restart Undo or Restore can show a version that nobody has named: an older one of this song, or another song.
bool ComposerSessionService::mayBeItsSong() const {
    if (!awayFromItsSong() || doc_->activeBranchId() != docBranch_) return false;
    const int shown = doc_->shownSong();
    return !doc_->sureOfSong(shown) || (!doc_->sureOfSong(runSong_) && shown <= runLastSong_);  // a song opened since is another one
}

ComposerSessionService::Where ComposerSessionService::noteWhere() {
    const std::uint64_t change = doc_->shownMark()->change;
    const Where w = !awayFromItsSong() ? Where::ItsSong : mayBeItsSong() ? Where::MayBeAnother : Where::Left;
    noted_ = change << 3 | (lockInTheWayOf(QString()).isEmpty() ? 0u : kLocked) | static_cast<std::uint64_t>(w);
    return w;
}

// An edit is under way for a moment only, and is noted at its end. A run that comes just then waits for that and not for a busy window.
std::optional<std::uint64_t> ComposerSessionService::settledNote(const StudioDocument::ShownMark& mark) const {
    for (int i = 0;; ++i) {
        const std::uint64_t noted = noted_;  // read first: a change after it makes the counts differ
        if (mark.underWay == 0 && mark.change == noted >> 3) return noted;
        if (i == 50 || *closing_ || QThread::currentThread() == thread()) return std::nullopt;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

// The changes of a run could not be applied to another song, so the run is stopped. The same music (the song loaded again)
// leaves it going, and a paused run waits while the person looks at another branch: it sends nothing, and Resume compares.
void ComposerSessionService::followShownSong() {
    followRecord();
    if (!coordinator_) return tellOffer();
    if (noteWhere() == Where::ItsSong) {
        if (doc_->shownSong() != runSong_ && !songChangedSinceStart()) runSong_ = doc_->shownSong();
        if (!isRunning()) followsSong_ = true;
        if (isRunning()) {
            if (!saysOtherVersion_ || !isPaused()) return;
            showPause();  // back on the run's version
            return emit updated();
        }
        if (!leftSong_) return tellOffer();
        tellLeftSong();
    } else {
        const bool waits = isPaused() && !docBranch_.isEmpty() && doc_->activeBranchId() != docBranch_;
        if (!isRunning()) return tellOffer();
        if (leftSong_ || waits) return;
        if (mayBeItsSong()) {  // the person decides: go back and resume, or cancel
            if (provider_) (void)pause();
            return;
        }
        leftSong_ = true;
        cancel();
        setStatus(tr("Another song or branch is open now, so the run was stopped. ") + status_);
    }
    emit updated();
}

// The record of an interrupted run belongs to its branch: the one of the branch shown is offered.
void ComposerSessionService::followRecord() {
    if (isRunning() || !doc_->workspaceService() || recordBranch_ == doc_->activeBranchId()) return;
    loadResumeRecord();
}

// Another song or branch is shown and no run goes on there. The text names the run that Resume interrupted run would start.
void ComposerSessionService::tellOffer() {
    if (offerSong_ == doc_->shownSong() && offerBranch_ == doc_->activeBranchId()) return;  // an edit: nothing is read or stored for it
    const QString before = offeredRun_;
    const ResumeInfo i = noteOffer();
    if (runGoing()) {  // MG-4765: its plan waits for the person; whether Resume is there to say so depends on the branch shown
        if (!awayFromItsSong()) finishRefresh();
        return emit updated();
    }
    if (offeredRun_ == before) return;
    if (offeredRun_.isEmpty()) {
        setStatus(tr("Run %1 cannot be resumed here: ").arg(before) + (i.lockChange.isEmpty() ? i.reason + QLatin1Char('.') : i.lockChange));
    } else {
        int waiting = 0;
        if (docBranch_ == doc_->activeBranchId())
            for (const auto& r : proposalRows()) waiting += r.approvable ? 1 : 0;
        setStatus(songOpenAgain(offeredRun_, waiting));
    }
    emit updated();
}

ComposerSessionService::ResumeInfo ComposerSessionService::noteOffer() {
    offerSong_ = doc_->shownSong();
    offerBranch_ = doc_->activeBranchId();
    ResumeInfo i = resumeInfo();
    offeredRun_ = i.available ? i.runId : QString();
    return i;
}

QString ComposerSessionService::songOpenAgain(const QString& run, int waiting) const {
    return tr("The song of run %1 is open again. ").arg(run) +
           (waiting > 0 ? tr("%n change(s) from its answers await your approval. ", nullptr, waiting) : QString()) +
           (resumeInfo().available ? resumeHint(tr("Choose Resume interrupted run to go on")) : QString());
}

// The run has ended. Its answers were stored with its own version of the song, or the person reads that they are not.
void ComposerSessionService::tellLeftSong() {
    if (!awayFromItsSong()) {
        leftSong_ = false;
        int waiting = 0;
        for (const auto& r : proposalRows()) waiting += r.approvable ? 1 : 0;
        setStatus(songOpenAgain(q(runId_), waiting));
        (void)noteOffer();
        return;
    }
    QString kept;
    const bool inTheTab = notRecorded_->answer && lostAnswerInTab();  // MG-5292: the status says where the last answer is
    if (!inTheTab && coordinator_ && coordinator_->usage().providerCalls > 0)
        kept = persistsHere() && waitingUnstored() == 0 && (recordSaved_ || (!recorded_.empty() && !answerBroughtNothing()))
                   ? tr(" Answers that arrived are stored with the song and branch they were made for: go back there to use them.")
                   : tr(" Answers that arrived could not be stored in a song folder: they are lost when the studio closes.");
    if (!unstoredRejections_.empty())  // MG-2900
        kept += unstoredRejections_.size() == 1
                    ? tr(" A rejection isn't stored yet: the next save of the song it was made in tries to store it.")
                    : tr(" %1 rejections aren't stored yet: the next save of the song they were made in tries to store them.").arg(unstoredRejections_.size());
    setStatus(tr("Another song or branch is open now, so the run was stopped. ") + status_ + kept);
}

ComposerSessionService::~ComposerSessionService() {
    *closing_ = true;  // MG-4103: a run waiting for its answer to be stored stops instead of waiting for this thread
    if (sendGate_) sendGate_->stop();  // MG-4749: a paused run ends too
    if (coordinator_) coordinator_->cancel();
    if (runSignal_) runSignal_->cancel();  // MG-832: closing stops the provider request in flight instead of waiting for it
    watcher_->waitForFinished();
    releaseRunProvider();
}

void ComposerSessionService::releaseRunProvider() {
    runBinding_.reset();  // the binding refers to the gate: unregister it first
    runSignal_.reset();
    runGate_.reset();
}

bool ComposerSessionService::isRunning() const { return watcher_->isRunning(); }
void ComposerSessionService::waitForRun() {
    // MG-4103: the run hands each answer to this thread to be stored, so the wait keeps processing events.
    while (isRunning()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(2);
    }
    watcher_->waitForFinished();
}

// MG-4765: what the session records and says about its run. When a start is refused and the run before is still here, that run gets it back.
struct ComposerSessionService::KeepsRun {
    explicit KeepsRun(ComposerSessionService& s)
        : s(s), params(s.params_), origin(s.origin_), run(s.runId_), mode(s.providerMode_), profile(s.providerProfile_), model(s.providerModel_) {}
    ~KeepsRun() {
        if (started || !s.coordinator_) return;
        s.params_ = params;
        s.origin_ = origin;
        s.runId_ = run;
        s.providerMode_ = mode;
        s.providerProfile_ = profile;
        s.providerModel_ = model;
    }
    KeepsRun(const KeepsRun&) = delete;
    KeepsRun& operator=(const KeepsRun&) = delete;
    ComposerSessionService& s;
    StartParams params;
    QString origin;
    std::string run;
    QString mode, profile, model;
    bool started = false;
};

bool ComposerSessionService::startFromBrief(const StartParams& p) {
    if (isRunning()) {
        setRefusal(tr("A session is running; cancel it first."));
        emit updated();
        return false;
    }
    offer_.reset();
    durableSession_.reset();  // MG-4749: this run is not the AI song's before it
    auto seed = compilePlan(QString::fromUtf8(kSessionSeedPlan), gen::PadBassGuard{doc_->newSongGuard(), {}}, doc_->comp());
    if (!seed.project) {
        if (seed.lockInTheWay) offer_ = planOfTheSong();
        if (offer_) {
            setRefusal(tr("Not started: %1.").arg(seed.why) + QLatin1Char(' ') +
                      tr("Nothing was sent. Unlock it, or start from the plan \"%1\" of the open song with the button below.").arg(offer_->title));
            offer_->message = status_;
        } else {
            setRefusal(seed.refusal(tr("Cannot start: %1"), tr("Not started: %1.")));
        }
        emit updated();
        return false;
    }
    if (!mayReplaceSession()) return false;
    orch::CompositionBrief brief;
    if (!p.genre.isEmpty()) brief.genre = p.genre.toStdString();
    brief.durationSeconds = p.durationSeconds;
    brief.title = "Composer session";
    KeepsRun before(*this);
    params_ = p;
    origin_ = QStringLiteral("brief");
    return before.started = start(std::move(*seed.project), brief);
}

LockInTheWay ComposerSessionService::lockObstacleOf(const QString& planText) const {
    if (!mgl::compositionHasLocks(doc_->comp())) return {};
    // Region locks that cannot be read stop every plan, also when there is no text to try yet.
    if (planText.isEmpty() && regionLocksOf(doc_->comp()).ok()) return {};
    const auto made = compilePlan(planText.isEmpty() ? QString::fromUtf8(kSessionSeedPlan) : planText, gen::padBassGuardFor(&doc_->comp(), doc_->stepGuard(), {}), doc_->comp());
    if (!made.lockInTheWay) return {};
    return {made.why, made.locksReadable};
}

// MG-4740: a role may add tracks and bars, so a lock that can be read never refuses every answer (each role's own part: MG-4357).
// Region locks that cannot be read refuse every change.
// The run reads what the window's thread noted, as it does for the song shown; only a lock or a change is asked for there.
Status ComposerSessionService::lockBeforeSend(const StudioDocument::ShownMark& mark) {
    if (const auto noted = settledNote(mark); noted && !(*noted & kLocked) && static_cast<Where>(*noted & 3) != Where::Left) return okStatus();
    return inWindowThread<Status>(closing_, [this]() -> Status {
        // MG-4749: another song's locks say nothing about this run; the run is stopped or waits (followShownSong).
        if (const Where w = noteWhere(); w == Where::Left) return Status::fail(kLeftSongCode, "another song or branch is open; nothing was sent");
        else if (w == Where::MayBeAnother) return okStatus();
        const QString lock = lockInTheWayOf(QString());
        return lock.isEmpty() ? okStatus() : Status::fail("session.locked", (tr("nothing was sent: %1").arg(lock)).toStdString());
    }, Status::fail(orch::kRunStoppedCode, "the session closed"));
}

// MG-4969: listed in AI activity under "Refused AI answers", with its notes when it has any. Without a song folder nothing of a
// session is kept.
Status ComposerSessionService::keepOtherModelAnswer(const ai::StructuredResponse& answer, const QString& folder) {
    return inWindowThread<Status>(closing_, [&answer, folder, this]() -> Status {
        if (doc_->workspaceFolder() != folder) return Status::fail(kLeftSongCode, "another song is open");  // never into that one
        ws::WorkspaceService* svc = doc_->workspaceService();
        if (!svc) return okStatus();
        if (svc->readOnly()) return Status::fail("ws.service.read_only", "the song folder is read-only");
        auto& ids = ws::processIdGenerator();
        auto task = ids.next<ws::IdKind::Task>();
        if (!task.ok()) return task.error();
        orch::RefusedAnswer kept;
        if (auto j = ai::parseStructuredReply(answer.refusedText, false); j.ok() && j.value().isObject())
            kept = orch::describeRefusedAnswer(docBaseScore_, j.value(), {});
        kept.title = tr("AI session %1: an answer of another model").arg(q(runId_)).toStdString();
        kept.of = runId_;
        kept.task = task.value();
        kept.code = answer.failure.code;
        kept.reasons = {answer.failure.message};
        kept.model = answer.model;
        kept.mock = answer.isMock;
        return orch::keepRefusedAnswer(*svc, ids, kept, ws::utcNow());
    }, Status::fail(orch::kRunStoppedCode, "the session closed"));
}

// MG-4045: the text of the plan panel, when it is the plan of the open song: the same tracks, and a session over it would keep
// every lock. The panel can hold the plan of another song, because loading a song does not change its text.
std::optional<ComposerSessionService::PlanOffer> ComposerSessionService::planOfTheSong() const {
    constexpr int kMostOfATitle = 40;
    PlanOffer out;
    out.text = planSupplier_ ? planSupplier_() : QString();
    if (out.text.trimmed().isEmpty()) return std::nullopt;
    const Composition& song = doc_->comp();
    const auto compiled = compilePlan(out.text, gen::padBassGuardFor(&song, doc_->stepGuard(), {}), song);
    if (!compiled.project) return std::nullopt;
    const auto names = [](const Composition& c) {
        std::multiset<std::string> all;
        for (const Track& t : c.tracks) all.insert(t.name);
        return all;
    };
    if (names(compiled.project->score) != names(song)) return std::nullopt;
    out.title = q(compiled.project->plan.title.value_or(std::string())).simplified();
    if (out.title.isEmpty()) out.title = tr("untitled");
    if (out.title.size() > kMostOfATitle) out.title = out.title.left(kMostOfATitle) + QStringLiteral("...");
    out.song = toJson(song).dump();
    return out;
}

bool ComposerSessionService::startOfferedPlan(const StartParams& p) {
    if (!offer_ || isRunning()) return false;
    if ((planSupplier_ ? planSupplier_() : QString()) != offer_->text) {
        offer_.reset();
        setRefusal(tr("Not started: the plan was changed after it was offered. Look at it and start again. Nothing was sent."));
        emit updated();
        return false;
    }
    return startFromPlan(p);
}

bool ComposerSessionService::startFromPlan(const StartParams& p) {
    if (isRunning()) {
        setRefusal(tr("A session is running; cancel it first."));
        emit updated();
        return false;
    }
    const QString text = planSupplier_ ? planSupplier_() : QString();
    if (text.trimmed().isEmpty()) {
        offer_.reset();
        setRefusal(tr("Cannot start: there is no MGL plan. Write one in the MGL plan panel or start from a brief."));
        emit updated();
        return false;
    }
    durableSession_.reset();  // MG-4749
    return startFromPlanText(text, p);
}

bool ComposerSessionService::startFromPlanText(const QString& text, const StartParams& p, std::shared_ptr<ai::ModelProvider> provider, const QString& model,
                                               const QString& profile) {
    if (isRunning()) {
        setRefusal(tr("A session is running; cancel it first."));
        emit updated();
        return false;
    }
    offer_.reset();
    if (text.trimmed().isEmpty()) {
        setRefusal(tr("Cannot start: the plan is empty."));
        emit updated();
        return false;
    }
    if (planTextHoldsKey(text.toStdString())) {  // MG-5023: the run's record and its versions would keep it
        setStatus(tr("Cannot start: %1").arg(q(keyIssueText("plan text"))));
        emit updated();
        return false;
    }
    auto compiled = compilePlan(text, gen::padBassGuardFor(&doc_->comp(), doc_->stepGuard(), {}), doc_->comp());
    auto& project = compiled.project;
    if (!project) {
        setRefusal(compiled.refusal(tr("Cannot start: %1"), tr("Not started: %1.")));
        emit updated();
        return false;
    }
    if (!mayReplaceSession()) return false;
    KeepsRun before(*this);
    params_ = p;
    origin_ = QStringLiteral("plan");
    planText_ = text;  // MG-611 follow-up: kept with a durable run so the person can resume it
    planGuard_ = gen::padBassGuardOf(project->score).on;
    overrideProvider_ = p.useProvider ? std::move(provider) : nullptr;
    overrideModel_ = model;
    overrideProfile_ = profile;
    const bool started = before.started = start(std::move(*project), p.leadBrief, compiled.swaps);  // MG-1589: a brief only when lead_composer is listed
    overrideProvider_.reset();
    return started;
}

ComposerSessionService::ProviderGrant ComposerSessionService::grantProvider() {
    ProviderGrant g;
    if (!providerSupplier_) {
        g.notice = tr("Offline: no provider is configured.");
        return g;
    }
    auto access = nextAccess_ ? std::move(*nextAccess_) : providerSupplier_();
    nextAccess_.reset();
    if (!access.provider) {
        g.notice = tr("Offline: provider unavailable (%1).").arg(access.unavailable);
        return g;
    }
    std::shared_ptr<ai::ModelProvider> inner = access.provider;
    g.profile = q(ai::providerKindName(inner->capabilities().kind));
    g.model = (access.model.isEmpty() ? access.request.model : access.model).trimmed();
    if (g.model.isEmpty()) g.model = QStringLiteral("unreported");
    g.profileId = access.profile;  // MG-1313
    if (inner->capabilities().requiresConsent) {
        if (!consentStore_) {
            g.notice = tr("Offline: provider use needs consent and no consent store is available.");
            return g;
        }
        if (confirmRecipient(*consentStore_, access.request, true, tr("a composer session"), consentPrompter_, nullptr) == qt::ConsentScope::None) {
            g.notice = tr("Offline: network use was not allowed; nothing is sent.");
            return g;
        }
        // The gate refers to the inner provider: one holder keeps both alive as long as the returned pointer.
        struct Holder {
            std::shared_ptr<ai::ModelProvider> inner;
            std::shared_ptr<qt::ConsentGatedProvider> gate;
        };
        auto h = std::make_shared<Holder>();
        h->inner = inner;
        h->gate = std::make_shared<qt::ConsentGatedProvider>(*h->inner, *consentStore_, access.request);
        g.provider = std::shared_ptr<ai::ModelProvider>(h, h->gate.get());
    } else {
        if (consentStore_ && !access.request.destination.isEmpty() &&  // MG-1291: another recipient is shown first
            confirmRecipient(*consentStore_, access.request, false, tr("a composer session"), consentPrompter_, nullptr) == qt::ConsentScope::None) {
            g.notice = tr("Offline: the new AI was not confirmed; nothing is sent.");
            return g;
        }
        g.provider = inner;
    }
    return g;
}

// No AI for the run that starts now, and why ("" = none was asked for).
void ComposerSessionService::offlineRun(const QString& why) {
    releaseRunProvider();
    runNetworkKey_.clear();  // MG-4105
    provider_.reset();
    gated_.reset();
    innerProvider_.reset();
    providerMode_ = "offline";
    providerNotice_.clear();  // MG-537
    runProfile_.clear();      // MG-1313

    providerProfile_ = QStringLiteral("offline");
    providerModel_ = QStringLiteral("native-coordinator");
    if (!why.isEmpty()) setStatus(providerNotice_ = why);
}

void ComposerSessionService::chooseProvider(orch::SessionConfig& cfg) {
    offlineRun({});
    if (!params_.useProvider) return;
    if (overrideProvider_) {  // MG-592: the AI song flow's connection (consented by the flow's provider source)
        innerProvider_ = overrideProvider_;
        runProfile_ = overrideProfile_;
        providerProfile_ = q(ai::providerKindName(innerProvider_->capabilities().kind));
        providerModel_ = overrideModel_.trimmed().isEmpty() ? QStringLiteral("unreported") : overrideModel_.trimmed();
        // MG-4227: a handed-in provider was built with the stored network settings of now; a change ends the run too.
        runNetworkKey_ = networkKey_ ? networkKey_() : QString();
    } else {
        const QString netKey = networkKey_ ? networkKey_() : QString();  // MG-4105: the settings the provider is built with
        auto g = grantProvider();
        if (!g.provider) {
            setStatus(providerNotice_ = g.notice);
            return;
        }
        innerProvider_ = g.provider;
        runProfile_ = g.profileId;
        providerProfile_ = g.profile;
        providerModel_ = g.model;
        runNetworkKey_ = netKey;
    }
    // MG-4036 send-rights: material: a session on an imported open song asks once per song and run before its first send,
    // and every request then carries the song's material (the provider chain refuses it otherwise).
    if (doc_) {
        const Composition& song = doc_->comp();
        ws::WorkspaceService* svc = doc_->workspaceService();
        const auto material = ai::sendrights::materialOf(&song, edit::canonicalEventHash(song), svc ? svc->info().id.str() : std::string());
        if (material.imported()) {
            if (QString why; !ai::sendrights::rightsBook().covers(material) && !confirmSendRights(material, &why)) {
                innerProvider_.reset();
                providerProfile_ = QStringLiteral("offline");
                providerModel_ = QStringLiteral("native-coordinator");
                setStatus(providerNotice_ = tr("Offline: %1; nothing is sent.").arg(why));
                return;
            }
            innerProvider_ = std::make_shared<ai::sendrights::MaterialTaggingProvider>(innerProvider_, material);
        }
    }
    runGate_ = std::make_shared<RunProviderGate>(innerProvider_, sendGate_, 
                                                 [this, mark = doc_->shownMark(), account = params_.account, other = otherAccount_]() -> Status {
                                                     if (Status st = account.still(); !st.ok()) {  // MG-5429
                                                         *other = true;
                                                         return st;
                                                     }
                                                     return lockBeforeSend(*mark);
                                                 },  // MG-832
                                                 [this, folder = doc_->workspaceFolder(), lost = notRecorded_](const std::string& role, const ai::StructuredResponse& r) {
                                                     Status kept = keepOtherModelAnswer(r, folder);
                                                     if (!kept.ok()) lost->lost({role, ai::answerForThePerson(r)});  // MG-5292
                                                     return kept;
                                                 },
                                                 [check = params_.account.keyCheck(), other = otherAccount_](const std::string& key) {
                                                     const Status st = check ? check(key) : okStatus();
                                                     if (!st.ok()) *other = true;
                                                     return st;
                                                 });
    runSignal_ = std::make_unique<orch::CancellationSignal>();
    runBinding_ = runSignal_->bindProvider(*runGate_);
    provider_ = runGate_;
    cfg.provider = provider_.get();
    providerMode_ = q(provider_->name()) + (provider_->isMock() ? tr(" (mock provider, protocol test, not a real model)") : QString());
}

bool ComposerSessionService::confirmSendRights(const ai::sendrights::Material& material, QString* why) {
    const std::string route = providerModel_.isEmpty() ? std::string("the AI") : providerModel_.toStdString();
    ws::WorkspaceService* svc = doc_ ? doc_->workspaceService() : nullptr;
    const std::string name = svc ? (svc->info().title.empty() ? svc->info().id.str() : svc->info().title) : std::string("the open song");
    const QString question = q(ai::sendrights::questionText(material, route, name, ai::sendrights::YesCovers::ThisRun));
    bool yes = false;
    if (rightsPrompter_) {
        yes = rightsPrompter_(question);
    } else {
        QMessageBox box(QMessageBox::Question, tr("Imported song"), question, QMessageBox::Yes | QMessageBox::No);
        box.setAccessibleName(tr("Confirm you may send this imported song"));
        box.setDefaultButton(QMessageBox::No);
        box.setEscapeButton(QMessageBox::No);
        yes = box.exec() == QMessageBox::Yes;
    }
    if (!yes) {
        *why = tr("you did not confirm that you may send this imported song (%1)").arg(q(ai::sendrights::kDeclinedCode));
        return false;
    }
    const QString dir = rightsDir_.isEmpty() ? qt::studioAppDataFolder() : rightsDir_;
    const std::int64_t at = QDateTime::currentSecsSinceEpoch();
    if (auto s = ai::sendrights::appendSongRecord(std::filesystem::path(dir.toStdWString()), material, route, at, kWindowRecordWait); !s.ok()) {
        *why = q(s.error().code + ": " + s.error().message);
        return false;
    }
    ai::sendrights::rightsBook().grant(material, route, at);
    return true;
}

QString ComposerSessionService::toolCostNote() {
    return tr("tool-capable providers only; more requests, about 2x the cost");
}

std::shared_ptr<ai::ModelProvider> ComposerSessionService::modelForRun() {
    if (overrideProvider_ || !providerSupplier_) return overrideProvider_;
    nextAccess_ = providerSupplier_();  // grantProvider() takes it
    return nextAccess_->provider;
}

namespace {
std::vector<std::string> rolesThatAsk(std::vector<std::string> roles) {
    std::erase_if(roles, [](const std::string& r) {
        const auto* profile = orch::findRoleProfile(r);
        return !profile || !profile->mayUseProvider;
    });
    return roles;
}

// MG-1313: false when what the person saved leaves nobody who would send something. Roles that never ask have no say in it.
bool anyRoleAsks(const std::vector<std::string>& roles, const orch::RoleRunLimits& limits) {
    const auto asking = rolesThatAsk(roles);
    return asking.empty() || std::any_of(asking.begin(), asking.end(), [&limits](const std::string& r) {
        const auto it = limits.find(r);
        return it == limits.end() || !it->second.offline;
    });
}
}  // namespace

// MG-4749: the record of a run by an older program names no music hash, and that program kept the answers of roles without a task,
// and of requests without tools, only in memory.
QStringList ComposerSessionService::rolesPaidAgain() {
    QStringList out;
    if (!resume_->baseMusic.empty() || !resume_->params.useProvider) return out;
    const auto model = modelForRun();
    nextAccess_.reset();
    if (!model || !ai::mayCharge(*model)) return out;
    orch::SessionConfig cfg;
    cfg.roles = resume_->params.roles;
    for (const auto& r : orch::rolesWithoutRecord(doc_->workspaceService()->store(), ws::SessionId::parse(resume_->session).value(), resume_->run,
                                                  rolesThatAsk(orch::sessionRoleOrder(cfg))))
        out << q(orch::findRoleProfile(r)->title);
    return out;
}

// MG-4749: a paid answer needs a stored place before it is asked for: a task of the role in a saved session of this song. A run
// of the Session tab gets a session of its own for that. Empty: the place is there, or nothing of this run costs money.
QString ComposerSessionService::placeForAnswers(const std::vector<std::string>& runRoles) {
    const auto model = modelForRun();
    if (!model) return {};
    if (!ai::mayCharge(*model)) return resuming_ ? QString() : unreadableRecords(false, true);  // its run would replace the record too
    auto* song = doc_->workspaceService();
    // A resumed run is looked at by itself. First, because a damaged song is open without a lock, so nothing could be stored in it.
    if (!resuming_)
        if (const QString no = unreadableRecords(); !no.isEmpty()) return no;
    if (!song)
        return tr("Not started: this song is not in a song folder, so a paid answer could not be kept. Open or create a song in a song "
                  "folder and start again. Nothing was sent.");
    const auto roles = rolesThatAsk(runRoles);
    Status ready = okStatus();
    if (song->readOnly() || !doc_->workerStoreFactory()) {
        ready = Status::fail("ws.service.read_only", "the song folder is open read-only");
    } else if (durableSession_) {
        ready = orch::ensureRoleTasks(song->store(), *durableSession_, roles);
    } else if (auto made = orch::answerSession(song->store(), doc_->activeBranchId().toStdString(), roles); made.ok()) {
        durableSession_ = made.value();
    } else {
        ready = made.error();
    }
    if (ready.ok()) return {};
    return tr("Not started: the song could not make a place to keep the paid answers: %1 (%2). Nothing was sent.")
        .arg(q(ready.error().message), q(ready.error().code));
}

// MG-4783 (rulings 294, 367): a new run would replace the record of the earlier one, or store its answers among damaged ones.
QString ComposerSessionService::unreadableRecords(bool sendsToo, bool partRead) {
    if (!doc_->workspaceService()) return {};
    followRecord();
    std::string code = recordUnreadable_ ? "composer.resume" : "";
    if (code.empty() && (sendsToo || partRead))
        if (const auto all = ws::recordedLoops(doc_->workspaceService()->store(), {}); !all.ok() && (sendsToo || all.error().code == ws::kPartReadCode))
            code = all.error().code;
    if (code.empty()) return {};
    return tr("Not started: the records of an earlier AI run in this song can't be read (%1), and that run may have sent requests that were "
              "charged. The file is %2. Nothing was sent by this start. You can still start offline.")
        .arg(q(code), QDir::toNativeSeparators(QDir(doc_->workspaceFolder()).filePath(q(ws::kDatabaseFileName))));
}

// MG-611: the session's tool policy. Registry tools come from the in-app registry (material and catalog tools only);
// per-role switches come from the Roles panel; with the AI song flow's adopted durable session, each loop is recorded on
// that session's task of the same role through a store opened on the run's own thread (SQLite stores are thread-bound).
std::shared_ptr<const orch::RoleToolPolicy> ComposerSessionService::buildToolPolicy() {
    if (!toolRegistry_) toolRegistry_ = std::make_shared<mcp::ToolRegistry>(mcp::inAppRegistry());
    auto policy = std::make_shared<orch::RoleToolPolicy>();
    policy->maxTurnsPerRole = params_.toolTurns;  // MG-1593
    auto registry = toolRegistry_;
    auto resolve = mcp::registryToolResolver(*registry);
    policy->registryTool = [registry, resolve](const orch::RoleToolEntry& e) { return resolve(e); };
    // MG-1375: whichever of the two reads fails, no role gets a tool loop in this run, also after a resume, and the run says so.
    const bool wereRead = toolsOffWhy_.empty();
    if (toolsDisabled_ && toolsOffWhy_.empty()) {
        if (auto off = toolsDisabled_(); off.ok()) policy->disabledRoles = std::move(off).take();
        else toolsOffWhy_ = off.error().message.empty() ? off.error().code : off.error().message;
    }
    if (inputMultiples_ && toolsOffWhy_.empty()) {
        if (auto limits = inputMultiples_(); limits.ok()) policy->inputMultiples = std::move(limits).take();
        else toolsOffWhy_ = limits.error().message.empty() ? limits.error().code : limits.error().message;
    }
    if (wereRead && !toolsOffWhy_.empty()) toolsOffSinceResume_ = resuming_;
    if (!toolsOffWhy_.empty())
        for (const auto& r : orch::builtinRoleProfiles()) policy->disabledRoles.insert(r.id);
    policy->runner = recordingRunner();  // start() gives the same one to the requests without tools, so attempts are counted once
    if (policy->runner)
        policy->loopLabel = "durably on the AI song session's task of the role, run " + runId_ +
                            " (resumable after an interruption; in memory when the role has no task and the model is free)";
    return policy;
}

// MG-611 follow-up: stable loop ids per (run, role, attempt), so the person can resume an interrupted run.
std::optional<orch::DurableRoleLoopConfig> ComposerSessionService::loopRecords() const {
    const StudioDocument::WorkerStoreFactory openStore = doc_->workerStoreFactory();
    if (!durableSession_ || !openStore) return std::nullopt;
    orch::DurableRoleLoopConfig c;
    c.openStore = [openStore]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
        auto s = openStore();  // this run's thread gets its own connection
        if (!s.ok()) return s.error();
        return std::shared_ptr<ws::WorkspaceStore>(std::move(s).take());
    };
    c.taskFor = loopTaskResolver_ ? loopTaskResolver_ : orch::sessionRoleTask(*durableSession_);
    c.runId = runId_;
    c.asked = ai::AnsweredBy{providerModel_.toStdString(), providerProfile_.toStdString()};  // MG-4765
    if (resuming_ && resume_ && !resume_->model.name.empty()) c.unnamedAnswersBy = ai::AnsweredBy{resume_->model.name, resume_->model.provider};
    c.resumed = resuming_;
    return c;
}

orch::ToolLoopRunner ComposerSessionService::recordingRunner() {
    auto c = loopRecords();
    if (!c) return {};
    c->onNotRecorded = [what = notRecorded_](const orch::UnrecordedAnswer& a) {
        if (a.reply) return what->lost({a.role, a.text, a.used});
        const std::scoped_lock l(what->mutex);
        what->request = true;
    };
    c->onUnread = [what = notRecorded_](const Error& why) {
        const std::scoped_lock l(what->mutex);
        if (!what->unread) what->unread = why;
    };
    if (resuming_) c->mayAskAgain = [this](const orch::RoleAskedAgain& role) { return mayAskAgain(role); };
    return orch::durableRoleLoopRunner(std::move(*c));
}

namespace {
QString roleTitle(const std::string& role) {
    const auto* profile = orch::findRoleProfile(role);
    return q(profile ? profile->title : role);
}
}  // namespace

// MG-1313: which roles of a resumed run are offline by their settings now and were answered before the stop.
void ComposerSessionService::noteStoredRoles(const orch::SessionConfig& cfg) {
    if (!resuming_ || !cfg.storedRequest) return;
    storedPaid_ = resume_ && resume_->requests == "recorded";
    QStringList names;
    for (const auto& off : setOffline_) {
        const auto* profile = orch::findRoleProfile(off.role);
        const auto first = profile && profile->mayUseProvider ? cfg.storedRequest(off.role, 1, 1) : std::nullopt;
        if (!first || first->answered == 0) continue;
        storedRoles_.push_back({off.role, off.reason, first->complete});
        names << roleTitle(off.role);
    }
    if (names.isEmpty()) return;
    std::erase_if(setOffline_, [this](const auto& off) {  // named as done offline only when it was (tellStoredRoles)
        return std::any_of(storedRoles_.begin(), storedRoles_.end(), [&](const StoredRole& s) { return s.role == off.role && s.complete; });
    });
    storedNotice_ = QLatin1Char(' ') + (names.size() == 1 ? tr("The answer that %1 gave before the stop is used; nothing new is sent for it.")
                                                          : tr("The answers that %1 gave before the stop are used; nothing new is sent for them."))
                                           .arg(names.join(QStringLiteral(", ")));
    roleNotice_ += storedNotice_;
}

ComposerSessionService::StoredUse ComposerSessionService::storedUse(const std::string& role) const {
    if (!coordinator_) return StoredUse::NotReached;
    const auto& changes = coordinator_->proposals();
    StoredUse use = std::any_of(changes.begin(), changes.end(), [&](const auto& p) { return p.role == role && p.author.kind == orch::ProposalAuthorKind::Provider; })
                        ? StoredUse::Used : StoredUse::NotReached;
    for (const auto& o : coordinator_->roleOutcomes()) {
        // MG-1375: `role` is the role the person set (the turn); its reviews are asked under other roles' names.
        if ((o.step.empty() ? o.role : o.step) != role || use == StoredUse::Used) continue;
        const std::string& why = o.fallbackReasonCode;
        const bool judged = why == orch::kFallbackInvalidAnswer || why == orch::kFallbackRefusal || why == orch::kFallbackTruncated;
        if (o.source != "offline") use = StoredUse::Used;
        else if (o.fallback && judged) use = StoredUse::NotUsable;
        else if (use == StoredUse::NotReached) use = StoredUse::Failed;
    }
    return use;
}

// After the run: what became of these answers. The person has paid for them.
void ComposerSessionService::tellStoredRoles() {
    if (storedRoles_.empty() || !coordinator_ || coordinator_->status() == orch::SessionStatus::Idle) return;
    roleNotice_.remove(storedNotice_);
    QStringList used, kept;
    for (const auto& s : storedRoles_) {
        const StoredUse use = storedUse(s.role);
        if (use == StoredUse::Used) used << roleTitle(s.role);
        else if (use != StoredUse::NotReached && s.complete && std::none_of(setOffline_.begin(), setOffline_.end(), [&](const auto& x) { return x.role == s.role; }))
            setOffline_.push_back({s.role, s.reason});  // so the program's own algorithms did its work
        if (use == StoredUse::Failed && s.complete) kept << roleTitle(s.role);
    }
    const QString one = storedPaid_ ? tr("paid answer") : tr("answer"), more = storedPaid_ ? tr("paid answers") : tr("answers");
    if (!used.isEmpty())
        setStatus(status_ + QLatin1Char(' ') +
                  (used.size() == 1 ? tr("The %1 of %2 from before the stop was used; nothing new was sent for it.").arg(one, used.front())
                                    : tr("The %1 of %2 from before the stop were used; nothing new was sent for them.").arg(more, used.join(QStringLiteral(", ")))));
    if (!kept.isEmpty())
        setStatus(status_ + QLatin1Char(' ') +
                  (kept.size() == 1 ? tr("The %1 of %2 from before the stop could not be used now. It stays in the song, and the run is kept.").arg(one, kept.front())
                                    : tr("The %1 of %2 from before the stop could not be used now. They stay in the song, and the run is kept.").arg(more, kept.join(QStringLiteral(", ")))));
}

// MG-4765 (ruling 366): a role that the look before the run could not see, because it comes after a decision about the plan.
bool ComposerSessionService::mayAskAgain(const orch::RoleAskedAgain& role) {
    const QString title = roleTitle(role.role);
    askAgain_->noCallsLeft = role.callsLeft == 0;
    if (role.callsLeft > 0) {
        if (askAgain_->agreed.count(role.role)) return true;
        const QStringList answered = role.answered ? QStringList{title} : QStringList(), open = role.withoutAnswer ? QStringList{title} : QStringList();
        if (inWindowThread<bool>(closing_, [this, answered, open] { return askAgainPrompter_ && askAgainPrompter_(answered, open, paidRun_, std::nullopt); }, false)) {
            askAgain_->agreed.insert(role.role);
            return true;
        }
    }
    askAgain_->stoppedAt = title;
    return false;
}

// MG-4765 (ruling 366): before a resumed run changes its record or sends anything. Empty: every stored answer can be used, or the
// person agreed to ask these roles again.
QString ComposerSessionService::askAgainRefusal(const orch::SessionConfig& cfg, const mgl::Project& project) {
    auto records = loopRecords();
    if (!records) return {};
    records->retryChosen = [this](std::string_view loop) {
        return std::any_of(decided_.begin(), decided_.end(), [&](const auto& d) { return d.second == LoopChoice::Retry && d.first.loop.toStdString() == loop; });
    };
    orch::SessionConfig look = cfg;
    look.openSong = [song = std::make_shared<const Composition>(doc_->comp())] { return song; };
    const auto roles = orch::rolesAskedAgain(project, std::move(look), *records);
    if (!roles.ok())
        return tr("Not resumed: the run's records can't be read (%1). Nothing was sent by this Resume.").arg(q(roles.error().code));
    if (roles.value().empty()) return {};
    QStringList titles, answered, open, spent;
    for (const auto& r : roles.value()) {
        const QString title = roleTitle(r.role);
        titles << title;
        if (r.answered) answered << title;
        if (r.withoutAnswer) open << title;
        if (r.callsLeft == 0) spent << title;
    }
    if (!spent.isEmpty())  // ruling 392: no question about something that can't be done
        return tr("Not resumed: with the settings of now these roles would be asked again, but their calls for this run are used up: %1. Set the "
                  "tools, the output limit and the model as they were and resume again, or start a new run. The run is kept. Nothing was sent "
                  "by this Resume.").arg(spent.join(QStringLiteral(", ")));
    // Ruling 412: the run's own limit counts every request that it sent.
    const auto sent = orch::runSends(doc_->workspaceService()->store(), runId_);
    if (!sent.ok()) return tr("Not resumed: the run's records can't be read (%1). Nothing was sent by this Resume.").arg(q(sent.error().code));
    const int left = std::max(0, cfg.budget.providerCallsPerSession - sent.value().counted);
    if (left == 0)
        return tr("Not resumed: with the settings of now these roles would be asked again, but this run has no calls left: %1. Set the tools, the "
                  "output limit and the model as they were and resume again, or start a new run. The run is kept. Nothing was sent by this Resume.")
            .arg(titles.join(QStringLiteral(", ")));
    if (askAgainPrompter_ && askAgainPrompter_(answered, open, ai::mayCharge(*cfg.provider), left < titles.size() ? std::optional(left) : std::nullopt)) {
        for (const auto& r : roles.value()) askAgain_->agreed.insert(r.role);
        return {};
    }
    return tr("Not resumed: with the settings of now these roles would be asked again: %1. The run is kept. Nothing was sent by this Resume.")
        .arg(titles.join(QStringLiteral(", ")));
}

// MG-4765: what the person decided about the turns whose answer was lost.
Status ComposerSessionService::storeDecisions() {
    std::vector<ws::LoopDecision> all;  // stored together or not at all
    for (const auto& [d, choice] : std::exchange(decided_, {})) {
        const bool retry = choice == LoopChoice::Retry;
        all.push_back({d.task, d.loop.toStdString(), retry ? ws::Resolution::Retry : ws::Resolution::Abandon, retry});
    }
    if (!all.empty())
        if (Status st = ws::resolveUnknownTurns(doc_->workspaceService()->store(), all, ws::Actor::user(), true); !st.ok()) return st;
    if (!resuming_ || !resume_) return okStatus();
    // MG-4749: the person resumes, so the stored pause (or interruption) is lifted first; without that nothing may be sent.
    auto* svc = doc_->workspaceService();
    const auto sid = ws::SessionId::parse(resume_->session);
    if (!sid.ok()) return sid.error();
    const Status stored = orch::storedRunStatus(svc->store(), sid.value());
    if (stored.ok() || (!resume_->asksModel && stored.error().code == ws::kPartReadCode)) return okStatus();
    orch::SessionService sessions(svc->store());
    ws::RequestJournal journal(svc->store());
    orch::SessionControls controls(*svc, sessions, journal);
    if (const auto lifted = controls.resume(sid.value(), orch::TaskActor::user(), resume_->asksModel); !lifted.ok()) return lifted.error();
    return okStatus();
}

Result<ComposerSessionService::RoleSettings> ComposerSessionService::readRoleSettings() const {
    RoleSettings s;
    ws::WorkspaceService* svc = doc_ ? doc_->workspaceService() : nullptr;
    if (!svc) return s;  // no song folder: nothing can be saved for a role
    auto saved = orch::RoleConfigService(svc->store()).all();
    if (!saved.ok()) return saved.error();
    s.saved = std::move(saved).take();
    if (resuming_ && resume_) s.fixed = resume_->roleLimits;
    if (durableSession_)
        if (auto st = orch::addHandedOffline(svc->store(), *durableSession_, s.fixed); !st.ok()) return st.error();
    return s;
}

orch::RoleRunLimits ComposerSessionService::limitsFor(const RoleSettings& s, const QString& profile, const QString& model) {
    const std::string name = model.trimmed() == QLatin1String("unreported") ? std::string() : model.trimmed().toStdString();
    return orch::stricterLimits(s.fixed, orch::runLimitsFor(s.saved, profile.toStdString(), name));
}

bool ComposerSessionService::mayReplaceSession() {
    tryRejectionsSoon();
    // MG-4399: a paid answer that a song folder could keep but does not yet. Without a folder nothing of a session is ever kept.
    if (const auto* svc = doc_->workspaceService();
        svc && !svc->readOnly() && !docBranch_.isEmpty() && unsavedAnswers() > 0 && !saveUnsavedAnswers()) {
        // gate 12 list, B5 (decision 476): one form for one change and one for several
        setRefusal(unsavedAnswers() == 1
                       ? tr("Not started: 1 change of the last AI answer is not saved in the song yet. Approve or reject it, or start again "
                            "when the song can be saved. Nothing was sent.")
                       : tr("Not started: %1 changes of the last AI answer are not saved in the song yet. Approve or reject them, or start again "
                            "when the song can be saved. Nothing was sent.").arg(unsavedAnswers()));
        emit updated();
        return false;
    }
    if (!restored_) return true;
    int open = 0;
    for (const auto& p : restored_->proposals) open += (p.status == "staged" || p.status == "restaged") && p.candidateRevision ? 1 : 0;
    if (open == 0) return true;
    if (replacePrompter_ && replacePrompter_(open)) return true;
    setRefusal(tr("Kept the saved session: %n change(s) still await your decision. Approve or reject them first, or confirm starting over.",
                 "", open));
    emit updated();
    return false;
}

bool ComposerSessionService::start(mgl::Project project, std::optional<orch::CompositionBrief> brief, const std::vector<gen::EngineSwap>& swaps) {
    auto created = orch::CompositionState::create(std::move(project));
    if (!created.ok()) {
        setRefusal(tr("Cannot start: %1").arg(q(created.error.message)));
        emit updated();
        return false;
    }
    // MG-833 (RP-178 F5-06): no billable work starts while saving the song fails (save before requests; MG-337 FR-007).
    // MG-4707 FR-009: a read-only song folder pauses it too (an answer could not be stored there).
    if (params_.useProvider && doc_ && !doc_->mayStartPaidWork()) {
        // MG-4783: a song with damaged records opens read-only too; then the damage is the reason to name, with the file.
        if (const QString damaged = resuming_ ? QString() : unreadableRecords(true); !damaged.isEmpty())
            setStatus(damaged);
        else
            setRefusal(doc_->criticalPersistenceAvailable()  // read-only: owner wording (MG-4707, draft)
                           ? *doc_->paidWorkPause()
                           : tr("Not started: saving the song is failing, so no AI request is sent until a save succeeds. Retry the save "
                                "(Edit > Retry save, or the save status) and start again."));
        emit updated();
        return false;
    }
    if (params_.useProvider && doc_)  // MG-4338: before the consent question
        if (const auto no = ai::privateRefusal(doc_->privateMarksSource()())) {
            setRefusal(q(no->message));
            emit updated();
            return false;
        }
    // MG-1593: combinations that would mislabel the run are refused before anything is chosen or sent.
    if (params_.useTools && (params_.toolTurns < orch::kMinRoleToolTurns || params_.toolTurns > orch::kMaxRoleToolTurns)) {
        setRefusal(tr("Not started: tool turns must be 2..8 (got %1). Nothing was sent.").arg(params_.toolTurns));
        emit updated();
        return false;
    }
    if (!params_.useTools && params_.toolTurns != orch::kDefaultRoleToolTurns) {
        setRefusal(tr("Not started: tools off makes one turn per role; tool turns do not apply. Nothing was sent."));
        emit updated();
        return false;
    }
    orch::SessionConfig cfg;
    cfg.roleClockMs = roleClock_;  // MG-4649: empty in the product
    cfg.brief = std::move(brief);
    cfg.seed = static_cast<std::uint64_t>(params_.seed);
    cfg.budget.maxSteps = params_.maxSteps;
    cfg.budget.providerCallsPerSession = params_.providerCalls;
    cfg.roles = params_.roles;  // MG-614: empty = the default session
    // MG-4765: before the connection changes. A session whose plan waits stays when this start is refused, and uses the old one.
    if (auto bad = orch::validateSessionConfig(cfg)) {
        setRefusal(tr("Cannot start: %1").arg(q(*bad)));
        emit updated();
        return false;
    }
    // MG-1313: what the person saved for the roles, read once and before any question.
    RoleSettings roleSettings;
    orch::RoleRunLimits allOffline;
    bool someoneAsks = true;
    if (params_.useProvider) {
        auto read = readRoleSettings();
        if (!read.ok()) {
            setRefusal(tr("Not started: the saved settings of the roles can't be read (%1), so the program can't tell which roles are set to "
                          "offline. Nothing was sent. The run can start without the AI.")
                           .arg(q(read.error().code)));
            emit updated();
            return false;
        }
        roleSettings = std::move(read).take();
        // A role that stays offline whatever the AI of the run is. Another AI than the saved one is known only below.
        allOffline = limitsFor(roleSettings, {}, {});
        for (auto it = allOffline.begin(); it != allOffline.end();) it = it->second.offline && it->second.reason == orch::kRoleOfflineOtherAi ? allOffline.erase(it) : std::next(it);
        someoneAsks = anyRoleAsks(orch::sessionRoleOrder(cfg), allOffline);
    }
    // MG-5292: after the refusals that ask nothing, before anything is recorded; resumeRun() has asked already.
    if (params_.useProvider && someoneAsks && !resuming_ && !mayDropAnswer()) return false;
    // MG-4844: a changed AI is refused before its connection is even prepared (the check below stays for a change while the run
    // prepares); the same words.
    if (params_.useProvider && someoneAsks && !resuming_ && !overrideProvider_ && shownAi_)
        if (const auto now = namedAi(); now && now->key != shownAi_->key) {
            nextAccess_.reset();
            setRefusal(tr("Nothing was started or sent: the AI has changed since this page named it. Before: %1 Now: %2 Start again to go on with it.")
                           .arg(shownAi_->text(), now->text()));
            emit updated();
            return false;
        }
    if (params_.useProvider && someoneAsks) {
        if (const QString no = placeForAnswers(orch::sessionRoleOrder(cfg)); !no.isEmpty()) {  // MG-4749: before the consent question
            nextAccess_.reset();
            setStatus(no);
            emit updated();
            return false;
        }
        if (overrideProvider_ || (nextAccess_ && nextAccess_->provider)) {  // MG-1313: the connection is known, and nobody was asked yet
            const QString model = overrideProvider_ ? overrideModel_ : nextAccess_->model.isEmpty() ? nextAccess_->request.model : nextAccess_->model;
            allOffline = limitsFor(roleSettings, overrideProvider_ ? overrideProfile_ : nextAccess_->profile, model);
            someoneAsks = anyRoleAsks(orch::sessionRoleOrder(cfg), allOffline);
            if (!someoneAsks) nextAccess_.reset();
        }
    }
    if (params_.useProvider && someoneAsks && !resuming_ && !overrideProvider_ && shownAi_)  // MG-4844: a question may have been open since the press
        if (const auto now = namedAi(); now && now->key != shownAi_->key) {
            nextAccess_.reset();
            setRefusal(tr("Nothing was started or sent: the AI has changed since this page named it. Before: %1 Now: %2 Start again to go on with it.")
                           .arg(shownAi_->text(), now->text()));
            emit updated();
            return false;
        }
    // MG-5429: another account than the one shown, approved or stored with the run pays only after a yes; the run compares again before
    // each request. MG-1313: a run whose roles are all offline pays nothing, so nobody is asked and its record keeps the account it has.
    if (params_.useProvider && someoneAsks && !overrideProvider_)
        if (const auto now = namedAi()) {
            if (resuming_) params_.account = now->account.agreedWith(params_.account.mark());
            else params_.account = shownAi_ ? shownAi_->account : now->account;
        }
    if (QString why; params_.useProvider && someoneAsks && !params_.account.agreed(&why, tr("the account that this run went on with"))) {
        nextAccess_.reset();
        setRefusal(tr("Nothing was started or sent: %1.").arg(why));
        emit updated();
        return false;
    }
    if (shownAi_ && someoneAsks) shownAi_->account = params_.account;
    otherAccount_ = std::make_shared<std::atomic<bool>>(false);  // for every run: the flag of an earlier one would stop this one
    setStatus(tr("Starting offline."));
    openSendGate();
    cfg.mayGoOn = [gate = sendGate_] { return gate->admit().ok(); };
    cfg.mayStartRole = [gate = sendGate_] { return gate->admitRole().ok(); };
    setOffline_.clear();
    roleNotice_.clear();
    storedNotice_.clear();
    storedRoles_.clear();
    if (someoneAsks) chooseProvider(cfg);
    else offlineRun(tr("Offline: every role of this run is offline by its saved settings; nothing is sent."));
    if (!someoneAsks && resuming_ && loopRecords()) {  // MG-1313: what the song holds is used all the same; this one sends nothing
        const std::string kind = resume_ ? resume_->model.provider : std::string();
        provider_ = orch::storedAnswersOnly(!kind.empty() && kind != ai::providerKindName(ai::ProviderKind::Claude) && kind != ai::providerKindName(ai::ProviderKind::LocalCompatible));
        cfg.provider = provider_.get();
    }
    if (cfg.provider || !someoneAsks) {  // MG-1313
        const std::vector<std::string> order = orch::sessionRoleOrder(cfg);
        const auto limits = someoneAsks ? limitsFor(roleSettings, runProfile_, providerModel_) : std::move(allOffline);
        if (const std::string offline = orch::offlineRolesText(limits, order); !offline.empty()) roleNotice_ = tr("Offline by the saved settings: %1.").arg(q(offline));
        for (const auto& r : order)  // in MG-4735's list of the session record; there is no second one
            if (const auto it = limits.find(r); it != limits.end() && it->second.offline) setOffline_.push_back({r, orch::roleOfflineText(it->second)});
        if (cfg.provider) cfg.roleLimits = limits;
    }
    // MG-4765: consent refused after all: the run is not finished offline in place of its model. MG-1313: unless the person has set
    // every role of it to offline since.
    if (resuming_ && params_.useProvider && !cfg.provider && someoneAsks) {
        setStatus(noAiText(resumeModel_, providerNotice_));
        emit updated();
        return false;
    }
    // MG-4765: the connection was built again since the comparison; its model is the one the person agreed to, or nothing starts.
    if (const ResumeRecord::Model built{providerModel_.toStdString(), providerProfile_.toStdString()};
        resuming_ && cfg.provider && someoneAsks && built != resumeModel_) {
        setRefusal(tr("Not resumed: the chosen model changed from %1 to %2 while Resume was starting. Nothing was sent by this Resume; resume again "
                     "to go on with %2.").arg(modelText(resumeModel_), modelText(built)));
        releaseRunProvider();
        emit updated();
        return false;
    }
    toolPolicy_.reset();
    toolsOffWhy_ = resuming_ && resume_ ? resume_->toolsOffWhy : std::string();  // MG-1375: a resumed run goes on as it began
    toolsOffSinceResume_ = resuming_ && resume_ && resume_->toolsOffSinceResume;
    if (!resuming_) runId_ = newRunId(runId_);  // MG-611 follow-up: a resumed run keeps its id (and so its loop records)
    askAgain_ = std::make_shared<AskAgain>();
    if (cfg.provider && params_.useTools) cfg.tools = toolPolicy_ = buildToolPolicy();  // MG-611
    // MG-4749: also with the tools off. MG-4765: a resumed run finds its stored answers with a free model too.
    if (cfg.provider && (resuming_ || ai::mayCharge(*cfg.provider))) cfg.recorder = cfg.tools ? cfg.tools->runner : recordingRunner();
    cfg.resumed = resuming_;
    if (resuming_ && cfg.provider)
        if (auto records = loopRecords()) {
            records->onUnread = [what = notRecorded_](const Error& why) {
                const std::scoped_lock l(what->mutex);
                if (!what->unread) what->unread = why;
            };
            cfg.storedRequest = orch::storedRequests(*records);
        }
    noteStoredRoles(cfg);  // MG-1313
    cfg.mustStop = [again = askAgain_, what = notRecorded_, other = otherAccount_] { return !again->stoppedAt.isEmpty() || what->unreadNow() || *other; };
    const bool durable = ((cfg.tools && cfg.tools->runner) || cfg.recorder) && origin_ == QStringLiteral("plan") && durableSession_;
    // MG-4103: every answer's proposals are stored before the next request is sent. MG-4749: also in a run that can be resumed.
    if (cfg.provider)
        cfg.keepAnswer = [this](const std::string& role, const orch::Snapshot& base, const std::vector<orch::SessionProposal>& answer) {
            return keepAnswerFromRun(role, base, answer);
        };
    // MG-5022: the stored changes of the interrupted run, from the song or, in the same window, from the session itself.
    std::vector<ws::SessionProposalRecord> earlier;
    if (resuming_) earlier = restored_ ? restored_->proposals : buildRecord().proposals;
    std::erase_if(earlier, [](const auto& p) { return !p.candidateRevision; });
    if (doc_) cfg.privateMarks = doc_->privateMarksSource();  // MG-4338
    // MG-1313 amendment 001: the stored answer of a role that is offline now couldn't be looked up. The run stays as it is.
    if (const auto why = resuming_ ? notRecorded_->unreadNow() : std::nullopt) {
        releaseRunProvider();
        setStatus(tr("Not resumed: the run's records can't be read (%1). Nothing was sent by this Resume.").arg(q(why->code)));
        emit updated();
        return false;
    }
    if (resuming_ && cfg.provider && someoneAsks)
        if (const QString no = askAgainRefusal(cfg, created.state->current()->project); !no.isEmpty()) {
            releaseRunProvider();
            setStatus(no);
            emit updated();
            return false;
        }
    runKept_ = earlier;
    if (!resuming_) recorded_.clear();
    if (resuming_ && restored_)
        for (const auto& p : earlier) recorded_.insert(*p.candidateRevision);  // they come from the song's record
    carried_.clear();
    for (const auto& p : earlier) carried_.insert(p.id);
    runOffline_.clear();
    notKept_.clear();
    modelChanges_.clear();  // MG-4558: set again below, once the run's roles are known
    recordSaved_ = true;
    cfg.armNote = params_.useTools ? "arm: tool use, up to " + std::to_string(params_.toolTurns) + " turns per role"
                                   : std::string("arm: tools off (no tool definitions, one turn per role)");  // MG-1593
    coordinator_.reset();
    state_ = std::move(created.state);
    engineNotice_ = q(gen::engineSwapNotice(swaps));  // MG-4278: from here the panel shows this session's song
    docBase_ = doc_->revisionToken();  // MG-327: approvals are prepared against this version of the song
    docBaseScore_ = doc_->comp();
    docBranch_ = doc_->activeBranchId();  // MG-382: and only on this branch
    followsSong_ = true;                  // MG-4044: until another song is shown
    bringsOwnSong_ = origin_ == QStringLiteral("brief");
    saved_.clear();
    for (const auto& p : earlier)  // MG-611 follow-up: candidates stored before the interruption are reused, not saved twice
        if (p.baseToken == docBase_.toStdString()) saved_[p.id] = p;
    restored_.reset();
    // MG-611 follow-up: a durable run keeps a resume record before anything is sent; any other run retires the old one.
    followRecord();
    paidRun_ = cfg.provider && ai::mayCharge(*cfg.provider);
    auto* folder = doc_->workspaceService();
    const bool named = cfg.provider && (durableSession_ || (folder && !folder->readOnly()));
    if (durable || named) {  // MG-4783: every run with a model, also one that can't be resumed: a crash is never told as "nothing was sent"
        const auto before = resume_;
        ResumeRecord r;
        r.requests = paidRun_ ? "recorded" : "free";
        if (resume_ && resume_->run == runId_ && resume_->requests != r.requests) r.requests.clear();  // resumed with another kind of model
        r.model = {providerModel_.toStdString(), providerProfile_.toStdString()};
        if (resume_ && resume_->run == runId_) {  // MG-4765: the record names every model that worked on the run
            r.earlierModels = resume_->earlierModels;
            if (someoneAsks && resume_->model != r.model) r.earlierModels.push_back(resume_->model);
            if (!someoneAsks) {  // MG-1313: no model is asked in this part, so the record keeps the one of before
                r.model = resume_->model;
                r.requests = resume_->requests;
            }
        }
        recordBranch_ = docBranch_;
        r.run = runId_;
        if (durableSession_) r.session = durableSession_->str();
        if (durable || resuming_) r.plan = planText_.toStdString();
        r.origin = origin_.toStdString();
        r.state = "running";
        r.baseToken = docBase_.toStdString();
        r.baseSong = songHash(doc_->comp());
        r.baseMusic = musicHash(doc_->comp());
        r.baseLocks = ws::lockNames(doc_->comp());
        r.params = params_;
        r.roleLimits = cfg.roleLimits;  // MG-1313
        r.padBassGuard = planGuard_;
        r.toolsOffWhy = toolsOffWhy_;
        r.toolsOffSinceResume = toolsOffSinceResume_;
        resume_ = r;
        const auto notStarted = [&](const QString& why) {
            putBackRecord(before);
            engineNotice_.clear();
            (void)restoreFromWorkspace();  // the session before it is listed again
            setStatus(why);
            emit updated();
            return false;
        };
        // MG-4783 (ruling 300): a paid run doesn't start unless the song can name it after a crash. MG-4765: nor does a resumed one,
        // whose stored record still names the model before.
        if (const Status st = saveResumeRecord(); !st.ok() && (paidRun_ || resuming_))
            return notStarted(tr("Not started: the song could not store that this run starts: %1 (%2). Nothing was sent.").arg(q(st.error().message), q(st.error().code)));
        if (const Status st = storeDecisions(); !st.ok())  // MG-4765: after consent and the run's record, before the first request
            return notStarted(tr("Not resumed: %1 (%2)").arg(q(st.error().message), q(st.error().code)));
    } else if (resume_ && resume_->state != "done") {
        resume_->state = "done";
        (void)saveResumeRecord();
    }
    cfg.openSong = [song = openSong_] { return song->get(); };
    coordinator_ = std::make_unique<orch::Coordinator>(*state_, cfg);
    outcomesRead_ = outcomesDone_ = 0;
    unusedRoles_.clear();
    // MG-4558: a role whose model changed since its latest stored proposal is named before the first request of this Start,
    // and the lines are recorded with the session first. The start goes on (no question); nothing else changes when none.
    modelChanges_ = roleModelChanges();
    if (!modelChanges_.empty() && doc_) {
        const auto rec = buildRecord();
        const auto st = doc_->saveDraftOn(docBranch_, QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump()));
        noteRecord(st, rec);
        noteSaveOutcome(st);
    }
    if (cfg.provider) dropUnstoredAnswer();  // MG-5292: the person has let it go, or saved it
    runAsync();
    return true;
}

std::vector<std::string> ComposerSessionService::roleModelChanges() const {
    if (!provider_ || !coordinator_ || !doc_) return {};
    ws::WorkspaceService* svc = doc_->workspaceService();
    if (!svc) return {};  // a song without a song folder keeps no stored proposals
    auto branches = svc->branches();
    if (!branches.ok()) return {};
    // The session's stored drafts ("session/<proposal>-<n>", MG-4147): the agent role and provider that made each.
    std::vector<orch::ProposalDetail> made;
    for (const auto& b : branches.value()) {
        if (b.archived || !b.head || b.name.rfind("session/", 0) != 0) continue;
        auto md = svc->revisionMetadata(b.head->str());
        if (!md.ok() || md.value().authorType != ws::ActorKind::Agent || !md.value().provider) continue;
        orch::ProposalDetail d;
        d.candidate = md.value().revision.str();
        d.role = md.value().role;
        d.providerProfile = md.value().provider->profile;
        d.model = md.value().provider->model;
        d.createdAt = md.value().createdAt;
        made.push_back(std::move(d));
    }
    std::vector<std::string> roles;
    std::vector<orch::RoleConfiguration> goesTo;
    for (const auto& role : coordinator_->roleOrder()) {
        const auto* profile = orch::findRoleProfile(role);
        if (!profile || !profile->mayUseProvider) continue;  // runs offline: nothing is sent for it
        if (std::any_of(setOffline_.begin(), setOffline_.end(), [&](const auto& x) { return x.role == role; }) ||
            std::any_of(storedRoles_.begin(), storedRoles_.end(), [&](const auto& x) { return x.role == role; })) continue;  // MG-1313: nor for it
        roles.push_back(role);
        orch::RoleConfiguration c;
        c.role = role;
        c.providerProfile = providerProfile_.toStdString();
        c.model = providerModel_.toStdString();
        goesTo.push_back(std::move(c));
    }
    std::vector<std::string> lines;
    for (const auto& c : orch::announceRoleModelChanges(roles, made, goesTo)) lines.push_back(c.text);
    return lines;
}

void ComposerSessionService::showSongToRun() {
    openSong_->show(followsSong_ && doc_->activeBranchId() == docBranch_ ? std::make_shared<const Composition>(doc_->comp()) : nullptr);
}

void ComposerSessionService::runAsync() {
    if (!coordinator_ || isRunning()) return;
    showSongToRun();
    arrivedUnsaved_ = unsavedAnswers();  // MG-4399: a run that goes on after a decision keeps only what still waits unsaved
    showRunning();
    if (coordinator_->usage().providerCalls == 0)  // MG-4558: shown at Start, before the run's first request
        for (const auto& line : modelChanges_) setStatus(status_ + QLatin1Char('\n') + q(line));
    if (!roleNotice_.isEmpty()) setStatus(status_ + QLatin1Char(' ') + roleNotice_);  // MG-1313
    orch::Coordinator* c = coordinator_.get();
    // While the run is in flight its thread owns the coordinator (log, findings, proposals grow there): the views show
    // the rows taken here, while idle, and nothing in them is approvable until the run ends.
    runRows_ = proposalRows();
    runSong_ = doc_->shownSong();
    runLastSong_ = doc_->lastSong();
    (void)noteWhere();
    runOffline_ = offlineRoles();  // MG-4735: of the part before a decision
    for (auto& r : runRows_) r.approvable = false;
    // MG-4103: the version this run's answers are made from (stored there if the song moves on). MG-4749: also when the plan was
    // decided after a lock changed.
    if (runBase_ && runBase_->token.str() != docBase_.toStdString()) runBase_.reset();
    if (auto* bridge = doc_->bridge(); bridge && bridge->token() == docBase_.toStdString()) runBase_ = bridge->head();
    endTold_ = false;
    watcher_->setFuture(QtConcurrent::run([c] { c->run(); }));
    // MG-4822: while the run is paused, the status stays with the pause.
    waitNotice_->follow([this, wait = waitOf(runGate_)] { return isPaused() ? std::int64_t{0} : wait(); });
    emit updated();
}

// MG-4707 FR-002: one question of the run's send gate, asked before every request (also after a plan is approved). While saving the
// open song fails the run waits there and sends nothing; it goes on once a save succeeds. Any thread. Without a song folder there is
// nothing to ask here: RunProviderGate wants a stored place for every paid answer (MG-4749).
Status ComposerSessionService::savingFailsCheck(const StudioDocument::SaveNote& note) {
    const auto now = note.now();
    if (!now.readOnly && !now.failing) return okStatus();
    // FR-007, FR-009: a folder that can't be written any more doesn't come back by a save, so the run ends with the reason (a code
    // that the gate doesn't wait on). Owner wording, draft.
    if (now.readOnly || now.noPermission)
        return Status::fail(mg::qt::kPersistencePausedCode, "The song folder can't be written any more, so the run has ended. Nothing more was sent.");
    return Status::fail(orch::kRunWaitsForSaveCode, "saving the song is failing");  // any other failed save makes the run wait
}

// MG-4749: the gate reads the session's stored status in the song this run started in, on the run's own thread (SQLite
// connections belong to one thread).
void ComposerSessionService::openSendGate() {
    leftSong_ = showsPause_ = false;
    notRecorded_ = std::make_shared<NotRecorded>();
    runSession_ = doc_->workspaceService() ? durableSession_ : std::nullopt;
    orch::RunSendGate::StatusReader stored;
    if (runSession_)
        stored = [open = doc_->readStoreFactory(), session = *runSession_]() -> Status {
            if (!open) return Status::fail("ws.store.unavailable", "the song file is not open");
            auto store = open();
            if (!store.ok()) return store.error();
            return orch::storedRunStatus(*store.value(), session);
        };
    // Is this still the song, the folder and the branch of the run? The window's thread notes it at every change of what it shows. A
    // change that is under way, or that was not noted, is asked for there, so it stops a request also when it began just before.
    auto mayGoOn = [this, stored = std::move(stored), lost = notRecorded_, mark = doc_->shownMark(), saves = params_.useProvider ? doc_->saveNote() : nullptr]() -> Status {
        if (lost->any()) return Status::fail(kNotRecordedCode, "a request or an answer of this run could not be stored");
        if (const auto why = lost->unreadNow()) return *why;  // MG-5313: the run ends, and names the reason
        if (stored)  // MG-5313: a run without a model sends nothing, so it goes on also while its records can be read only in part
            if (Status st = stored(); !st.ok() && (provider_ || st.error().code != ws::kPartReadCode)) return st;
        if (saves)
            if (Status st = savingFailsCheck(*saves); !st.ok()) return st;  // MG-4707
        if (!provider_) return okStatus();
        const auto answer = [](Where w) {
            return w == Where::ItsSong        ? okStatus()
                   : w == Where::MayBeAnother ? Status::fail("orch.pause.paused", "the version shown may be of another song")
                                              : Status::fail(kLeftSongCode, "another song or branch is open");
        };
        if (const auto noted = settledNote(*mark)) return answer(static_cast<Where>(*noted & 3));
        return inWindowThread<Status>(closing_, [this, answer] { return answer(noteWhere()); }, Status::fail(orch::kRunStoppedCode, "the session closed"));
    };
    sendGate_ = std::make_shared<orch::RunSendGate>(
        std::move(mayGoOn),
        [this] {
            QMetaObject::invokeMethod(this, [this] {
                if (isRunning() && !sendGate_->stopped() && (isPaused() || showsPause_)) showRunning();
                emit updated();
            }, Qt::QueuedConnection);
        },
        [this] { coordinator_->cancel(); });  // the run's thread: the coordinator outlives the run
}

bool ComposerSessionService::runGoing() const {
    return isRunning() || (coordinator_ && coordinator_->status() == orch::SessionStatus::AwaitingApproval);
}

bool ComposerSessionService::resumeWaitsForPlan() const {
    return !isRunning() && runGoing() && resume_ && resume_->state != "done" && resume_->run != runId_;
}

bool ComposerSessionService::isPaused() const { return sendGate_ && runGoing() && sendGate_->paused(); }
bool ComposerSessionService::songChangedSinceStart(const QString& token) const {
    return (token.isEmpty() ? doc_->displayToken() : token) != docBase_ && (docBase_.isEmpty() || !orch::onlyLocksDiffer(docBaseScore_, doc_->comp()));
}

bool ComposerSessionService::requestInFlight() const {
    return sendGate_ && sendGate_->inFlight() && !(runGate_ && runGate_->waitBeforeSendMs() > 0);  // MG-4822: held back, so not sent yet
}

QString ComposerSessionService::runName() const {
    return runSession_ ? tr("run %1 of session %2").arg(q(runId_), q(runSession_->str())) : tr("run %1 of the Session tab").arg(q(runId_));
}

void ComposerSessionService::showRunning() {
    if (isPaused()) return showPause();
    showsPause_ = false;
    setStatus(tr("Running (%1)...").arg(providerMode_));
}

void ComposerSessionService::showPause() {
    showsPause_ = true;
    if (sendGate_->waitsForSave())  // MG-4707 FR-007 (owner wording, draft)
        return setStatus(tr("Waiting: saving the song is failing, so the next AI request of this run waits. It goes on by itself once a save "
                            "succeeds (Edit > Retry save); Cancel ends the run with nothing more sent."));
    setStatus(requestInFlight() ? tr("Pausing: the request already sent finishes and its answer is kept; no new request starts.")
                                : tr("Paused: nothing more is sent until you choose Resume in Run controls. The run then goes on with %1.").arg(providerModeText()));
    saysOtherVersion_ = mayBeItsSong();
    if (saysOtherVersion_)
        setStatus(status_ + tr(" The version shown now may be of another song. To go on, go back to the version that the run was started from "
                               "and choose Resume, or cancel the run."));
}

bool ComposerSessionService::holdSends() {
    if (!runGoing() || sendGate_->stopped()) return false;
    sendGate_->pause();
    return true;
}

bool ComposerSessionService::pause() {
    if (!holdSends()) return false;
    showPause();
    emit updated();
    return true;
}

QString ComposerSessionService::resumeRefusal() const {
    if (doc_->activeBranchId() != docBranch_)
        return tr("Still paused: another branch is open. Switch back to the run's branch to go on, or cancel the run. Nothing was sent.");
    if (!songChangedSinceStart()) return {};
    if (mayBeItsSong())
        return tr("Still paused: the version shown is not the one that the run was started from. Go back to that version with Undo, Redo or "
                  "the history to go on, or cancel the run. Nothing was sent.");
    return tr("Still paused: the song changed since this run started, so its changes could not be applied. Undo that change to go on, "
              "or cancel the run. Nothing was sent.");
}

bool ComposerSessionService::resumePaused() {
    if (!isPaused() || sendGate_->stopped()) return false;
    if (const QString why = resumeRefusal(); !why.isEmpty()) {
        setRefusal(why);
        emit updated();
        return false;
    }
    sendGate_->resume();
    showRunning();
    if (!isRunning()) setStatus(tr("The lead composer's plan is staged: approve or reject it to continue."));
    emit updated();
    return true;
}

void ComposerSessionService::cancel() {
    if (!coordinator_) return;
    const bool waiting = isRunning() && runGate_ && runGate_->waitBeforeSendMs() > 0;  // MG-4822
    waitNotice_->stop();
    if (sendGate_) sendGate_->stop();  // MG-4749: first, so a paused run wakes up and ends
    coordinator_->cancel();
    if (runSignal_) runSignal_->cancel();  // MG-832: the provider request in flight is cancelled too (once)
    if (!isRunning()) {
        coordinator_->run();  // records the cancellation
        finishRefresh();
        const QString offline = offlineAndToolsText();  // MG-4735: it stays beside changes that can still be approved
        setStatus(tr("Cancelled: no further role runs. Staged changes stay pending until you approve or reject them.") +
                  (offline.isEmpty() ? QString() : QLatin1Char(' ') + offline));
        addRolesSentence();  // MG-3013
        persist();  // MG-1590: after the status, so a failed save is appended instead of hidden
        emit updated();
        return;
    }
    setStatus(waiting ? tr("Cancelling the wait; the request that was held back had not been sent when you cancelled.")
              : runGate_ && runGate_->inFlight()
                  ? tr("Cancelling: waiting for the provider to stop; a request already sent may be charged.")
                  : tr("Cancelled: no further role runs. Staged changes stay pending until you approve or reject them."));
    emit updated();
}

void ComposerSessionService::networkSettingsChanged() {
    if (!networkKey_ || runNetworkKey_.isEmpty() || !isRunning()) return;
    if (networkKey_() == runNetworkKey_) return;
    runNetworkKey_.clear();  // cancelled once
    cancel();                // the request in flight is cancelled; what arrived stays, nothing is resent (MG-832)
    setStatus((offline_ && offline_() ? tr("Offline stopped the run; the results that arrived are kept. ")  // MG-4227
                                      : tr("The network settings changed while the run was going. ")) +
              status_);
    emit updated();
}

QString ComposerSessionService::harmonyNote(const std::string& pendingId) const {
    const auto now = state_->current(), prepared = state_->pendingResult(pendingId);
    if (!now || !prepared) return {};
    const auto bars = ws::changedRange(now->project.score, prepared->project.score);
    if (!bars) return {};
    const auto harmony = ws::harmonyWarning(docBaseScore_, doc_->comp(), bars->first, bars->second);
    return harmony.empty() ? QString() : QStringLiteral(" ") + q(harmony);
}

QString ComposerSessionService::harmonyNoteRestored(const ws::RevisionId& candidate, const std::string& baseToken) const {
    auto* song = doc_->workspaceService();
    if (!song) return {};
    auto saved = song->snapshotAt(candidate.str());
    if (!saved.ok() || saved->revision.parents.empty()) return {};
    auto base = song->snapshotAt(saved->revision.parents.front().str());
    if (!base.ok() || base->token.str() != baseToken) return {};  // not the version it was prepared on: nothing is guessed
    const auto harmony = ws::harmonyWarning(base->envelope.score, doc_->comp(), saved->envelope.score);
    return harmony.empty() ? QString() : QStringLiteral(" ") + q(harmony);
}

bool ComposerSessionService::approveRow(int row) {
    if (!coordinator_ && restored_) return approveRestored(row);
    if (coordinator_ && !isRunning() && row >= static_cast<int>(coordinator_->proposals().size()))  // MG-4103
        return decideKept(row - static_cast<int>(coordinator_->proposals().size()), true);
    if (!coordinator_ || isRunning() || row < 0 || row >= static_cast<int>(coordinator_->proposals().size())) {
        setRefusal(tr("Select a staged change first."));
        emit updated();
        return false;
    }
    const auto& p = coordinator_->proposals()[static_cast<std::size_t>(row)];
    if (p.pendingId.empty() || !awaiting(p.status)) {
        setRefusal(tr("%1 is not awaiting approval.").arg(q(p.id)));
        emit updated();
        return false;
    }
    // MG-2430: an AI role's change is announced once, applied or not; the person's own proposals are not.
    const bool aiChange = p.author.kind != orch::ProposalAuthorKind::Person;
    const std::string aiRole = p.role;
    auto refused = [&](const QString& code, const QString& reason) {  // MG-4866: note_ holds the words; said once either way
        if (aiChange) emit aiChangeDecided(false, q(shell::aiChangeRefusedText(aiRole, code.toStdString(), reason.toStdString())));
        else countRefusal(note_);
    };
    // MG-327: the song may have changed since the session started (manual edits, another writer). Refuse before the
    // session records an approval, so the panel and the document never disagree; nothing is overwritten. MG-3947, MG-4044: locks that
    // the person set or took away meanwhile change no music. The change takes them over, and the song refuses only what they protect.
    const QString songNow = doc_->revisionToken();
    if (songChangedSinceStart(songNow)) {
        note_ = tr("Not applied: ws.service.stale the song changed since this session was prepared; start a new session or review again.") +
                harmonyNote(p.pendingId);
        refused(QStringLiteral("ws.service.stale"), tr("the song changed since this session was prepared"));
        afterDecision();
        return false;
    }
    std::string base;
    for (const auto& info : state_->pending())
        if (info.id == p.pendingId) base = info.baseRevision;
    // MG-3932: the song is asked first. It can refuse for reasons the session does not know (a lock, a full disk); the
    // change then keeps waiting here. What the session itself would refuse is known before.
    const orch::Approval approval{p.pendingId, base, orch::kUserAuthor};
    const auto prepared = state_->pendingResult(p.pendingId);
    if (const auto no = state_->checkApproval(approval); !no.ok()) {
        (void)state_->approve(approval);  // refused in the same way; marks an outdated change as stale
        note_ = tr("Not applied: %1.").arg(q(no.code + " " + no.message));
        refused(q(no.code), q(no.message));
        afterDecision();
        return false;
    }
    // MG-2900: rejected in another place while it waits here. The music may be prepared anew by now, so the stored version is asked.
    if (const auto it = saved_.find(p.id); it != saved_.end() && it->second.candidateRevision && it->second.status != "rejected" && doc_->workspaceService()) {
        const Status open = [&]() -> Status {
            auto rd = doc_->workspaceService()->store().read();
            return rd.ok() ? ws::refuseRejectedCandidate(*rd.value(), *it->second.candidateRevision) : Status(rd.error());
        }();
        if (!open.ok()) {
            note_ = tr("Not applied: %1 %2").arg(q(open.error().code), q(open.error().message));
            refused(q(open.error().code), q(open.error().message));
            afterDecision();
            return false;
        }
    }
    const QString label = tr("Composer session: approve %1 (%2)").arg(q(p.id), q(p.role));
    // MG-834 (RP-178 F5-08): the version records the author of this proposal (provider and model only when its content
    // came from the provider's answer; "offline" for the offline engines; none for the person), not the session's provider.
    const auto author = orch::approvalProviderRef(p.author, providerProfile_.toStdString(), providerModel_.toStdString());
    QString why;
    // MG-4147 with MG-3947/MG-4044: the music shown is the prepared change with the song's locks as they are now. A stored
    // draft made on this version whose music equals it is committed exactly and named; otherwise the music shown is
    // committed (one version / undo step, same checks as edits) and still names the stored draft, so a lock set since
    // (its own version) leaves the approval naming its draft, read back as edited when the music differs (T010).
    const Composition shown = orch::withLocksOf(doc_->comp(), prepared->project.score);
    // MG-4319: a draft is named only when it holds this change's music. Without one the change is stored first; when that
    // fails the approval goes on and names none.
    bool exact = false;
    const auto ownDraft = [&]() -> std::optional<ws::SessionProposalRecord> {
        const auto it = saved_.find(p.id);
        if (it == saved_.end() || !sameChange(it->second, p) || !it->second.candidateRevision || !doc_->workspaceService()) return std::nullopt;
        const auto stored = doc_->workspaceService()->snapshotAt(it->second.candidateRevision->str());
        if (!stored.ok() || !ws::sameMusic(stored.value().envelope.score, prepared->project.score)) return std::nullopt;
        exact = it->second.baseToken == songNow.toStdString() && sameDraft(stored.value().envelope.score, shown);
        return it->second;
    };
    auto draft = ownDraft();
    if (!draft && persistsHere()) {
        (void)persist();
        draft = ownDraft();
    }
    if (exact ? !doc_->acceptStoredCandidate(q(draft->candidateRevision->str()), q(draft->candidateHash), songNow, label, &why, docBranch_)
              : !doc_->approve(shown, songNow, label, &why, docBranch_, author ? q(author->profile) : QString(),
                               author ? q(author->model) : QString(),
                               draft ? q(draft->candidateRevision->str()) : QString())) {
        note_ = tr("Not applied: %1 %2").arg(doc_->lastErrorCode(), why);
        refused(doc_->lastErrorCode(), why);
        afterDecision();
        return false;
    }
    if (std::exchange(bringsOwnSong_, false)) doc_->detachPath();  // MG-4457: the project file belongs to the song before it
    QString aiText;
    if (aiChange) {
        const orch::ProposalAuthor& who = p.author;
        const std::string byWhom = shell::aiChangeAuthorLabel(who.kind == orch::ProposalAuthorKind::OfflineEngine,
                                                             who.provider.empty() && author ? author->profile : who.provider,
                                                             who.model.empty() && author ? author->model : who.model,
                                                             who.mock);
        const auto token = ws::RevisionToken::parse(doc_->revisionToken().toStdString());
        aiText = q(shell::aiChangeAppliedText(
            shell::aiChangeFacts(docBaseScore_, doc_->comp(), aiRole, byWhom, token.ok() ? token.value().sequence : 0)));
    }
    for (std::size_t i : keptOnly())  // MG-5022: prepared against the replaced version, as in decideKept()
        if (runKept_[i].status == "staged" || runKept_[i].status == "restaged") runKept_[i].status = "withdrawn";
    docBase_ = doc_->revisionToken();
    docBaseScore_ = doc_->comp();
    if (auto* bridge = doc_->bridge(); bridge && bridge->token() == docBase_.toStdString()) runBase_ = bridge->head();  // MG-4399
    note_ = tr("Approved %1; the composition was updated (undo is available).").arg(q(p.id));
    if (const auto res = state_->approve(approval); !res.ok()) {  // not expected: nothing else uses the state meanwhile
        note_ = tr("The change is in the song (undo is available), but the session could not record it: %1.").arg(q(res.error.code + " " + res.error.message));
        countRefusal(note_);
        docBase_.clear();  // the session no longer matches the song: its next approval is refused as out of date
    }
    approvedAuthor_ = p.author;  // MG-4207: the exchange this change came from, when known
    if (aiChange) emit aiChangeDecided(true, aiText);  // before the count announcement that afterDecision() leads to
    afterDecision();
    return true;
}

// MG-4749: the person came back to the version a stored change was made on (Undo makes a new version with the same content).
std::string ComposerSessionService::tokenNow(const std::string& baseToken) const {
    const std::string now = doc_->revisionToken().toStdString();
    const auto made = ws::RevisionToken::parse(baseToken), shown = ws::RevisionToken::parse(now);
    return made.ok() && shown.ok() && made.value().contentHash == shown.value().contentHash ? now : baseToken;
}

// MG-330: approval of a proposal restored from the workspace: the stored candidate is committed exactly (hash check)
// against the base token recorded when the session ran; a changed song is refused as stale.
bool ComposerSessionService::approveRestored(int row) {
    auto& rec = *restored_;
    if (row < 0 || row >= static_cast<int>(rec.proposals.size())) {
        setRefusal(tr("Select a staged change first."));
        emit updated();
        return false;
    }
    auto& p = rec.proposals[static_cast<std::size_t>(row)];
    if ((p.status != "staged" && p.status != "restaged") || !p.candidateRevision) {
        setRefusal(tr("%1 is not awaiting approval.").arg(q(p.id)));
        emit updated();
        return false;
    }
    // MG-2430: a saved session's proposals were made by its AI roles (offline engines or the recorded provider label).
    const Composition songBefore = doc_->comp();
    const std::string aiRole = p.role;
    QString why;
    if (!doc_->acceptStoredCandidate(QString::fromStdString(p.candidateRevision->str()), QString::fromStdString(p.candidateHash),
                                     q(tokenNow(p.baseToken)), tr("Composer session: approve %1 (%2)").arg(q(p.id), q(p.role)), &why,
                                     docBranch_)) {
        const bool stale = doc_->lastErrorCode() == QStringLiteral("ws.service.stale");
        emit aiChangeDecided(false, q(shell::aiChangeRefusedText(aiRole, doc_->lastErrorCode().toStdString(), why.toStdString())));
        setStatus(tr("Not applied: %1 %2").arg(doc_->lastErrorCode(), why) +
                  (stale ? harmonyNoteRestored(*p.candidateRevision, p.baseToken) : QString()));
        emit updated();
        return false;
    }
    {
        const bool offline = p.offlineByLimit || rec.providerMode.empty() || rec.providerMode == "offline";  // MG-4735
        const auto token = ws::RevisionToken::parse(doc_->revisionToken().toStdString());
        approvedAuthor_.reset();  // MG-4207: a saved session does not carry the exchange of its proposals (known limit)
        // MG-4704: the saved author when the record has it; records saved before it announce from the provider mode.
        const std::string byWhom = p.author ? shell::aiChangeAuthorLabel(p.author->kind == "offline_engine", p.author->provider, p.author->model,
                                                                         p.author->mock)
                                            : shell::aiChangeAuthorLabel(offline, rec.providerMode, "", false);
        emit aiChangeDecided(true, q(shell::aiChangeAppliedText(shell::aiChangeFacts(songBefore, doc_->comp(), aiRole, byWhom,
                                                                                    token.ok() ? token.value().sequence : 0))));
    }
    p.status = "applied";
    for (auto& other : rec.proposals)  // the other staged proposals were prepared against the replaced version
        if (&other != &p && (other.status == "staged" || other.status == "restaged")) other.status = "withdrawn";
    rec.note = "approved " + p.id;
    const QString id = q(p.id);
    setStatus(QString());
    const Status st = persist();  // MG-1590: the status is composed after the save and says its outcome
    const QString done = tr("Approved %1 from the saved session; the composition was updated (undo is available).").arg(id);
    if (!persistsHere()) setStatus(done);
    else if (st.ok()) setStatus(done + tr(" The decision is saved in the song."));
    else {
        setRefusal(done + tr(" The session record could not be saved (%1): the decision is lost when the song is reopened unless a "
                            "later save succeeds. Retry the save from the save status.").arg(q(st.error().code)));
    }
    emit updated();
    return true;
}

// MG-2900: a decision that this song folder can store. A change without a stored version has nothing to store.
void ComposerSessionService::noteRejection(const ws::RevisionId& version, const std::string& hash) {
    if (persistsHere()) unstoredRejections_.push_back({version, hash, docBranch_.toStdString(), ws::utcNow()});
}

// MG-2900: stores the rejections that Candidate decisions reads, so Restore knows them. What can't be stored now stays in
// the list, and the next save tries again (MG-1590 tells the person); the others are stored all the same. The first error is returned.
// MG-4749: they belong to the session's own branch, also while another one is shown.
Status ComposerSessionService::storeRejections() {
    auto* song = doc_->workspaceService();
    if (!song || song->readOnly()) return okStatus();
    const Status st = storeRejectionsIn(*song);
    noteSaveOutcome(st);
    return st;
}

// The song's own connection waits 5 seconds while another program writes; this one waits a quarter of a second.
void ComposerSessionService::tryRejectionsSoon() {
    if (unstoredRejections_.empty() || !persistsHere()) return;
    const auto open = doc_->workerStoreFactory(250);
    if (!open) return;
    auto store = open();
    if (!store.ok()) return;
    if (auto song = ws::WorkspaceService::open(*store.value()); song.ok()) (void)storeRejectionsIn(song.value());
}

Status ComposerSessionService::storeRejectionsIn(ws::WorkspaceService& song) {
    Status first = okStatus();
    std::vector<UnstoredRejection> left;
    for (const UnstoredRejection& r : unstoredRejections_) {
        const Status st = [&]() -> Status {
            if (!first.ok() && first.error().code == "ws.store.busy") return first;  // MG-4399: a further try would wait as long again
            if (const auto found = song.snapshotAt(r.version.str()); !found.ok()) {
                const auto all = song.branches();
                if (!all.ok() || found.error().code != "ws.service.revision") return found.error();
                // Of another song folder: it waits for that one and is no fault of this song. Otherwise the version is gone.
                if (std::none_of(all->begin(), all->end(), [&](const auto& b) { return b.id.str() == r.branch; })) left.push_back(r);
                return okStatus();
            }
            const auto now = orch::candidateDisposition(song, r.version);
            if (now.ok() && std::any_of(now->history.begin(), now->history.end(), [&](const auto& e) { return e.kind == "reinstated" && e.at.ms > r.at.ms; }))
                return okStatus();  // restored since then: the newer decision counts
            const auto done = orch::rejectCandidate(song, ws::processIdGenerator(), {r.version.str(), r.hash}, "", ws::Actor::user(), ws::utcNow());
            if (done.ok() || done.error().code == "cand.reject.already") {
                ++rejectionsStored_;
                return okStatus();
            }
            return done.error();
        }();
        if (st.ok()) continue;
        left.push_back(r);
        if (first.ok()) first = st;
    }
    unstoredRejections_ = std::move(left);
    return first;
}

// MG-2900: read once for all changes of a save or an answer, wherever they were rejected.
std::optional<std::set<ws::RevisionId>> ComposerSessionService::rejectedVersions() {
    auto* song = doc_->workspaceService();
    if (!song || saved_.empty()) return std::set<ws::RevisionId>{};
    auto rd = song->store().read();
    if (!rd.ok()) return std::nullopt;
    auto all = rejected_.now(*rd.value());
    return all.ok() ? std::optional<std::set<ws::RevisionId>>(std::move(all).take()) : std::nullopt;
}

bool ComposerSessionService::rejectRow(int row) {
    if (!coordinator_ && restored_) {
        auto& rec = *restored_;
        if (row < 0 || row >= static_cast<int>(rec.proposals.size())) {
            setRefusal(tr("Select a staged change first."));
            emit updated();
            return false;
        }
        auto& p = rec.proposals[static_cast<std::size_t>(row)];
        if (p.status != "staged" && p.status != "restaged") {
            setRefusal(tr("%1 is not awaiting approval.").arg(q(p.id)));
            emit updated();
            return false;
        }
        const QString id = q(p.id);
        p.status = "rejected";  // the candidate version stays stored (never deleted here)
        if (p.candidateRevision) noteRejection(*p.candidateRevision, p.candidateHash);  // MG-2900: stored by persist
        setStatus(QString());
        const Status st = persist();  // MG-1590: the status is composed after the save and says its outcome
        if (!persistsHere()) setStatus(tr("Rejected %1.").arg(id));
        else if (st.ok()) setStatus(tr("Rejected %1. The decision is saved in the song.").arg(id));
        else {
            setRefusal(tr("Rejected %1, but the decision could not be saved (%2): it is lost when the song is reopened unless a later "
                         "save succeeds. Retry the save from the save status.").arg(id, q(st.error().code)));
        }
        emit updated();
        return true;
    }
    if (coordinator_ && !isRunning() && row >= static_cast<int>(coordinator_->proposals().size()))  // MG-4103
        return decideKept(row - static_cast<int>(coordinator_->proposals().size()), false);
    if (!coordinator_ || isRunning() || row < 0 || row >= static_cast<int>(coordinator_->proposals().size())) {
        setRefusal(tr("Select a staged change first."));
        emit updated();
        return false;
    }
    const auto& p = coordinator_->proposals()[static_cast<std::size_t>(row)];
    if (p.pendingId.empty() || !awaiting(p.status)) {
        setRefusal(tr("%1 is not awaiting approval.").arg(q(p.id)));
        emit updated();
        return false;
    }
    // MG-4749: without the plan the run would go on with requests whose changes this song could not take.
    if (provider_ && coordinator_->status() == orch::SessionStatus::AwaitingApproval && !resumeRefusal().isEmpty()) {
        setRefusal(tr("Not rejected: the run would go on, but the song changed since it started or another branch is open, so its changes could "
                     "not be applied. Go back to that song, or cancel the run. Nothing was sent."));
        emit updated();
        return false;
    }
    const auto stored = saved_.find(p.id);
    const auto version = stored != saved_.end() ? stored->second.candidateRevision : std::nullopt;
    const std::string hash = version ? stored->second.candidateHash : std::string();
    const auto err = state_->reject(p.pendingId);
    if (err.ok() && version) {  // MG-2900: now, as the run may go on before the next save
        stored->second.status = "rejected";
        noteRejection(*version, hash);
        (void)storeRejections();
    }
    note_ = err.ok() ? tr("Rejected %1.").arg(q(p.id)) : tr("Not rejected: %1.").arg(q(err.code));
    if (!err.ok()) countRefusal(note_);
    afterDecision();
    return err.ok();
}

void ComposerSessionService::afterDecision() {
    coordinator_->refresh();
    if (coordinator_->status() == orch::SessionStatus::AwaitingApproval && !coordinator_->planWaits()) {
        if (!keepGoingRecord()) return;
        runAsync();  // the plan was decided: continue the session on the then-current score
        return;
    }
    finishRefresh();
    persist();
    emit updated();
}

// MG-4783 (ruling 300): the first part of the run ended with its record done; the part after the decision sends again.
bool ComposerSessionService::keepGoingRecord() {
    if (!resume_ || resume_->run != runId_ || resume_->state == "running") return true;
    const auto before = resume_;
    resume_->state = "running";
    const Status st = saveResumeRecord();
    if (st.ok() || !paidRun_) return true;
    putBackRecord(before);
    const QString decided = note_.isEmpty() ? QString() : note_ + QLatin1Char(' ');
    cancel();
    setStatus(decided + tr("The song could not store that the run goes on (%1), so nothing more was sent. ").arg(q(st.error().code)) + status_);
    emit updated();
    return false;
}

namespace {
// `role`: the one that the person set. MG-1375: `review` is the part of its work that went on offline, when that has a name of its own.
void addOfflineRole(std::vector<ws::SessionOfflineRole>& to, const std::string& role, const std::string& reason, const std::string& review = {}) {
    if (reason.empty()) return;
    auto at = std::find_if(to.begin(), to.end(), [&role](const ws::SessionOfflineRole& x) { return x.role == role; });
    if (at == to.end()) at = to.insert(to.end(), ws::SessionOfflineRole{role, reason, {}, false});
    if (at->reason != reason) at->otherReasons = true;
    at->reason = reason;
    if (!review.empty() && review != role && std::find(at->reviews.begin(), at->reviews.end(), review) == at->reviews.end()) at->reviews.push_back(review);
}
}  // namespace

std::vector<ws::SessionOfflineRole> ComposerSessionService::offlineRolesNow() const {
    if (!coordinator_) return {};
    auto out = setOffline_;  // MG-1313: offline by what the person saved
    for (const auto& o : coordinator_->roleOutcomes()) addOfflineRole(out, o.step.empty() ? o.role : o.step, o.limitText, o.role);
    return out;
}

// MG-4735 (ruling 282): the roles of this run that a limit stopped and that went on offline, each once with its last reason.
std::vector<ws::SessionOfflineRole> ComposerSessionService::offlineRoles() const {
    return isRunning() ? runOffline_ : offlineRolesNow();  // its thread owns the outcomes; keepAnswerNow() reads them while that thread waits
}

// Said before the person approves, after a restart too; nothing is asked again.
QString ComposerSessionService::offlineRolesText(const std::vector<ws::SessionOfflineRole>& roles) {
    if (roles.empty()) return {};
    QStringList names;
    for (const auto& r : roles) {  // MG-1375: the role that the person set, and which of its reviews it was
        QStringList reviews;
        for (const auto& review : r.reviews) reviews << roleTitle(review);
        const QString role = roleTitle(r.role);  // as in the panel, never the id
        names << (reviews.isEmpty() ? role : (reviews.size() == 1 ? tr("%1 with its review %2") : tr("%1 with its reviews %2")).arg(role, reviews.join(tr(" and "))));
    }
    const bool same = std::all_of(roles.begin(), roles.end(),
                                  [&roles](const ws::SessionOfflineRole& r) { return !r.otherReasons && r.reason == roles.front().reason; });
    return tr("%n role(s) were done offline (%1), because a request was not sent: %2.", nullptr, int(roles.size())).arg(names.join(QStringLiteral(", ")), q(roles.front().reason)) +
           (same ? QString() : tr(" The log has the reason of each role.")) + tr(" It is not asked again.");
}

QString ComposerSessionService::offlineAndToolsText() const {
    QString said = offlineRolesText(offlineRoles());
    if (!toolsOffWhy_.empty())
        said += (said.isEmpty() ? QString() : QStringLiteral(" ")) +
                (toolsOffSinceResume_ ? tr("When the run was resumed, the saved settings of the roles could not be read: %1. So no role used musical tools after the "
                                           "resume; the part before it used them as set.")
                                      : tr("The saved settings of the roles could not be read: %1. So no role used musical tools in this run."))
                    .arg(q(toolsOffWhy_));
    return said;
}

namespace {
QString offlineMark(bool offlineByLimit) {
    return offlineByLimit ? ComposerSessionService::tr(" | made offline: a limit stopped the request") : QString();
}
}  // namespace

bool ComposerSessionService::mayDropAnswer() {
    if (!unstoredAnswer_ || !answerDropCheck_ || answerDropCheck_()) return true;
    setRefusal(tr("Nothing was sent. The earlier answer is kept in the Session tab."));
    emit updated();
    return false;
}

void ComposerSessionService::dropUnstoredAnswer() {
    if (!unstoredAnswer_) return;
    unstoredAnswer_.reset();
    unusedRoles_.clear();
    outcomesDone_ = outcomesRead_;
    status_.remove(unstoredAnswerPlace()).remove(unstoredAnswersPlace());
    emit unstoredAnswerChanged();
}

void ComposerSessionService::judgeUnstoredAnswer() {
    if (!coordinator_) return;
    std::vector<std::pair<std::string, ai::UnusedAnswer>> texts;  // the role and its words
    auto& a = notRecorded_->answer;
    const bool ended = a && !a->judged;
    if (ended) {
        a->judged = true;
        const auto& changes = coordinator_->proposals();  // not the earlier changes that a resumed run carries along
        a->listed = std::any_of(changes.begin(), changes.end(), [&](const auto& p) { return awaiting(p.status) && a->changes.count(p.id) > 0; });
    }
    const bool lost = a && !a->listed && !a->text.empty() && (ended || lostAnswerInTab());  // not one that the person has let go
    if (lost) texts.push_back({a->role, {a->text}});
    const auto& outcomes = coordinator_->roleOutcomes();
    if (outcomes.size() == outcomesRead_ && !ended) return;
    outcomesRead_ = outcomes.size();
    unusedRoles_.clear();
    for (std::size_t i = outcomesDone_; i < outcomes.size(); ++i) {  // MG-5293
        const auto& o = outcomes[i];
        if (o.unusedAnswer.text.empty()) continue;
        const auto same = std::find_if(texts.begin(), texts.end(), [&](const auto& t) { return t.first == o.role && t.second.text == o.unusedAnswer.text; });
        if (same != texts.end()) {
            if (o.unusedAnswer.refusedByCheck) same->second.refusedByCheck = true;
            continue;
        }
        texts.push_back({o.role, o.unusedAnswer});
        if (const QString who = roleTitle(o.role); !unusedRoles_.contains(who)) unusedRoles_ << who;
    }
    if (texts.empty()) return;
    AiAnswerBox::Answer box{{}, "session-" + runId_, paidRun_, {}, lost, true};
    QStringList roles;
    ai::UnusedAnswer all;
    for (const auto& [role, answer] : texts) {
        const QString who = roleTitle(role);
        if (!roles.contains(who)) roles << who;
        if (texts.size() > 1) box.text += (box.text.empty() ? "" : "\n\n") + who.toStdString() + "\n";
        box.text += answer.text;
        if (!answer.held) box.heldInSong = false;
        if (answer.refusedByCheck) all.refusedByCheck = true;
        if (answer.raw) {
            all.raw = true;
            all.brokeOff = answer.brokeOff;
        }
    }
    unstoredAnswer_ = std::move(box);
    unstoredNote_ = (QStringList((texts.size() > 1 ? tr("These are the answers of %1.") : tr("This is the answer of %1.")).arg(roles.join(QStringLiteral(", ")))) +
                     AiAnswerBox::checkNotes(all)).join(QLatin1Char(' '));
    emit unstoredAnswerChanged();
}

void ComposerSessionService::finishRefresh() {
    if (!coordinator_ || isRunning()) return;
    const auto& c = *coordinator_;
    switch (c.status()) {
        case orch::SessionStatus::AwaitingApproval: setStatus(tr("The lead composer's plan is staged: approve or reject it to continue.")); break;
        case orch::SessionStatus::Completed:  // MG-5022: every role was reached, so this run's changes replace the earlier ones
            if (provider_) {  // never by a run that asked no model, nor by a role that can use the model but worked offline
                std::set<std::string> offline;
                for (const auto& o : c.roleOutcomes()) {
                    const auto* profile = orch::findRoleProfile(o.role);  // without calls or tokens left a role works offline and gives no reason
                    if (o.fallback || (o.source == "offline" && profile && profile->mayUseProvider)) offline.insert(o.role);
                }
                std::erase_if(runKept_, [&](const auto& k) {
                    const bool stays = k.role.empty() ? !offline.empty() : offline.count(k.role) > 0;
                    return !stays && carried_.erase(k.id) > 0;
                });
            }
            [[fallthrough]];
        case orch::SessionStatus::BudgetExhausted: {
            std::size_t waiting = static_cast<std::size_t>(keptWaiting());
            for (const auto& p : c.proposals()) waiting += awaiting(p.status) ? 1 : 0;
            setStatus(tr("Session %1 (%2): %3 change(s) await your approval.").arg(q(orch::sessionStatusName(c.status())), providerMode_).arg(waiting));
            break;
        }
        case orch::SessionStatus::Cancelled: {
            int waiting = keptWaiting();  // MG-4399: what arrived before the stop
            for (const auto& p : c.proposals()) waiting += awaiting(p.status) ? 1 : 0;
            if (const QString why = withoutAnswerText(); !why.isEmpty()) {
                setStatus(why + (waiting > 0 ? tr(" %n change(s) await your approval.", nullptr, waiting) : QString()));
                break;
            }
            QString cause;
            // MG-4749: the stored status ended the run
            const auto unread = notRecorded_->unreadNow();  // MG-5313: the run ended at this role, without another question to the gate
            if (const auto why = unread ? unread : sendGate_ ? sendGate_->refusal() : std::nullopt; why && why->code != kLeftSongCode && why->code != kNotRecordedCode)
                cause = (why->code == "orch.cancel.cancelled" || why->code == "orch.session.closed"
                             ? tr("The saved session of this run was cancelled or closed, so nothing more was sent. ")
                         : why->code == "orch.session.interrupted"
                             ? tr("The saved session of this run was interrupted, so nothing more was sent. ")
                         : why->code == mg::qt::kPersistencePausedCode  // MG-4707: its own words (no folder, read-only)
                             ? q(why->message) + QLatin1Char(' ')
                             : tr("The saved session of this run could not be read (%1), so nothing more was sent. ").arg(q(why->code)));
            setStatus(cause + (runGate_ && runGate_->stoppedInFlight()
                           ? tr("Cancelled: no further role runs. The request in flight was stopped: its outcome is unknown, it may be "
                                "charged, and it is not resent.")
                           : tr("Cancelled: no further role runs.")) +
                      (waiting > 0 ? tr(" %n change(s) await your approval.", nullptr, waiting) : QString()));
            break;
        }
        case orch::SessionStatus::Failed: setStatus(tr("Failed: %1").arg(q(c.error()))); break;
        default: break;
    }
    // MG-3013: the roles' state as its own sentence after the song line: a session is never shown only as completed
    // while a role did not finish.
    if (c.status() != orch::SessionStatus::AwaitingApproval && c.status() != orch::SessionStatus::Idle) addRolesSentence();
    if (c.status() != orch::SessionStatus::Idle && !unusedRoles_.isEmpty()) {  // MG-5293
        const bool one = unusedRoles_.size() == 1;
        setStatus((one ? tr("The answer of %1 could not be used.") : tr("The answers of %1 could not be used.")).arg(unusedRoles_.join(QStringLiteral(", "))) +
                  (unstoredAnswer_ ? (one ? unstoredAnswerPlace() : unstoredAnswersPlace()) : QString()) + QLatin1Char(' ') + status_);
    }
    // MG-4749: also when no role came after the one whose record failed
    if (const auto& a = notRecorded_->answer; c.status() != orch::SessionStatus::Idle && a) {
        const QString who = roleTitle(a->role);
        // MG-5292: what became of the answer
        const QString said = a->listed ? tr("An answer of %1 could not be recorded in the song, so nothing more was sent. The changes that could be used "
                                            "are in the list.").arg(who)
                             : a->text.empty() ? tr("The outcome of a request for %1 could not be stored in the song, so nothing more was sent.").arg(who)
                                               : tr("An answer of %1 could not be stored in the song, so nothing more was sent.").arg(who) +
                                                     (lostAnswerInTab() ? unstoredAnswerPlace() : QString());
        const auto& outcomes = c.roleOutcomes();
        const bool offline = !a->used || std::any_of(outcomes.begin(), outcomes.end(), [&](const auto& o) { return o.role == a->role && o.fallback; });
        setStatus(said + tr(" It may already have been charged. ") +
                  (offline && c.stoppedAt().empty() ? tr("%1 was done offline. ").arg(q(a->role)) : QString()) + status_);  // MG-4765: a resumed run stops there
    } else if (c.status() != orch::SessionStatus::Idle && notRecorded_->request) {
        setStatus(tr("The song could not record a step of the run, so nothing more was sent. ") + status_);
    }
    tellStoredRoles();  // MG-1313
    if (const QString said = offlineAndToolsText(); !said.isEmpty()) setStatus(status_ + QLatin1Char(' ') + said);  // MG-4735
    if (!note_.isEmpty()) {  // keep the outcome of the last decision visible
        setStatus(note_ + QLatin1Char(' ') + status_);
        note_.clear();
    }
}

void ComposerSessionService::addRolesSentence() {
    const auto& c = *coordinator_;
    const std::string roles = orch::roleCompletionText(orch::roleCompletions(c.roleOrder(), c.usage(), c.roleOutcomes(), c.status()));
    if (!roles.empty()) setStatus(status_ + QLatin1Char(' ') + q(roles));
}

std::vector<ComposerSessionService::ProposalRow> ComposerSessionService::proposalRows() const {
    if (isRunning()) return runRows_;  // never read the coordinator while the run's thread changes it
    std::vector<ProposalRow> rows;
    if (coordinator_) {
        for (const auto& p : coordinator_->proposals()) {
            QStringList fp;
            for (const auto& x : p.footprint.describe()) fp << q(x);
            ProposalRow r{q(p.id), q(orch::roleCellText(p.role, false)), q(orch::sessionStageName(p.stage)), q(orch::mergeDecisionName(p.decision)),
                          q(orch::proposalStatusName(p.status)), q(p.pendingId), fp.join(QStringLiteral(", ")),
                          q(p.summary) + (p.reason.empty() ? QString() : QStringLiteral(" | ") + q(p.reason)) +
                              (p.engineSwaps.empty() ? QString() : QStringLiteral(" | ") + q(gen::engineSwapNotice(p.engineSwaps))) +  // MG-4278
                              offlineMark(!p.limitText.empty()),  // MG-4735
                          awaiting(p.status)};
            rows.push_back(std::move(r));
        }
        for (std::size_t i : keptOnly()) {  // MG-4103: stored during a run that ended without listing them
            const auto& p = runKept_[i];
            const bool open = (p.status == "staged" || p.status == "restaged") && p.candidateRevision.has_value();
            rows.push_back({q(p.id), q(p.role), tr("stored"), QString(), q(p.status), QString(),
                            p.candidateRevision ? tr("candidate %1").arg(q(p.candidateBranch)) : tr("no saved candidate"),
                            q(p.summary) + offlineMark(p.offlineByLimit), open});
        }
    } else if (restored_) {
        for (const auto& p : restored_->proposals) {
            const bool open = (p.status == "staged" || p.status == "restaged") && p.candidateRevision.has_value();
            const QString unknown = p.status == ws::kUnknownProposal ? tr(" | It isn't known whether this change is in the song.") : QString();  // MG-2901
            ProposalRow r{q(p.id), q(orch::roleCellText(p.role, false)), tr("saved"), QString(), q(p.status), QString(),
                          p.candidateRevision ? tr("candidate %1").arg(q(p.candidateBranch)) : tr("no saved candidate"),
                          q(p.summary) + offlineMark(p.offlineByLimit) + unknown, open};
            rows.push_back(std::move(r));
        }
    }
    return rows;
}


ws::SessionRecord ComposerSessionService::buildRecord() const {
    ws::SessionRecord r;
    r.origin = origin_.isEmpty() ? std::string("plan") : origin_.toStdString();
    r.genre = params_.genre.toStdString();
    r.durationSeconds = params_.durationSeconds;
    r.seed = static_cast<std::uint64_t>(params_.seed);
    r.maxSteps = params_.maxSteps;
    r.providerCalls = params_.providerCalls;
    r.providerMode = providerMode_.toStdString();
    r.baseToken = docBase_.toStdString();
    r.modelChanges = modelChanges_;  // MG-4558
    r.offlineRoles = offlineRoles();  // MG-4735
    if (!coordinator_) return r;
    const auto& c = *coordinator_;
    r.status = isRunning() ? std::string("running") : orch::sessionStatusName(c.status());
    const bool ended = !isRunning() && c.status() != orch::SessionStatus::AwaitingApproval;
    const auto completions = ended ? orch::roleCompletions(c.roleOrder(), c.usage(), c.roleOutcomes(), c.status())
                                   : std::vector<orch::RoleCompletion>{};
    for (std::size_t i = 0; i < c.roleOrder().size(); ++i) {
        const auto& role = c.roleOrder()[i];
        std::string st = "done";
        if (isRunning()) st = "running";
        else if (c.status() == orch::SessionStatus::AwaitingApproval) st = "waiting_review";
        else if (c.status() == orch::SessionStatus::Cancelled) st = "skipped";
        else if (c.status() == orch::SessionStatus::Failed) st = "failed";
        // MG-3013: an unfinished role is stored with its reason (a budget skip or a turn that never came as "skipped",
        // a cut-off answer stays "done"); a finished role keeps today's status and writes no reason.
        std::string reason = i < completions.size() ? completions[i].reason : std::string();
        if (reason == "step_budget" || reason == "not_started") st = "skipped";
        r.tasks.push_back({role, st, std::move(reason)});
    }
    for (const auto& p : c.proposals()) {
        ws::SessionProposalRecord pr;
        pr.id = p.id;
        pr.role = p.role;
        pr.summary = p.summary.substr(0, ws::kMaxSessionText);
        pr.status = orch::proposalStatusName(p.status);
        pr.baseToken = docBase_.toStdString();
        // MG-4704: who made it, so a reopened session announces the same author on approval (the live announcement's
        // fallback: an unreported provider or model is the session's profile and model).
        const auto live = orch::approvalProviderRef(p.author, providerProfile_.toStdString(), providerModel_.toStdString());
        pr.author = ws::SessionAuthor{orch::proposalAuthorKindName(p.author.kind),
                                      p.author.provider.empty() && live ? live->profile : p.author.provider,
                                      p.author.model.empty() && live ? live->model : p.author.model, p.author.mock};
        pr.offlineByLimit = !p.limitText.empty();  // MG-4735
        if (auto it = saved_.find(p.id); it != saved_.end()) {
            pr.candidateRevision = it->second.candidateRevision;
            pr.candidateHash = it->second.candidateHash;
            pr.candidateBranch = it->second.candidateBranch;
            pr.baseToken = it->second.baseToken;
            // MG-4103 (analysis U1): stored during the run, then not kept by the review: withdrawn with its reason. An
            // applied or rejected proposal keeps its own status (reader C 1).
            if (!isRunning() && (p.status == orch::ProposalStatus::NotStaged || p.status == orch::ProposalStatus::Withdrawn)) {
                pr.status = "withdrawn";
                if (!p.reason.empty()) pr.summary = (p.summary + " | " + p.reason).substr(0, ws::kMaxSessionText);
            }
        }
        r.proposals.push_back(std::move(pr));
    }
    // MG-4103: the proposals stored during the run that the coordinator does not list (before the review, or after a
    // cancel or a storing failure, which end the run without one), each id once (reader C 2 and 4).
    for (const auto& k : runKept_)
        if (std::none_of(r.proposals.begin(), r.proposals.end(), [&](const ws::SessionProposalRecord& x) { return x.id == k.id; }))
            r.proposals.push_back(k);
    if (r.tasks.size() > ws::kMaxSessionTasks) r.tasks.resize(ws::kMaxSessionTasks);
    return r;
}

Status ComposerSessionService::persist() {
    auto* bridge = doc_->bridge();
    auto* svc = doc_->workspaceService();
    if (!bridge || !svc || svc->readOnly()) return okStatus();  // legacy or read-only: nothing durable to write
    // MG-382: the session belongs to the branch it was started (or restored) on. MG-4749: it is written there, also while
    // another branch is shown.
    // MG-4399: a session started without a song folder belongs to no folder; the one opened later keeps its own session.
    if (docBranch_.isEmpty()) return okStatus();
    // MG-2900: before the session state, so no stop leaves a rejected row whose version is open. A rejection that can't be stored
    // never keeps an answer from being saved: the state below holds it too, and the next save tries again.
    const Status rejections = storeRejections();
    if (!rejections.ok() && rejections.error().code == "ws.store.busy") {  // MG-4399: a further try would wait as long again
        if (coordinator_) recordSaved_ = false;
        return rejections;
    }
    if (!isRunning() && !itsFolderOpen()) {  // MG-4399: the drafts and the record are in the other folder and stay as they are
        if (coordinator_) recordSaved_ = false;
        const Status elsewhere = Status::fail("ws.service.branch", "the song of this session is not open");
        noteSaveOutcome(elsewhere);
        return elsewhere;
    }
    if (restored_ && !coordinator_) {
        auto st = doc_->saveDraftOn(docBranch_, QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(*restored_).dump()));  // MG-343: stage checkpoint
        noteSaveOutcome(st);  // MG-1590: a failed save of the restored record is said, never silent
        return st.ok() ? rejections : st;
    }
    if (!coordinator_ || isRunning()) return rejections;
    // Save the candidate of every staged proposal that has none yet: the whole session score after approving it,
    // on top of the document version the session was prepared against. MG-4399: also when the song has moved on since.
    // MG-4749: a lock that waits for the next autosave is stored first (reading the token does it). The song is then a newer version, and
    // the changes are saved on the one they were made from. While the lock can't be stored they are refused and tried again later.
    if (!sameLocks(bridge->head().envelope.score, doc_->comp())) (void)doc_->revisionToken();
    const bool shown = bridge->token() == docBase_.toStdString();
    const ws::Snapshot* at = shown ? &bridge->head() : (runBase_ && runBase_->token.str() == docBase_.toStdString() ? &*runBase_ : nullptr);
    const auto rejected = rejectedVersions();
    {  // MG-4319: without the version the session was made from, only the drafts that hold another change are dropped
        for (const auto& p : coordinator_->proposals()) {
            if (!awaiting(p.status) || p.pendingId.empty()) continue;
            auto result = state_->pendingResult(p.pendingId);
            if (!result) continue;
            // MG-3947, MG-4044: with the locks of the song as they are, as an approval would store it.
            const Composition music = orch::withLocksOf(shown ? doc_->comp() : docBaseScore_, result->project.score);
            if (auto it = saved_.find(p.id); it != saved_.end()) {
                // MG-2900: a version that the person rejected is never used again. Rejected in another place while the change waits
                // here: no second draft opens it again, and its Approve is refused until the person restores it. When that can't be
                // read, the draft stays as it is; Approve asks again.
                if (!rejected) continue;
                const bool now = it->second.candidateRevision && rejected->count(*it->second.candidateRevision) != 0;
                if (now && it->second.status != "rejected" && sameChange(it->second, p)) continue;
                // MG-611 follow-up: a candidate carried over from before a resume is reused only for the same proposal.
                // MG-4147: and only while it was made on this version and holds this change's music. Otherwise (an earlier
                // approval moved the song on, a resumed run shows other notes) it is stored again, so every Approve names its
                // draft and a reopened session holds the music shown.
                if (!now && sameChange(it->second, p) && it->second.baseToken == docBase_.toStdString() && it->second.candidateRevision) {
                    const auto stored = svc->snapshotAt(it->second.candidateRevision->str());
                    // MG-4319: also when the song has moved on. A lock set since makes no new draft then: the music decides.
                    if (stored.ok() && (shown ? sameDraft(stored.value().envelope.score, music) : ws::sameMusic(stored.value().envelope.score, music))) continue;
                }
                saved_.erase(it);  // MG-4319: so this change counts as not stored until it is
            }
            if (!at) continue;
            const std::string reason = "composer session candidate " + p.id + " (" + p.role + ")";
            auto env = ws::envelopeWithScore(at->envelope, music, reason);
            if (!env.ok()) continue;
            auto saved = ws::saveCandidate(*svc, *at, "session/" + p.id, env.value(), draftRole(p.role), reason,  // MG-4147
                                           "composer session proposal " + p.id,
                                           orch::approvalProviderRef(p.author, providerProfile_.toStdString(), providerModel_.toStdString()),  // MG-834
                                           personsStep(runId_));  // MG-4378
            if (!saved.ok()) {
                setStatus(status_ + tr(" (candidate %1 not saved: %2)").arg(q(p.id), q(saved.error().code)));
                if (saved.error().code == "ws.store.busy") break;  // MG-4399: each further try would wait as long again
                continue;
            }
            ws::SessionProposalRecord pr;
            pr.id = p.id;
            pr.role = p.role;
            pr.summary = p.summary.substr(0, ws::kMaxSessionText);
            pr.status = orch::proposalStatusName(p.status);
            pr.offlineByLimit = !p.limitText.empty();
            pr.candidateRevision = saved->revision;
            pr.candidateHash = saved->hash;
            pr.candidateBranch = saved->branch;
            pr.baseToken = docBase_.toStdString();
            saved_[p.id] = pr;
        }
    }
    const auto rec = buildRecord();
    auto st = doc_->saveDraftOn(docBranch_, QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump()));  // MG-343: stage checkpoint
    noteRecord(st, rec);
    noteSaveOutcome(st);
    return st.ok() ? rejections : st;
}

// ---------------------------------------------------------------- MG-4399: what could not be stored is tried again

void ComposerSessionService::noteRecord(const Status& written, const ws::SessionRecord& rec) {
    recordSaved_ = written.ok();
    if (!recordSaved_) return;
    recorded_.clear();
    for (const auto& p : rec.proposals)
        if (p.candidateRevision) recorded_.insert(*p.candidateRevision);
}

bool ComposerSessionService::itsFolderOpen() const {
    auto* svc = doc_->workspaceService();
    if (!svc) return false;
    const auto all = svc->branches();
    return !all.ok() || std::any_of(all->begin(), all->end(), [&](const auto& b) { return b.id.str() == docBranch_.toStdString(); });
}

// A change is in the song when its version is stored and the song's record names it: only then a reopened song lists it.
int ComposerSessionService::waitingUnstored() const {
    if (!coordinator_ || isRunning()) return 0;
    const auto inSong = [this](const ws::SessionProposalRecord& p) { return p.candidateRevision && recorded_.count(*p.candidateRevision) != 0; };
    int n = 0;
    for (const auto& p : coordinator_->proposals()) {
        const auto it = saved_.find(p.id);
        n += awaiting(p.status) && !p.pendingId.empty() && (it == saved_.end() || !inSong(it->second)) ? 1 : 0;
    }
    for (std::size_t i : keptOnly())  // MG-5022: the song's older record still lists the carried ones
        n += !carried_.count(runKept_[i].id) && (runKept_[i].status == "staged" || runKept_[i].status == "restaged") && !inSong(runKept_[i]) ? 1 : 0;
    return n;
}

int ComposerSessionService::unsavedAnswers() const {
    if (!coordinator_) return 0;
    if (isRunning()) return arrivedUnsaved_;
    return coordinator_->usage().providerCalls == 0 ? 0 : waitingUnstored();
}

bool ComposerSessionService::paidRequestRuns() const { return isRunning() && runGate_ && !runGate_->isMock() && runGate_->inFlight(); }

bool ComposerSessionService::endsBeforeClose() const {
    return isRunning() && runGate_ && (isPaused() || (!runGate_->isMock() && !runGate_->inFlight()));
}

void ComposerSessionService::endForClose() {
    cancel();
    if (!requestInFlight()) setStatus(tr("The studio closes when the run has stopped. Answers that arrived are saved."));
    emit updated();
}

bool ComposerSessionService::saveUnsavedAnswers() {
    if (isRunning()) {
        QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);  // an answer that is on its way from the run's thread is stored now
        if (!unstoredRejections_.empty()) (void)storeRejections();  // MG-2900
        return arrivedUnsaved_ == 0;
    }
    const int before = waitingUnstored(), rejections = unstoredRejections(), storedBefore = rejectionsStored_;
    if (before == 0 && rejections == 0 && recordSaved_) return true;
    if (savingAnswers_ || !persistsHere()) return before == 0;
    const QString said = status_;
    {
        const QScopedValueRollback<bool> saving(savingAnswers_, true);  // its own save is no reason for another try
        if (coordinator_ && before == 0 && recordSaved_) (void)storeRejections();  // MG-2900: only they wait
        else (void)persist();
    }
    const int left = waitingUnstored();
    if (left == before) {
        // Otherwise it still says what is not saved; a further failed try adds nothing.
        const bool settled = rejections > 0 && unstoredRejections_.empty();
        const int stored = rejectionsStored_ - storedBefore, dropped = rejections - stored;
        QStringList now;
        if (stored == 1) now << tr("The rejection that could not be saved before is saved in the song now.");
        if (stored > 1) now << tr("%1 rejections that could not be saved before are saved in the song now.").arg(stored);
        if (dropped == 1)
            now << tr("1 rejection that could not be saved before no longer applies: the change was restored since then, or its version is gone.");
        if (dropped > 1)
            now << tr("%1 rejections that could not be saved before no longer apply: the changes were restored since then, or their versions are gone.").arg(dropped);
        setStatus(settled ? now.join(QLatin1Char(' ')) : said);
        if (settled) emit updated();
        return left == 0;
    }
    if (left > 0)
        setStatus(left == 1 ? tr("1 change of the last AI answer is not saved in the song yet; the next save of the song tries again.")
                            : tr("%1 changes of the last AI answer are not saved in the song yet; the next save of the song tries again.").arg(left));
    else if (coordinator_->usage().providerCalls > 0)
        setStatus(tr("The answer that could not be saved before is saved in the song now. It can be approved or rejected."));
    else
        setStatus(tr("The changes that could not be saved before are saved in the song now. They can be approved or rejected."));
    emit updated();
    return left == 0;
}

// ---------------------------------------------------------------- MG-4103: answers kept as they arrive

// The run's thread: hands the answer to the window's thread and waits until it is stored there. Closing the session
// ends the wait at once with a reason, so the run sends nothing more.
std::optional<std::string> ComposerSessionService::keepAnswerFromRun(const std::string& role, const orch::Snapshot& base,
                                                                     const std::vector<orch::SessionProposal>& answer) {
    return inWindowThread<std::optional<std::string>>(closing_, [&, this] { return keepAnswerNow(role, base, answer); },
                                                      std::string("the session closed before the answer was stored"));
}

// The window's thread (the run's thread waits): one candidate per proposal of the answer, scored as the review would
// stage it on the run's base, then the session record. A reason ends the run; nothing is stored for a proposal the
// session's state refuses (the review would not keep it either).
std::optional<std::string> ComposerSessionService::keepAnswerNow(const std::string& role, const orch::Snapshot& base,
                                                                 const std::vector<orch::SessionProposal>& answer) {
    if (const std::scoped_lock l(notRecorded_->mutex); notRecorded_->answer && notRecorded_->answer->used && notRecorded_->answer->role == role)
        for (const auto& p : answer)  // MG-5292: the offline engine's changes aren't of the answer
            if (p.author.kind != orch::ProposalAuthorKind::OfflineEngine) notRecorded_->answer->changes.insert(p.id);
    auto* bridge = doc_->bridge();
    auto* svc = doc_->workspaceService();
    arrivedUnsaved_ += static_cast<int>(answer.size());  // MG-4399: until all of it is stored
    std::map<std::string, std::string> aside;            // MG-5022: before anything can fail, else the new change hides the earlier one
    for (const auto& p : answer)
        if (std::string id = setAsideAnother(p); !id.empty()) aside[p.id] = std::move(id);
    if (!bridge || !svc) return std::nullopt;  // legacy (no song folder): nothing durable here, as before
    // MG-1375: the record saved below names every role that went on offline until now, with its reviews, also one that changed nothing.
    if (coordinator_) runOffline_ = offlineRolesNow();
    if (svc->readOnly())  // MG-4707 FR-009: an attached read-only workspace cannot keep the answer; owner wording (draft)
        return std::string("the song folder is read-only; the answer could not be stored, so nothing more is sent");
    // The person edited the song meanwhile: the candidates are stored on the version the run was made from (approving
    // one later is refused as stale, as for any proposal prepared on an older version).
    const ws::Snapshot* at = bridge->token() == docBase_.toStdString() ? &bridge->head() : (runBase_ ? &*runBase_ : nullptr);
    if (!at) return std::string("the song changed during the run and the version the run was made from is not known, so nothing more is sent");
    std::vector<std::string> notStored;
    notKept_.clear();  // MG-4399: this answer's proposals, until all of it is stored
    for (const auto& p : answer) notKept_.insert(p.id);
    auto scratch = orch::CompositionState::create(base.project, base.constraints);
    if (!scratch.ok()) return "orch.state: " + scratch.error.message;
    std::size_t storedNow = 0;
    const auto rejected = rejectedVersions();
    for (const auto& p : answer) {
        auto staged = scratch.state->stage(p.request);
        if (!staged.ok()) {
            notStored.push_back(p.id + " (" + staged.error.code + ")");
            continue;
        }
        auto result = scratch.state->pendingResult(staged.pending->id);
        if (!result) {
            notStored.push_back(p.id + " (no result)");
            continue;
        }
        if (const auto it = saved_.find(p.id); it != saved_.end() && sameChange(it->second, p) && it->second.candidateRevision &&
            it->second.baseToken == docBase_.toStdString())
            if (const auto stored = svc->snapshotAt(it->second.candidateRevision->str());
                stored.ok() && sameDraft(stored.value().envelope.score, result->project.score)) {  // MG-4749: stored before the interruption
                if (const auto earlier = aside.find(p.id); earlier != aside.end()) {  // the same music
                    renameKept(earlier->second, p.id);
                    aside.erase(earlier);
                }
                // MG-5022: given again, so a rejected one is open again. MG-2900: as a version of its own, for the rejected one stays rejected.
                if (rejected && rejected->count(*it->second.candidateRevision) == 0) {
                    it->second.status = "staged";
                    keepInRun(it->second);
                    ++storedNow;
                    continue;
                }
            }
        saved_.erase(p.id);  // MG-4319: an older change's draft; when the store below fails, this one counts as not stored
        const std::string reason = "composer session candidate " + p.id + " (" + p.role + ")";
        auto env = ws::envelopeWithScore(at->envelope, result->project.score, reason);
        if (!env.ok()) {
            notStored.push_back(p.id + " (" + env.error().code + ")");
            continue;
        }
        auto saved = ws::saveCandidate(*svc, *at, "session/" + p.id, env.value(), draftRole(p.role), reason,
                                       "composer session proposal " + p.id,
                                       orch::approvalProviderRef(p.author, providerProfile_.toStdString(), providerModel_.toStdString()),
                                       personsStep(runId_));  // MG-4378
        if (!saved.ok()) return saved.error().code + ": " + saved.error().message;
        ws::SessionProposalRecord pr;
        pr.id = p.id;
        pr.role = p.role;
        pr.summary = p.summary.substr(0, ws::kMaxSessionText);
        pr.status = "staged";
        pr.candidateRevision = saved->revision;
        pr.candidateHash = saved->hash;
        pr.candidateBranch = saved->branch;
        pr.baseToken = docBase_.toStdString();
        pr.offlineByLimit = !p.limitText.empty();  // MG-4735: known also when the program ends during the run
        saved_[p.id] = pr;
        if (p.author.kind != orch::ProposalAuthorKind::OfflineEngine) {
            // Stored now, so it takes the earlier one's place. The same AI change may come under another id in the answer given again
            // (ids count the changes in their order): then the earlier one set aside with the same role and words is it too (MG-1313).
            auto e = aside.find(p.id);
            const auto isSame = [&](const std::string& earlierId, bool byIdToo) {
                const auto old = std::find_if(runKept_.begin(), runKept_.end(), [&](const auto& k) { return k.id == earlierId; });
                return old != runKept_.end() && (byIdToo ? sameChange(*old, p) : !old->role.empty() && sameChange(*old, p));
            };
            if (e != aside.end() && !isSame(e->second, true)) e = aside.end();
            if (e == aside.end())
                e = std::find_if(aside.begin(), aside.end(), [&](const auto& a) { return a.first != p.id && isSame(a.second, false); });
            if (e != aside.end()) {
                renameKept(e->second, p.id);
                aside.erase(e);
            }
        }
        keepInRun(pr);
        ++storedNow;
    }
    if (auto st = persistRunning(); !st.ok()) return st.error().code + ": " + st.error().message;
    notKept_.clear();
    arrivedUnsaved_ -= static_cast<int>(answer.size());
    QString status = tr("Running (%1): %n proposal(s) stored so far (%2 answered last", nullptr, static_cast<int>(runKept_.size() - carried_.size()))
                         .arg(providerMode_, q(role));
    status += tr(", %n stored from this answer", nullptr, static_cast<int>(storedNow));
    if (!notStored.empty()) {
        QStringList ids;
        for (const auto& n : notStored) ids << q(n);
        status += tr("; not stored, the session's state refuses them as the review would: %1").arg(ids.join(QStringLiteral(", ")));
    }
    setStatus(status + QStringLiteral(")."));
    return std::nullopt;
}

// The ids count the changes in the order they come. After a request that differs from the recorded one, the same id can be another
// role's change: then both stay. keepAnswerNow() puts the two together again when the music is the same, and when an AI change with the same
// words is stored; offline work never takes the place of an earlier change by its words alone. Gives the earlier change's new id, or nothing.
std::string ComposerSessionService::setAsideAnother(const orch::SessionProposal& p) {
    const auto earlier = std::find_if(runKept_.begin(), runKept_.end(), [&](const auto& k) { return k.id == p.id; });
    if (earlier == runKept_.end() || !carried_.count(p.id)) return {};
    std::string id = p.id + "-earlier";
    for (int n = 2; std::any_of(runKept_.begin(), runKept_.end(), [&](const auto& k) { return k.id == id; }); ++n)
        id = p.id + "-earlier" + std::to_string(n);
    renameKept(p.id, id);
    return id;
}

void ComposerSessionService::renameKept(const std::string& from, const std::string& to) {
    for (auto& k : runKept_)
        if (k.id == from) k.id = to;
    if (carried_.erase(from)) carried_.insert(to);
}

void ComposerSessionService::keepInRun(const ws::SessionProposalRecord& stored) {
    const auto same = std::find_if(runKept_.begin(), runKept_.end(), [&](const auto& k) { return k.id == stored.id; });
    if (carried_.erase(stored.id) && same != runKept_.end()) *same = stored;
    else runKept_.push_back(stored);
}

int ComposerSessionService::keptWaiting() const {
    int n = 0;
    if (!carried_.empty())
        for (std::size_t i : keptOnly()) n += runKept_[i].status == "staged" || runKept_[i].status == "restaged" ? 1 : 0;
    return n;
}

std::vector<std::size_t> ComposerSessionService::keptOnly() const {
    std::vector<std::size_t> out;
    if (!coordinator_ || isRunning()) return out;
    const auto& listed = coordinator_->proposals();
    for (std::size_t i = 0; i < runKept_.size(); ++i)
        if (std::none_of(listed.begin(), listed.end(), [&](const orch::SessionProposal& p) { return p.id == runKept_[i].id; }))
            out.push_back(i);
    return out;
}

// Reader C 2: a proposal stored during a run that ended without a review (cancel, storing failure) is decided through its
// stored candidate, as a restored one is; the decision is saved in the session's record.
bool ComposerSessionService::decideKept(int keptRow, bool approve) {
    const auto only = keptOnly();
    if (keptRow < 0 || keptRow >= static_cast<int>(only.size())) {
        setRefusal(tr("Select a staged change first."));
        emit updated();
        return false;
    }
    auto& p = runKept_[only[static_cast<std::size_t>(keptRow)]];
    if ((p.status != "staged" && p.status != "restaged") || !p.candidateRevision) {
        setRefusal(tr("%1 is not awaiting approval.").arg(q(p.id)));
        emit updated();
        return false;
    }
    const QString id = q(p.id);
    if (!approve) {
        if (p.candidateRevision) noteRejection(*p.candidateRevision, p.candidateHash);  // MG-2900: stored by persist
        p.status = "rejected";  // the candidate version stays stored (never deleted here)
        if (const auto it = saved_.find(p.id); it != saved_.end() && it->second.candidateRevision == p.candidateRevision) it->second.status = p.status;
        setStatus(QString());
        const Status st = persist();
        if (st.ok()) {
            setStatus(tr("Rejected %1. The decision is saved in the song.").arg(id));
        } else {
            setRefusal(tr("Rejected %1, but the decision could not be saved (%2).").arg(id, q(st.error().code)));
        }
        emit updated();
        return true;
    }
    const std::string aiRole = p.role;
    QString why;
    if (!doc_->acceptStoredCandidate(QString::fromStdString(p.candidateRevision->str()), QString::fromStdString(p.candidateHash),
                                     q(tokenNow(p.baseToken)), tr("Composer session: approve %1 (%2)").arg(id, q(p.role)), &why,
                                     docBranch_)) {
        emit aiChangeDecided(false, q(shell::aiChangeRefusedText(aiRole, doc_->lastErrorCode().toStdString(), why.toStdString())));
        setStatus(tr("Not applied: %1 %2").arg(doc_->lastErrorCode(), why));
        emit updated();
        return false;
    }
    p.status = "applied";
    for (auto& other : runKept_)  // the other stored proposals were prepared against the replaced version
        if (&other != &p && (other.status == "staged" || other.status == "restaged")) other.status = "withdrawn";
    coordinator_->withdrawWaiting("made for the version before an approved change");  // MG-5022: also what a resumed run gave again
    setStatus(QString());
    const Status st = persist();
    if (st.ok()) {
        setStatus(tr("Approved %1; the composition was updated (undo is available). The decision is saved in the song.").arg(id));
    } else {
        setRefusal(tr("Approved %1, but the decision could not be saved (%2).").arg(id, q(st.error().code)));
    }
    emit updated();
    return true;
}

bool ComposerSessionService::answerBroughtNothing() const {
    const auto& all = coordinator_->proposals();
    return !notKept_.empty() && std::none_of(all.begin(), all.end(), [&](const auto& p) { return awaiting(p.status) && notKept_.count(p.id); });
}

// MG-4103 (reader K 1): a run that ended because an answer could not be stored lists that answer for approval; the status
// says whether its proposals are saved yet (the run's own save may have succeeded) and that a later save tries again.
void ComposerSessionService::noteUnsavedAnswer() {
    if (!coordinator_ || isRunning() || coordinator_->status() != orch::SessionStatus::Failed) return;
    if (coordinator_->error().rfind("orch.coord.keep", 0) != 0) return;
    const int unsaved = waitingUnstored();
    if (answerBroughtNothing())
        setStatus(status_ + tr(" The answer that could not be stored brought no change that can be approved."));  // MG-4399
    else if (unsaved > 0)
        setStatus(status_ + tr(" The answer that could not be stored is listed for approval: %n proposal(s) are not saved yet; the "
                               "next save of the song tries again.", nullptr, unsaved));
    else
        setStatus(status_ + tr(" The answer that could not be stored then is listed for approval and saved now."));
}

Status ComposerSessionService::persistRunning() {
    (void)storeRejections();  // MG-2900: one that couldn't be stored before the run went on
    const auto rec = buildRecord();
    const auto st = doc_->saveDraftOn(docBranch_, QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump()));
    noteRecord(st, rec);
    return st;
}

bool ComposerSessionService::noteSaveOutcome(const Status& st) {
    if (st.ok()) return true;
    setStatus(status_ + tr(" (session not saved: %1 [%2])").arg(q(st.error().message), q(st.error().code)));
    return false;
}

bool ComposerSessionService::persistsHere() const {
    auto* svc = doc_->workspaceService();
    if (!doc_->bridge() || !svc || svc->readOnly()) return false;
    return !docBranch_.isEmpty();  // empty: started without a song folder, kept in none
}

bool ComposerSessionService::restoreFromWorkspace() {
    if (coordinator_ || isRunning()) return false;
    loadResumeRecord();  // MG-611 follow-up: read only; nothing is sent until the person resumes
    (void)noteOffer();
    const auto text = doc_->draft(QString::fromUtf8(ws::kSessionDraftKey));
    const QString sent = interruptedRunSent();  // MG-4783
    const QString damaged = recordUnreadable_
                                ? tr("The record of an AI run in this song can't be read: requests may have been sent and charged. It can't be resumed.")
                                : QString();
    const auto resumable = resumeInfo();
    const QString run = resume_ ? q(resume_->run) : QString();  // MG-4749 FR-020: named after a restart too
    if (!text) {
        if (sent.isEmpty() && resumable.available)
            setStatus(tr("AI run %1 was interrupted before its first save; nothing was sent. Choose Resume interrupted run to continue it.").arg(run));
        else if (!sent.isEmpty())
            setStatus(tr("AI run %1 was interrupted before its first save.").arg(run) + QLatin1Char(' ') + sent + QLatin1Char(' ') +
                      (resumable.available ? resumeHint(tr("Choose Resume interrupted run to continue it"))
                                           : tr("It can't be resumed: %1.").arg(resumable.reason)));
        else if (runSentNothing())
            setStatus(tr("AI run %1 was interrupted before its first save; nothing was sent. It can't be resumed: %2.").arg(run, resumable.reason));
        else if (!damaged.isEmpty())
            setStatus(damaged);
        else
            return false;
        emit updated();
        return false;
    }
    auto rec = ws::parseSessionRecord(text->toStdString());
    if (!rec.ok()) {
        setStatus(tr("The saved composer session could not be read (%1); it was ignored.").arg(q(rec.error().code)) +
                  (sent.isEmpty() ? QString() : tr(" AI run %1 was interrupted.").arg(run) + QLatin1Char(' ') + sent) +
                  (damaged.isEmpty() ? QString() : QLatin1Char(' ') + damaged));
        emit updated();
        return false;
    }
    restored_ = ws::markInterrupted(std::move(rec).take());
    // MG-2901: the program may have stopped between an approved version and this record; the versions say which changes they hold.
    QString unchecked;
    if (auto* bridge = doc_->bridge(); bridge && doc_->workspaceService()) {
        auto rd = doc_->workspaceService()->store().read();
        auto decided = rd.ok() ? ws::decidedDrafts(*rd.value()) : Result<ws::DecidedDrafts>(rd.error());
        if (decided.ok()) ws::correctDecided(*restored_, decided.value(), bridge->head().branch.id);
        // MG-5313: the approval may stand in a part of the records that can't be read.
        const Status all = decided.ok() ? rd.value()->whole() : Status(decided.error());
        if (!all.ok()) unchecked = tr(" It could not be checked whether a waiting change is already in the song (%1).").arg(q(all.error().code));
    }
    providerMode_ = QStringLiteral("offline");  // nothing is sent on reopen
    docBase_ = q(restored_->baseToken);
    docBranch_ = doc_->activeBranchId();  // MG-382: the record was restored from this branch's checkpoint
    std::size_t open = 0;
    for (const auto& p : restored_->proposals) open += (p.status == "staged" || p.status == "restaged") && p.candidateRevision ? 1 : 0;
    // MG-4783: "nothing was sent" speaks of the run, so it is said of an offline one only.
    const bool offline = sent.isEmpty() && damaged.isEmpty() && (restored_->providerMode.empty() || restored_->providerMode == "offline");
    setStatus((offline ? tr("Restored the saved composer session (%1): %2 change(s) can still be approved or rejected; nothing was sent.")
                       : tr("Restored the saved composer session (%1): %2 change(s) can still be approved or rejected; opening it sent nothing."))
                  .arg(q(restored_->status))
                  .arg(open));
    if (const QString said = offlineRolesText(restored_->offlineRoles); !said.isEmpty()) setStatus(status_ + QLatin1Char(' ') + said);  // MG-4735
    if (resumable.available && sent.isEmpty())
        setStatus(status_ + (offline ? tr(" AI run %1 was interrupted: choose Resume interrupted run to continue it.")
                                     : tr(" AI run %1 was interrupted; it sent nothing. Choose Resume interrupted run to continue it.")).arg(run));
    else if (resumable.available)
        setStatus(status_ + tr(" AI run %1 was interrupted.").arg(run) + QLatin1Char(' ') + sent + QLatin1Char(' ') +
                  resumeHint(tr("Choose Resume interrupted run to continue it")));
    else if (!sent.isEmpty())  // MG-4783
        setStatus(status_ + tr(" AI run %1 was interrupted.").arg(run) + QLatin1Char(' ') + sent + QLatin1Char(' ') + tr("It can't be resumed: %1.").arg(resumable.reason));
    else if (!damaged.isEmpty())
        setStatus(status_ + QLatin1Char(' ') + damaged);
    else if (runSentNothing())
        setStatus(status_ + tr(" AI run %1 was interrupted; it sent nothing. It can't be resumed: %2.").arg(run, resumable.reason));
    else if (restored_->status == "interrupted")  // MG-4103: a run stopped mid-way; its stored answers are listed
        setStatus(status_ + tr(" The AI run was interrupted; the answers stored before it stopped are listed and nothing was sent again."));
    if (!unchecked.isEmpty()) setStatus(status_ + unchecked);
    emit updated();
    return true;
}

// ---------------------------------------------------------------- MG-611 follow-up: resumable runs

void ComposerSessionService::putBackRecord(std::optional<ResumeRecord> before) {
    if (before) {
        resume_ = std::move(before);
    } else {
        resume_->state = "done";
        resume_->neverRan = true;  // MG-4871: names the session, but is no run of its plan
    }
    // Kept for the next save that works, in place of the record of the run that did not go on.
    if (recordBranch_ == doc_->activeBranchId()) (void)doc_->setDraftDirty(QString::fromUtf8(kResumeDraftKey), q(resumeRecordText(*resume_)));
}

std::string ComposerSessionService::resumeRecordText(const ResumeRecord& record) {
    Json j = Json::object();
    // Only what an older program would treat wrongly: a run that can go on, with an offline role that belongs to it (amendment 001).
    orch::SessionConfig run;
    run.roles = record.params.roles;
    const auto order = orch::sessionRoleOrder(run);
    const bool offlineRole = record.state != "done" && std::any_of(record.roleLimits.begin(), record.roleLimits.end(), [&](const auto& l) {
        return l.second.offline && (record.params.roles.empty() || std::find(order.begin(), order.end(), l.first) != order.end());
    });
    j["schema"] = offlineRole ? kResumeSchemaOffline : kResumeSchema;
    j["run"] = record.run;
    j["session"] = record.session;
    j["plan"] = record.plan.size() <= kMaxResumePlanBytes ? record.plan : std::string();
    j["origin"] = record.origin;
    j["state"] = record.state;
    if (record.neverRan) j["never_ran"] = true;  // MG-4871: absent in older records
    j["base_token"] = record.baseToken;
    j["base_song"] = record.baseSong;  // MG-4749: absent in older records
    j["base_music"] = record.baseMusic;
    Json locks = Json::array();
    for (const auto& l : record.baseLocks) locks.push(l);
    j["base_locks"] = locks;
    if (!record.requests.empty()) j["requests"] = record.requests;  // MG-4783: absent in older records
    if (!record.model.name.empty()) {  // MG-4765: absent in older records
        j["model"] = record.model.name;
        j["provider"] = record.model.provider;
    }
    if (!record.earlierModels.empty()) {
        Json earlier = Json::array();
        for (const auto& m : record.earlierModels) {
            Json one = Json::object();
            one["model"] = m.name;
            one["provider"] = m.provider;
            earlier.push(one);
        }
        j["earlier_models"] = earlier;
    }
    if (!record.params.account.mark().empty()) j["account"] = record.params.account.mark();  // MG-5429: absent in older records
    if (record.padBassGuard) j["pad_bass_guard"] = *record.padBassGuard;  // MG-1544: absent in older records
    if (!record.toolsOffWhy.empty()) j["tools_off_why"] = record.toolsOffWhy;  // MG-1375: absent when the settings were read
    if (record.toolsOffSinceResume) j["tools_off_since_resume"] = true;
    const auto& p = record.params;
    Json pj = Json::object();
    pj["genre"] = p.genre.toStdString();
    pj["duration_seconds"] = p.durationSeconds;
    pj["seed"] = p.seed;
    pj["max_steps"] = p.maxSteps;
    pj["provider_calls"] = p.providerCalls;
    pj["use_provider"] = p.useProvider;
    pj["use_tools"] = p.useTools;
    pj["tool_turns"] = p.toolTurns;  // MG-1593
    if (!p.roles.empty()) {  // MG-614: a resumed run runs the same roles (absent = the default session)
        Json rs = Json::array();
        for (const auto& r : p.roles) rs.push(r);
        pj["roles"] = rs;
    }
    if (!record.roleLimits.empty()) {  // MG-1313
        Json ls = Json::object();
        for (const auto& [role, l] : record.roleLimits) {
            Json o = Json::object();
            o["offline"] = l.offline;
            o["reason"] = l.reason;
            o["requests"] = l.maxRequests;
            o["output_tokens"] = l.maxOutputTokens;
            if (!l.savedModel.empty()) {
                o["saved_model"] = l.savedModel;
                o["run_model"] = l.runModel;
            }
            ls[role] = o;
        }
        pj["role_limits"] = ls;
    }
    j["params"] = pj;
    return j.dump();
}

Status ComposerSessionService::saveResumeRecord() {
    if (!resume_ || !doc_->workspaceService()) return okStatus();
    auto st = doc_->saveDraftOn(recordBranch_, QString::fromUtf8(kResumeDraftKey), q(resumeRecordText(*resume_)));
    if (!st.ok()) setStatus(status_ + tr(" (resume record not saved: %1 [%2])").arg(q(st.error().message), q(st.error().code)));
    else recordUnreadable_ = false;  // replaced by a whole one
    return st;
}

void ComposerSessionService::loadResumeRecord() {
    resume_.reset();
    recordUnreadable_ = false;
    recordBranch_ = doc_->activeBranchId();
    const auto text = doc_->draft(QString::fromUtf8(kResumeDraftKey));
    if (!text) return;
    recordUnreadable_ = true;  // MG-4783: until all of it is read; a run that can't be named is no "nothing was sent"
    auto j = Json::parse(text->toStdString());
    if (!j.ok() || !j.value().isObject()) return;
    if (const std::string schema = j.value()["schema"].asString(); schema != kResumeSchema && schema != kResumeSchemaOffline) return;  // never guessed
    const Json& v = j.value();
    ResumeRecord r;
    r.run = v["run"].asString();
    r.session = v["session"].asString();
    r.plan = v["plan"].asString();
    r.origin = v["origin"].asString();
    r.state = v["state"].asString();
    r.neverRan = v["never_ran"].asBool();
    r.baseToken = v["base_token"].asString();
    r.baseSong = v["base_song"].asString();
    r.baseMusic = v["base_music"].asString();
    if (v["base_locks"].isArray())
        for (const auto& l : v["base_locks"].asArray()) r.baseLocks.insert(l.asString());
    r.requests = v["requests"].asString();
    r.model = {v["model"].asString(), v["provider"].asString()};
    if (v["earlier_models"].isArray())
        for (const auto& m : v["earlier_models"].asArray()) r.earlierModels.push_back({m["model"].asString(), m["provider"].asString()});
    r.params.account = AccountInUse::stored(v["account"].asString());
    if (v["pad_bass_guard"].isBool()) r.padBassGuard = v["pad_bass_guard"].asBool();
    r.toolsOffWhy = v["tools_off_why"].asString();
    r.toolsOffSinceResume = v["tools_off_since_resume"].asBool(false);
    const Json& p = v["params"];
    r.params.genre = q(p["genre"].asString());
    r.params.durationSeconds = static_cast<int>(p["duration_seconds"].asInt(60));
    r.params.seed = static_cast<int>(p["seed"].asInt(1));
    r.params.maxSteps = static_cast<int>(p["max_steps"].asInt(16));
    r.params.providerCalls = static_cast<int>(p["provider_calls"].asInt(4));
    r.params.useProvider = p["use_provider"].asBool();
    r.asksModel = !p["use_provider"].isBool() || r.params.useProvider;
    r.params.useTools = p["use_tools"].asBool();
    r.params.toolTurns = static_cast<int>(p["tool_turns"].asInt(orch::kDefaultRoleToolTurns));  // MG-1593: older records: 4
    if (p["roles"].isArray())
        for (const auto& x : p["roles"].asArray())
            if (x.isString()) r.params.roles.push_back(x.asString());
    if (p.isObject() && p.contains("role_limits")) {  // MG-1313: a record that can't be read isn't offered
        if (!p["role_limits"].isObject()) return;
        for (const auto& [role, l] : p["role_limits"].asObject()) {
            if (!l.isObject() || !l["offline"].isBool() || !l["reason"].isString() || !l["requests"].isInt() || !l["output_tokens"].isInt()) return;
            r.roleLimits[role] = {l["offline"].asBool(), l["reason"].asString(), static_cast<int>(l["requests"].asInt()),
                                  static_cast<int>(l["output_tokens"].asInt()), l["saved_model"].asString(), l["run_model"].asString()};
        }
    }
    // Without a saved session only a run of a model that does not charge, started in the Session tab.
    if (!orch::validRoleLoopRunId(r.run) || !(ws::SessionId::parse(r.session).ok() || (r.session.empty() && r.requests == "free"))) return;
    recordUnreadable_ = false;
    resume_ = std::move(r);
}

void ComposerSessionService::settleResumeRecord() {
    if (!resume_ || resume_->run != runId_ || resume_->state == "done") return;
    auto* svc = doc_->workspaceService();
    if (!svc || svc->readOnly()) return;
    auto open = orch::openRunLoops(svc->store(), runId_);
    // A run without a saved session has nothing to resume, so its end is told by the session alone.
    // MG-5022: also a run that failed, for example because the song could not store an answer; else its other roles are only to be had by a new run
    const bool stopped = coordinator_ && (coordinator_->status() == orch::SessionStatus::Cancelled || coordinator_->status() == orch::SessionStatus::Failed);
    // MG-1313: an unfinished request of a role that is offline by now is no open work; a complete answer that could not be used now is.
    if (open.ok() && !stopped)
        std::erase_if(open.value(), [this](const ws::LoopInfo& l) {
            return l.status == ws::LoopStatus::InProgress && std::any_of(resume_->roleLimits.begin(), resume_->roleLimits.end(), [&](const auto& x) {
                return x.second.offline && orch::loopOfRole(runId_, x.first, l.loop);
            });
        });
    const bool unread = std::any_of(storedRoles_.begin(), storedRoles_.end(), [this](const StoredRole& s) { return s.complete && storedUse(s.role) == StoredUse::Failed; });
    resume_->state = !resume_->session.empty() && (stopped || unread || notRecorded_->unreadNow() || !open.ok() || !open.value().empty()) ? "interrupted" : "done";
    (void)saveResumeRecord();
    if (resume_->state == "interrupted" && resumeInfo().available)
        setStatus(status_ + QLatin1Char(' ') +
                  (!notRecorded_->answer
                       ? resumeHint(tr("The AI run did not finish; choose Resume interrupted run to continue it"))
                   : lostAnswerInTab()
                       ? tr("The AI run did not finish; choose Resume interrupted run to continue it. It asks before that answer is asked for again.")
                       : tr("The AI run did not finish; choose Resume interrupted run to continue it. It asks before the lost part is sent again.")));
}

QString ComposerSessionService::withoutAnswerText() const {
    if (!coordinator_ || isRunning()) return {};
    if (askAgain_->noCallsLeft)
        return tr("Stopped at %1: with the settings of now it would be asked again, but its calls for this run are used up. Nothing more was sent "
                  "and the run is kept.").arg(askAgain_->stoppedAt);
    if (!askAgain_->stoppedAt.isEmpty())
        return tr("Stopped before %1 was asked again. Nothing more was sent and the run is kept.").arg(askAgain_->stoppedAt);
    if (*otherAccount_) return tr("Stopped: another Claude account would have paid than the one you agreed to. Nothing more was sent, and what arrived is kept.");
    const auto no = coordinator_->noAnswer();
    if (!no) return {};
    const QString at = roleTitle(coordinator_->stoppedAt());
    // Counted from the records: they hold the requests of the roles that this Resume did not come to, too.
    const auto sent = orch::runSends(doc_->workspaceService()->store(), runId_);
    const bool noneLeft = std::max(sent.ok() ? sent.value().counted : 0, coordinator_->usage().providerCalls) >= params_.providerCalls;
    if (no->code == "ws.toolloop.changed")
        return tr("Stopped at %1: its settings changed too often in this run, so it can't be asked again. Nothing more was sent and the run is kept.").arg(at);
    if (no->code == "budget.time") {  // MG-4649: the role's loop used up its time; Resume gives it new time
        if (noneLeft)  // finding 10: with no calls left, new time would not send anything, so Resume is not offered for it
            return tr("Stopped at %1: its time for this run ran out, and this run has no calls left. Nothing more was sent and the run is kept.").arg(at);
        return tr("Stopped at %1: its time for this run ran out. Nothing more was sent and the run is kept.").arg(at) +
               (paidRun_ ? tr(" Resume interrupted run sends paid requests again, with new time.") : tr(" Choose Resume interrupted run to go on, with new time."));
    }
    if (no->code == "budget.calls" && !noneLeft)
        return tr("Stopped at %1: its calls for this run are used up. Nothing more was sent and the run is kept.").arg(at);
    if (no->code == orch::kRunLimitCode || no->code == "budget.calls" || no->code == "tool.budget_exhausted")  // ruling 412: the run's own limit
        return noneLeft
                   ? tr("Stopped at %1: this run has no calls left. Nothing more was sent and the run is kept.").arg(at)
                   : tr("Stopped at %1: this run's limit of output tokens is used up. Nothing more was sent and the run is kept.").arg(at);
    const bool limit = (no->kind == ai::FailureKind::LimitExceeded && no->code != ai::kPriceMissingCode) || no->kind == ai::FailureKind::SpendLimit;
    QString said = (limit ? tr("Stopped at %1: a usage limit was reached. The run is kept; its remaining roles were not made offline. Choose Resume "
                               "interrupted run when the limit allows requests again.").arg(at)
                    : no->kind == ai::FailureKind::Cancelled
                        ? tr("Stopped at %1: its request was stopped before an answer came. The run is kept.").arg(at)
                        : tr("Stopped at %1: %2 can't be used now. The run is kept.").arg(at, modelText({providerModel_.toStdString(), providerProfile_.toStdString()}))) +
                   QLatin1Char(' ') + q(no->message);
    if (paidRun_ && !ai::failedBeforeSending(*no) && !ai::refusedByProvider(*no))
        said += tr(" The last request may have been charged; Resume asks you about it first.");
    return said;
}

// MG-4783: an answer that the song does not hold can't be used again. Only complete records allow the promise.
QString ComposerSessionService::resumeHint(const QString& choose) const {
    if (!resume_ || !resume_->params.useProvider || resume_->requests == "free") return choose + QLatin1Char('.');
    if (auto* song = doc_->workspaceService(); song && resume_->requests == "recorded" && orch::runSends(song->store(), resume_->run).ok())
        return choose + tr("; answered requests are not sent again without asking you.");
    return choose + tr(". Answers that the song does not hold may be asked and paid for again.");
}

// MG-4783: read only, from the run's own send records. "Nothing" (empty) only when they are readable, complete and hold no send.
QString ComposerSessionService::interruptedRunSent() const {
    if (!resume_ || resume_->state == "done" || !resume_->params.useProvider) return {};
    auto* song = doc_->workspaceService();
    if (!song) return {};
    const auto sent = orch::runSends(song->store(), resume_->run);
    if (!sent.ok()) return tr("Some records of sent requests in this song can't be read (%1): this run may have sent requests that were charged.").arg(q(sent.error().code));
    const bool noCharge = resume_->requests == "free", complete = resume_->requests == "recorded";
    const int answered = sent.value().answered, open = sent.value().unanswered;
    if (answered + open == 0) {
        if (complete) return {};
        return noCharge ? tr("Requests may have been sent; its model does not charge.")
                    : tr("The song does not show whether it sent requests: some may have been sent and charged.");
    }
    if (noCharge) return tr("Requests answered: %1. Without a saved answer: %2; its model does not charge.").arg(answered).arg(open);
    // Only of the Claude API is it known that an answer is charged; another server is its operator's matter.
    const auto claude = [](const ResumeRecord::Model& m) { return m.provider == ai::providerKindName(ai::ProviderKind::Claude); };
    const bool charged = claude(resume_->model) && std::all_of(resume_->earlierModels.begin(), resume_->earlierModels.end(), claude);
    QString said = (answered == 0 ? tr("Requests answered: %1.")
                    : charged     ? tr("Requests answered: %1 (charged).")
                                  : tr("Requests answered: %1 (may have been charged).")).arg(answered);
    // A request is recorded before it leaves, so the program can end in between.
    if (open > 0) said += QLatin1Char(' ') + tr("Without a saved answer: %1 (may have been sent and charged).").arg(open);
    if (!complete) said += QLatin1Char(' ') + tr("There may be more: not every request was recorded.");
    return said;
}

// MG-4783: the studio ended during a run whose complete and readable records hold no request.
bool ComposerSessionService::runSentNothing() const {
    return resume_ && resume_->state == "running" && resume_->params.useProvider && interruptedRunSent().isEmpty();
}

// MG-4749: what changed and the way out when only the locks are not as they were at the start of the interrupted run.
QString ComposerSessionService::lockChangeText() const {
    if (resume_->baseMusic.empty() || musicHash(doc_->comp()) != resume_->baseMusic) return {};
    const auto now = ws::lockNames(doc_->comp());
    std::set<std::string> added, removed;
    std::set_difference(now.begin(), now.end(), resume_->baseLocks.begin(), resume_->baseLocks.end(), std::inserter(added, added.end()));
    std::set_difference(resume_->baseLocks.begin(), resume_->baseLocks.end(), now.begin(), now.end(), std::inserter(removed, removed.end()));
    if (added.empty() && removed.empty()) return {};
    QStringList out;
    if (!added.empty()) out << tr("The lock on %1 was added after this run started.").arg(q(ws::lockNamesText(added)));
    if (!removed.empty()) out << tr("The lock on %1 was removed after this run started.").arg(q(ws::lockNamesText(removed)));
    out << (removed.empty() ? tr("Remove it to continue the run, or start a new run.")
            : added.empty() ? tr("Set it again to continue the run, or start a new run.")
                            : tr("Set the locks as they were to continue the run, or start a new run."))
        << tr("The answers you already have are kept.");
    return out.join(QLatin1Char(' '));
}

ComposerSessionService::ResumeInfo ComposerSessionService::resumeInfo() const {
    ResumeInfo i;
    if (!resume_) {
        i.reason = recordUnreadable_ ? tr("the record of the AI run can't be read") : tr("there is no interrupted AI run");
        return i;
    }
    i.runId = q(resume_->run);
    i.session = q(resume_->session);
    i.state = q(resume_->state);
    i.neverRan = resume_->neverRan;
    if (resume_->state == "done") {
        i.reason = tr("the last AI run finished");
        return i;
    }
    if (runGoing()) {
        i.reason = tr("a session is running");
        return i;
    }
    if (resume_->session.empty()) {
        i.reason = tr("a run of a model that does not charge, started in the Session tab, has no Resume");
        return i;
    }
    if (auto* song = doc_->workspaceService()) {  // MG-4749: a run that the person cancelled is never offered again
        const Status st = orch::storedRunStatus(song->store(), ws::SessionId::parse(resume_->session).value());
        const bool goesOn = !resume_->asksModel && !st.ok() && st.error().code == ws::kPartReadCode;  // MG-5313
        if (!st.ok() && !goesOn && !orch::runMayWait(st.error()) && st.error().code != "orch.session.interrupted") {
            i.reason = st.error().code == "orch.cancel.cancelled" ? tr("the run was cancelled")
                       : st.error().code == "orch.session.closed" ? tr("the run's session is closed")
                                                                  : tr("the run's session cannot be read (%1)").arg(q(st.error().code));
            return i;
        }
    }
    if (resume_->plan.empty() || resume_->origin != "plan") {
        i.reason = resume_->plan.empty() && resume_->origin != "plan" && resume_->requests == "recorded"  // MG-4783: a paid run from a brief
                       ? runSentNothing() ? tr("a run that was started from a brief has no Resume")
                         : tr("a run that was started from a brief has no Resume; its answers stay in the song, but a new start asks for "
                            "them again, and they are paid for again")
                       : tr("the run's plan was not kept");
        return i;
    }
    if (std::count(resume_->params.roles.begin(), resume_->params.roles.end(), orch::kLeadComposerRole) > 0) {  // MG-5022: its brief isn't kept
        i.reason = tr("the lead composer worked in this run, and such a run cannot be continued; its stored changes stay listed");
        return i;
    }
    auto* svc = doc_->workspaceService();
    if (!svc) {
        i.reason = tr("no song workspace is open");
        return i;
    }
    // MG-4749: or the same song again, locks included: a request names them, so with others its recorded answer would not fit.
    if (recordBranch_ != doc_->activeBranchId() ||
        (doc_->revisionToken().toStdString() != resume_->baseToken && (resume_->baseSong.empty() || songHash(doc_->comp()) != resume_->baseSong))) {
        i.reason = recordBranch_ != doc_->activeBranchId()
                       ? tr("the run belongs to another branch; switch to it")
                       : tr("the song changed since the run started; go back to that version with Undo or the history, or start a new "
                            "generation, which asks for paid answers again");
        if (recordBranch_ == doc_->activeBranchId()) i.lockChange = lockChangeText();
        return i;
    }
    auto open = orch::openRunLoops(svc->store(), resume_->run, true);
    if (!open.ok() && !resume_->asksModel && open.error().code == ws::kPartReadCode) open = std::vector<ws::LoopInfo>{};  // MG-5313
    if (!open.ok()) {
        i.reason = tr("the run's records cannot be read (%1)").arg(q(open.error().code));
        return i;
    }
    i.openLoops = static_cast<int>(open.value().size());
    auto rd = svc->store().read();
    for (const auto& l : open.value()) {
        const auto turn = l.status == ws::LoopStatus::DecisionNeeded ? l.unknownTurn : l.failedTurn;
        if (!turn) continue;
        LoopDecision d;
        d.loop = q(l.loop);
        d.turn = *turn;
        d.noAnswer = l.failedTurn == turn;
        d.task = l.task;
        if (rd.ok())
            if (auto t = rd.value()->task(l.task); t.ok() && t.value()) d.role = q(t.value()->role);
        i.decisions.push_back(std::move(d));
    }
    i.available = true;
    return i;
}

QString ComposerSessionService::modelText(const ResumeRecord::Model& model) {
    const QString way = model.provider == ai::providerKindName(ai::ProviderKind::Claude)            ? tr("Claude API")
                        : model.provider == ai::providerKindName(ai::ProviderKind::LocalCompatible) ? tr("local AI")
                                                                                                     : tr("test provider");
    return tr("%1 (%2)").arg(model.name == "unreported" ? tr("a model without a name") : q(model.name), way);
}

QString ComposerSessionService::noAiText(const ResumeRecord::Model& model, const QString& notice) {
    return tr("Not resumed: %1 can't be used now. The run is kept.").arg(model.name.empty() ? tr("the AI model of this run") : modelText(model)) +
           QLatin1Char(' ') + notice;
}

// MG-4765: builds the connection of now, which sends nothing, and compares its model with the record's.
QString ComposerSessionService::modelRefusal() {
    if (!resume_->params.useProvider) return {};
    const auto provider = modelForRun();
    const auto access = std::exchange(nextAccess_, std::nullopt);
    if (!provider)
        return noAiText(resume_->model, access ? tr("Offline: provider unavailable (%1).").arg(access->unavailable) : tr("Offline: no provider is configured."));
    QString name = overrideProvider_ ? overrideModel_ : access->model.isEmpty() ? access->request.model : access->model;
    name = name.trimmed();
    const ResumeRecord::Model now{name.isEmpty() ? std::string("unreported") : name.toStdString(), ai::providerKindName(provider->capabilities().kind)};
    resumeModel_ = now;
    if (access && !access->noPrice.isEmpty()) return noAiText(now, access->noPrice);  // every request would be refused
    // Two models without a name may be two different ones. A handed-in provider has no settings to name it from.
    if (now == resume_->model && (!name.isEmpty() || overrideProvider_)) return {};
    const bool named = !resume_->model.name.empty();
    const QString before = named ? modelText(resume_->model) : QString();
    if (modelPrompter_ && modelPrompter_(before, modelText(now))) return {};
    return named ? tr("Not resumed: this run last went on with %1, and %2 is chosen now. To go on with %1, choose it in the Models panel and "
                      "resume again. Nothing was sent by this Resume.").arg(before, modelText(now))
                 : tr("Not resumed: the record of this run doesn't say which model it started with, and %1 is chosen now. Nothing was sent by this Resume.")
                       .arg(modelText(now));
}

bool ComposerSessionService::resumeRun(std::shared_ptr<ai::ModelProvider> provider, const QString& model, const QString& profile) {
    auto refuse = [this](const QString& why) {
        setRefusal(why);
        emit updated();
        return false;
    };
    // MG-4765: a run whose plan waits, perhaps on another branch, goes on with its own connection and record. A Resume that is refused
    // later would already have replaced them.
    if (!isRunning() && runGoing())
        return refuse(tr("Not resumed: the plan of run %1 waits for your decision. Approve or reject it, or cancel that run, and resume again. "
                         "Nothing was sent by this Resume.").arg(q(runId_)));
    const ResumeInfo info = resumeInfo();
    offer_.reset();
    if (!info.lockChange.isEmpty()) return refuse(info.lockChange + QLatin1Char(' ') + tr("Nothing was sent."));
    if (!info.available) return refuse(tr("Nothing to resume: %1.").arg(info.reason));
    tryRejectionsSoon();
    // MG-5022: a paid answer that is only in memory would be gone with the old run, and paid for once more.
    if (unsavedAnswers() > 0 && !saveUnsavedAnswers())
        return refuse(unsavedAnswers() == 1
                          ? tr("Not resumed: 1 change of the last AI answer is not saved in the song yet. Approve or reject it, or resume when the song "
                               "can be saved. Nothing was sent.")
                          : tr("Not resumed: %1 changes of the last AI answer are not saved in the song yet. Approve or reject them, or resume when "
                               "the song can be saved. Nothing was sent.").arg(unsavedAnswers()));
    // MG-4707 FR-007, FR-009: before any question; start() would refuse it too, but not say what becomes of the answers (owner wording, draft).
    // A damaged song is open read-only too; another window or folder doesn't help then, so the damage is named first (MG-4049).
    if (const QStringList& damage = doc_->songDamage().problems; resume_->params.useProvider && !damage.isEmpty())
        return refuse(tr("Not resumed: the song file is damaged (%1), so nothing is stored into it and a new answer could not be saved. You can restore "
                         "a backup as a new workspace (File > Restore Backup as New Workspace) or save a recovery copy (Edit > Save Recovery Copy). "
                         "Nothing was sent.").arg(damage.front()));
    if (resume_->params.useProvider && !doc_->mayStartPaidWork())
        return refuse(doc_->workspaceReadOnly()
                          ? tr("Not resumed: this song is open read-only in this window, so a new answer could not be saved. The answers that this run "
                               "already has stay in the song and are not asked for again. If another window or program has the song open, resume "
                               "there, or close it there and open the song here again; otherwise open the song from a folder you can write to, then "
                               "resume. Nothing was sent.")
                          : tr("Not resumed: saving the song is failing, so a new answer could not be saved. The answers that this run already has "
                               "stay in the song and are not asked for again. Retry the save (Edit > Retry save, or the save status), then resume. "
                               "Nothing was sent."));
    if (!info.decisions.empty() && !loopPrompter_)
        return refuse(info.decisions.size() == 1 ? tr("Not resumed: the song holds no answer to 1 turn that was sent; decide it first.")
                                                 : tr("Not resumed: the song holds no answer to %1 turns that were sent; decide each one first.").arg(info.decisions.size()));
    if (resume_ && resume_->params.useProvider)  // MG-4338: before the person decides about the turns
        if (const auto no = ai::privateRefusal(doc_->privateMarksSource()())) return refuse(q(no->message));
    if (resume_->params.useProvider && !mayDropAnswer()) return false;  // MG-5292: the first question, after the refusals that ask nothing
    overrideProvider_ = provider;
    overrideModel_ = model;
    const QString otherModel = modelRefusal();  // MG-4765: first, so every later question is about a known model
    const QStringList again = otherModel.isEmpty() ? rolesPaidAgain() : QStringList();
    overrideProvider_.reset();
    if (!otherModel.isEmpty()) return refuse(otherModel);
    if (!again.isEmpty() && !(payAgainPrompter_ && payAgainPrompter_(again)))
        return refuse(tr("Not resumed: this run was started by an older version of the studio, and the song holds no answer of at least %1. They may be "
                         "asked and paid for again. Nothing was sent.")
                          .arg(again.join(QStringLiteral(", "))));
    decided_.clear();
    int callsLeft = 0;  // MG-4765: no question about a repetition that the run's limit doesn't allow
    if (!info.decisions.empty()) {
        const auto sent = orch::runSends(doc_->workspaceService()->store(), resume_->run);
        if (!sent.ok()) return refuse(tr("Not resumed: the run's records can't be read (%1). Nothing was sent by this Resume.").arg(q(sent.error().code)));
        callsLeft = resume_->params.providerCalls - sent.value().counted;
    }
    for (auto d : info.decisions) {  // the person's decision; never an automatic resend. start() stores it once the run goes on
        d.noCallsLeft = callsLeft <= 0;
        const LoopChoice choice = loopPrompter_(d);
        if (choice == LoopChoice::Cancel)
            return refuse(tr("Not resumed: the decision about turn %1 of %2 is still open; nothing was sent.").arg(d.turn).arg(d.role));
        if (choice == LoopChoice::Retry && callsLeft-- <= 0)
            return refuse(tr("Not resumed: this run has no calls left, so turn %1 of %2 can't be sent again. The run is kept. Nothing was sent by this "
                             "Resume.").arg(d.turn).arg(d.role));
        decided_.emplace_back(d, choice);
    }
    auto compiled = compilePlan(q(resume_->plan),
                                gen::padBassGuardFor(&doc_->comp(), resume_->padBassGuard ? resume_->padBassGuard : doc_->padBassGuard(), {}), doc_->comp());
    auto& project = compiled.project;
    if (!project) return refuse(compiled.refusal(tr("Not resumed: %1"), tr("Not resumed: %1.")));
    const ResumeRecord rec = *resume_;
    KeepsRun before(*this);
    params_ = rec.params;
    origin_ = QStringLiteral("plan");
    planText_ = q(rec.plan);
    planGuard_ = gen::padBassGuardOf(project->score).on;
    durableSession_ = ws::SessionId::parse(rec.session).value();
    runId_ = rec.run;
    overrideProvider_ = params_.useProvider ? std::move(provider) : nullptr;
    overrideProfile_ = profile;
    resuming_ = true;
    const bool started = before.started = start(std::move(*project), std::nullopt, compiled.swaps);
    resuming_ = false;
    decided_.clear();
    overrideProvider_.reset();
    if (started) {
        setStatus(tr("Resuming run %1 from its saved records (%2)...").arg(q(rec.run), providerModeText()) + (roleNotice_.isEmpty() ? QString() : QLatin1Char(' ') + roleNotice_));
        emit updated();
    }
    return started;
}

// ======================================================================= panel

ComposerSessionPanel::ComposerSessionPanel(StudioDocument* doc, QWidget* parent)
    : QWidget(parent), svc_(new ComposerSessionService(doc, this)), ownsService_(true) {
    build();
}

ComposerSessionPanel::ComposerSessionPanel(ComposerSessionService* service, QWidget* parent) : QWidget(parent), svc_(service) { build(); }

ComposerSessionPanel::~ComposerSessionPanel() {
    if (ownsService_) {  // a panel-owned service stops its run before the widgets go away
        if (svc_->coordinator()) svc_->cancel();
        svc_->waitForRun();
    }
}

void ComposerSessionPanel::build() {
    setObjectName("composerSessionPanel");
    setAccessibleName(tr("Composer session"));
    auto* root = new QVBoxLayout(this);

    auto* briefBox = new QGroupBox(tr("Brief"), this);
    briefBox->setAccessibleName(tr("Session brief"));
    auto* form = new QFormLayout(briefBox);
    genre_ = new QComboBox(briefBox);
    genre_->setObjectName("sessionGenre");
    genre_->setAccessibleDescription(tr("Genre the roles compose in when the session starts from the brief."));  // MG-608
    genre_->setAccessibleName(tr("Genre"));
    genre_->addItem(tr("(lead composer chooses)"), QString());
    for (const auto& p : gen::genrePresets()) genre_->addItem(q(p.id), q(p.id));
    duration_ = new QSpinBox(briefBox);
    duration_->setObjectName("sessionDuration");
    duration_->setAccessibleDescription(tr("Target length of the song in seconds."));  // MG-608
    duration_->setAccessibleName(tr("Duration in seconds"));
    duration_->setRange(10, 1200);
    duration_->setValue(60);
    seed_ = new QSpinBox(briefBox);
    seed_->setObjectName("sessionSeed");
    seed_->setAccessibleDescription(tr("The same seed gives the same offline result."));  // MG-608
    seed_->setAccessibleName(tr("Seed"));
    seed_->setRange(1, 1000000);
    seed_->setValue(1);
    form->addRow(tr("Genre"), genre_);
    form->addRow(tr("Duration (s)"), duration_);
    form->addRow(tr("Seed"), seed_);
    root->addWidget(briefBox);

    auto* budgetBox = new QGroupBox(tr("Budgets and provider"), this);
    budgetBox->setAccessibleName(tr("Session budgets and provider"));
    auto* bform = new QFormLayout(budgetBox);
    steps_ = new QSpinBox(budgetBox);
    steps_->setObjectName("sessionMaxSteps");
    steps_->setAccessibleDescription(tr("The session stops after this many role steps."));  // MG-608
    steps_->setAccessibleName(tr("Maximum role steps"));
    steps_->setRange(1, orch::kMaxSessionSteps);
    steps_->setValue(16);
    calls_ = new QSpinBox(budgetBox);
    calls_->setObjectName("sessionProviderCalls");
    calls_->setAccessibleDescription(tr("Upper limit of requests to the connected model in this session; tool loops count every call."));  // MG-608
    calls_->setAccessibleName(tr("Maximum provider calls per session"));
    calls_->setRange(0, 32);
    calls_->setValue(4);
    useProvider_ = new QCheckBox(tr("Use the selected provider (asks for consent; offline otherwise)"), budgetBox);
    useProvider_->setObjectName("sessionUseProvider");
    useProvider_->setAccessibleDescription(tr("Lets the roles ask the connected model; without it the roles compose offline."));  // MG-608
    useProvider_->setAccessibleName(tr("Use the selected provider"));
    useProvider_->setChecked(false);  // offline by default
    bform->addRow(tr("Role steps"), steps_);
    bform->addRow(tr("Provider calls"), calls_);
    bform->addRow(useProvider_);
    goesTo_ = new QLabel(budgetBox);
    goesTo_->setObjectName("sessionGoesTo");
    goesTo_->setAccessibleName(tr("The AI that the roles ask"));
    goesTo_->setTextFormat(Qt::PlainText);
    goesTo_->setWordWrap(true);
    bform->addRow(goesTo_);
    connect(useProvider_, &QCheckBox::toggled, this, [this] { nameAi(true); });
    // MG-611: tools on by default; only used with a provider that reports tool use.
    useTools_ = new QCheckBox(tr("Let the AI use musical tools (%1)").arg(ComposerSessionService::toolCostNote()), budgetBox);
    useTools_->setObjectName("sessionUseTools");
    useTools_->setAccessibleName(tr("Let the AI use musical tools"));
    useTools_->setToolTip(tr("Roles read the song, draft with generation tools, check their draft and stage changes for your approval."));
    useTools_->setChecked(true);
    bform->addRow(useTools_);
    // MG-1593: provider turns per role while tools are on; tools off makes one turn per role.
    toolTurns_ = new QSpinBox(budgetBox);
    toolTurns_->setObjectName("sessionToolTurns");
    toolTurns_->setRange(orch::kMinRoleToolTurns, orch::kMaxRoleToolTurns);
    toolTurns_->setValue(orch::kDefaultRoleToolTurns);
    toolTurns_->setAccessibleName(tr("Tool turns per role"));
    toolTurns_->setToolTip(tr("How many provider turns each role may take with its musical tools (2 to 8)."));
    bform->addRow(tr("Tool turns per role"), toolTurns_);
    connect(useTools_, &QCheckBox::toggled, toolTurns_, &QWidget::setEnabled);
    root->addWidget(budgetBox);

    root->addWidget(new PrivateLine([doc = svc_->document()] { return doc->presentPrivateMarks(); }, this));  // MG-4341
    auto* buttons = new QHBoxLayout();
    auto button = [&](const QString& text, const QString& name, const QString& accessible) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(name);
        b->setAccessibleName(accessible);
        buttons->addWidget(b);
        return b;
    };
    startBrief_ = button(tr("Start from brief"), "sessionStartBrief", tr("Start a composer session from the brief"));
    startPlan_ = button(tr("Start from MGL plan"), "sessionStartPlan", tr("Start a composer session on the current MGL plan"));
    cancel_ = button(tr("Cancel"), "sessionCancel", tr("Cancel the composer session"));
    approve_ = button(tr("Approve"), "sessionApprove", tr("Approve the selected change"));
    reject_ = button(tr("Reject"), "sessionReject", tr("Reject the selected change"));
    resume_ = button(tr("Resume interrupted run"), "sessionResumeRun", tr("Resume the interrupted AI run"));  // MG-611 follow-up
    resume_->setAccessibleDescription(tr("Continues the interrupted AI run from its saved records; answers that the song holds are not asked for again without asking you."));
    resume_->setToolTip(resume_->accessibleDescription());
    root->addLayout(buttons);

    plan_ = new QLabel(tr("No session"), this);
    plan_->setObjectName("sessionPlan");
    plan_->setAccessibleName(tr("Session plan and role order"));
    plan_->setWordWrap(true);
    root->addWidget(plan_);
    proposals_ = makeTable(this, {tr("Id"), tr("Role"), tr("Stage"), tr("Decision"), tr("Status"), tr("Pending"), tr("Bars and tracks"), tr("Summary")},
                           "sessionProposals", tr("Proposed changes"));
    root->addWidget(proposals_, 2);
    findings_ = makeTable(this, {tr("Id"), tr("Role"), tr("Code"), tr("Severity"), tr("Bars"), tr("Tracks"), tr("Finding")}, "sessionFindings",
                          tr("Role findings"));
    root->addWidget(findings_, 2);
    proposals_->setAccessibleDescription(tr("Changes the roles staged; select one and approve or reject it. Nothing is applied without you."));  // MG-608
    findings_->setAccessibleDescription(tr("What the roles found in the song, with the bars and tracks concerned."));  // MG-608
    budget_ = new QLabel(this);
    budget_->setObjectName("sessionBudget");
    budget_->setAccessibleName(tr("Budget usage"));
    root->addWidget(budget_);
    log_ = new QPlainTextEdit(this);
    log_->setObjectName("sessionLog");
    log_->setAccessibleName(tr("Session run log"));
    log_->setReadOnly(true);
    root->addWidget(log_, 1);
    answer_ = new AiAnswerBox(this);  // MG-5292: an answer that the song could not store
    root->addWidget(answer_);
    showUnstoredAnswer(answer_, svc_);
    connect(svc_, &ComposerSessionService::unstoredAnswerChanged, this, [this] { refreshViews(); });
    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName("sessionStatus");
    statusLabel_->setAccessibleName(tr("Session status"));
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);
    startOffered_ = new QPushButton(this);  // MG-4045: under the message that names it
    startOffered_->setObjectName("sessionStartOfferedPlan");
    startOffered_->setAccessibleName(tr("Start from the plan of the open song"));
    startOffered_->setAccessibleDescription(tr("Starts a session over this plan with the settings of this page. Genre and duration of the brief are not used."));
    startOffered_->setToolTip(startOffered_->accessibleDescription());
    startOffered_->hide();
    root->addWidget(startOffered_);
    connect(startOffered_, &QPushButton::clicked, this, [this] { startOfferedPlan(); });

    if (!svc_->hasReplacePrompter())  // MG-330: the person confirms before a saved session with open changes is replaced
        svc_->setReplacePrompter([this](int open) {
            return QMessageBox::question(this, tr("Start a new composer session"),
                                         tr("The saved session still has %n change(s) awaiting your decision. Their candidates stay saved "
                                            "in the song workspace. Start a new session anyway?",
                                            "", open), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;  // MG-4864
        });
    connect(svc_, &ComposerSessionService::updated, this, [this] {
        refreshViews();
        emit sessionUpdated();
    });
    connect(startBrief_, &QPushButton::clicked, this, [this] { startFromBrief(); });
    connect(startPlan_, &QPushButton::clicked, this, [this] { startFromPlan(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(approve_, &QPushButton::clicked, this, [this] { approveRow(proposals_->currentRow()); });
    connect(reject_, &QPushButton::clicked, this, [this] { rejectRow(proposals_->currentRow()); });
    connect(resume_, &QPushButton::clicked, this, [this] { resumeRun(); });
    if (!svc_->hasModelChangePrompter())  // MG-4765
        svc_->setModelChangePrompter([](const QString& startedWith, const QString& now) {
            QMessageBox box(QMessageBox::Warning, tr("Resume interrupted run"),
                            (startedWith.isEmpty()
                                 ? tr("The record of this run doesn't say which model it started with. Now %1 is chosen.\n\n"
                                      "If you go on, the rest of the run is asked of %1. Answers that the song already holds are kept. If %1 can't "
                                      "use some of them, you are asked before anything is sent. This Resume has sent nothing yet.").arg(now)
                                 : tr("This run last went on with %1. Now %2 is chosen.\n\n"
                                      "If you go on, the rest of the run is asked of %2. Answers that the song already holds are kept. If %2 can't "
                                      "use some of them, you are asked before anything is sent. The run's record names both models. To go on with "
                                      "%1, choose it in the Models panel and resume again. This Resume has sent nothing yet.").arg(startedWith, now)),
                            QMessageBox::NoButton, QApplication::activeWindow());
            box.setTextFormat(Qt::PlainText);
            auto* go = box.addButton(tr("Go on with the chosen model"), QMessageBox::AcceptRole);
            auto* cancel = box.addButton(QMessageBox::Cancel);
            box.setDefaultButton(cancel);
            box.setEscapeButton(cancel);
            box.exec();
            return box.clickedButton() == go;
        });
    if (!svc_->hasAskAgainPrompter())  // MG-4765
        svc_->setAskAgainPrompter([](const QStringList& answered, const QStringList& withoutAnswer, bool mayCharge, std::optional<int> callsLeft) {
            QStringList said;
            if (!answered.isEmpty())
                said << tr("%n role(s) that already answered would be asked again: %1.", nullptr, int(answered.size())).arg(answered.join(QStringLiteral(", ")));
            if (!withoutAnswer.isEmpty())
                said << tr("%n role(s) were asked and the song holds no answer; they would be asked again: %1. The earlier request may have been charged.",
                           nullptr, int(withoutAnswer.size())).arg(withoutAnswer.join(QStringLiteral(", ")));
            if (callsLeft) said << tr("This run may send only %n more request(s), so it stops before all of them are asked.", nullptr, *callsLeft);
            said << (mayCharge ? tr("That can cost money again.") : tr("The model that is chosen now does not charge."));
            QMessageBox box(QMessageBox::Warning, tr("Resume interrupted run"),
                            said.join(QLatin1Char(' ')) + QStringLiteral("\n\n") +
                                tr("Their requests are not as they were: the tools, the output limit or what the model can do has changed. To use the "
                                   "stored answers, cancel, set these as they were and resume again."),
                            QMessageBox::NoButton, QApplication::activeWindow());
            box.setTextFormat(Qt::PlainText);
            auto* go = box.addButton(mayCharge ? tr("Ask again (may charge again)") : tr("Ask again"), QMessageBox::AcceptRole);
            auto* cancel = box.addButton(QMessageBox::Cancel);
            box.setDefaultButton(cancel);
            box.setEscapeButton(cancel);
            box.exec();
            return box.clickedButton() == go;
        });
    if (!svc_->hasPayAgainPrompter())
        svc_->setPayAgainPrompter([](const QStringList& roles) {
            QMessageBox box(QMessageBox::Warning, tr("Resume interrupted run"),
                            tr("This run was started by an older version of the studio, which did not keep every answer. The song holds no answer "
                               "of at least: %1.\n\nIf one of them had answered already, its request is sent again and may be paid for again. Answers that the "
                               "song holds are not asked for again.")
                                .arg(roles.join(QStringLiteral(", "))),
                            QMessageBox::NoButton, QApplication::activeWindow());
            auto* go = box.addButton(tr("Resume (may charge again)"), QMessageBox::AcceptRole);
            auto* cancel = box.addButton(QMessageBox::Cancel);
            box.setDefaultButton(cancel);
            box.setEscapeButton(cancel);
            box.exec();
            return box.clickedButton() == go;
        });
    if (!svc_->hasLoopDecisionPrompter()) {  // MG-611 follow-up: the person decides each lost-answer turn
        svc_->setLoopDecisionPrompter([](const ComposerSessionService::LoopDecision& d) {
            QMessageBox box(QMessageBox::Warning, tr("Answer not in the song"),
                            (d.noAnswer ? tr("Turn %1 of %2 was sent, but no answer came. It may already have been charged.\n\n")
                                        : tr("Turn %1 of %2 was sent, but its answer was not saved. It may already have been charged. A change made from it may already be waiting in the list of changes.\n\n"))
                                    .arg(d.turn)
                                    .arg(d.role.isEmpty() ? tr("a role") : d.role) +
                            (d.noCallsLeft ? tr("This run has no calls left, so the turn can't be sent again. ")
                                           : tr("If the run still needs that answer, Retry sends the turn again (it may be charged again and the new answer can differ). ")) +
                            tr("Abandon stops this role's loop; nothing more is sent for it."),
                            QMessageBox::NoButton, QApplication::activeWindow());
            auto* retry = d.noCallsLeft ? nullptr : box.addButton(tr("Retry (may charge again)"), QMessageBox::AcceptRole);
            auto* abandon = box.addButton(tr("Abandon"), QMessageBox::DestructiveRole);
            auto* cancel = box.addButton(QMessageBox::Cancel);  // MG-4765: Enter never pays, and Escape decides nothing
            box.setDefaultButton(cancel);
            box.setEscapeButton(cancel);
            box.exec();
            if (retry && box.clickedButton() == retry) return ComposerSessionService::LoopChoice::Retry;
            if (box.clickedButton() == abandon) return ComposerSessionService::LoopChoice::Abandon;
            return ComposerSessionService::LoopChoice::Cancel;
        });
    }
    refreshViews();
}

ComposerSessionService::StartParams ComposerSessionPanel::params() const {
    ComposerSessionService::StartParams p;
    p.genre = genre_->currentData().toString();
    p.durationSeconds = duration_->value();
    p.seed = seed_->value();
    p.maxSteps = steps_->value();
    p.providerCalls = calls_->value();
    p.useProvider = useProvider_->isChecked();
    p.useTools = useTools_->isChecked();
    p.toolTurns = p.useTools ? toolTurns_->value() : orch::kDefaultRoleToolTurns;  // MG-1593
    return p;
}

bool ComposerSessionPanel::startFromBrief() { return startNamed([this] { return svc_->startFromBrief(params()); }); }
bool ComposerSessionPanel::startOfferedPlan() { return startNamed([this] { return svc_->startOfferedPlan(params()); }); }
bool ComposerSessionPanel::startFromPlan() { return startNamed([this] { return svc_->startFromPlan(params()); }); }

// MG-4765 compares the model with the run's and asks; the line names the AI before the press.
bool ComposerSessionPanel::resumeRun() {
    const bool resumed = svc_->resumeRun();
    nameAi(true);
    return resumed;
}

// MG-4844: the AI is named when its use is chosen and after each press, so that the person sees a change at a refused press.
void ComposerSessionPanel::nameAi(bool again) {
    const bool chosen = useProvider_->isChecked(), resume = !chosen && svc_->resumableAsksAi();
    if (!chosen && !resume) named_.reset();
    else if (again || resume || !named_) named_ = svc_->namedAi();
    goesTo_->setText(!named_ ? QString() : resume ? tr("Resume interrupted run: %1").arg(named_->text()) : named_->text());
    goesTo_->setVisible(named_.has_value());
}

bool ComposerSessionPanel::startNamed(const std::function<bool()>& start) {
    svc_->setShownAi(useProvider_->isChecked() ? named_ : std::nullopt);
    const bool started = start();
    const auto before = svc_->shownAi();
    svc_->setShownAi(std::nullopt);
    nameAi(true);
    if (!started && before && named_ && named_->key == before->key) {  // MG-5429: the next press asks about another account, unless it got a Yes
        named_->account = before->account;
        goesTo_->setText(named_->text());
    }
    return started;
}

void ComposerSessionPanel::refreshViews() {
    const bool running = svc_->isRunning();
    const auto* c = svc_->coordinator();
    const auto rows = svc_->proposalRows();
    startBrief_->setEnabled(!running);
    startPlan_->setEnabled(!running);
    cancel_->setEnabled(running || (c && c->status() == orch::SessionStatus::AwaitingApproval));
    const bool any = !rows.empty();
    approve_->setEnabled(!running && any);
    reject_->setEnabled(!running && any);
    const auto resumable = svc_->resumeInfo();
    // MG-4749, MG-4765: it also says which lock changed, or which run's plan waits
    resume_->setEnabled(!running && (resumable.available || !resumable.lockChange.isEmpty() || svc_->resumeWaitsForPlan()));
    const QString engines = svc_->engineNotice();  // MG-4278: the status changes with every step, this stays
    statusLabel_->setText(engines.isEmpty() ? svc_->statusText() : svc_->statusText() + QLatin1Char(' ') + engines);
    const QString offered = svc_->offeredPlan();
    if (!offered.isEmpty()) {
        const QString text = tr("Start from the plan \"%1\"").arg(offered);
        startOffered_->setText(QString(text).replace(QLatin1Char('&'), QStringLiteral("&&")));
        startOffered_->setAccessibleName(text);
    }
    startOffered_->setVisible(!offered.isEmpty());
    if (!running) nameAi(false);
    proposals_->setRowCount(static_cast<int>(rows.size()));
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const auto& r = rows[static_cast<std::size_t>(i)];
        const QStringList cells = {r.id, r.role, r.stage, r.decision, r.status, r.pending, r.footprint, r.summary};
        for (int k = 0; k < cells.size(); ++k) proposals_->setItem(i, k, new QTableWidgetItem(cells[k]));
    }
    // The run's thread owns the coordinator until it ends: its plan status, findings, log and budgets are shown then
    // (reading them now would race with that thread).
    if (running) return;
    if (!c) {
        findings_->setRowCount(0);
        if (const auto& rec = svc_->restoredRecord()) {  // MG-330: a session restored from the song workspace
            QStringList tasks;
            for (const auto& t : rec->tasks) {  // MG-3013: a stored reason is shown in words; a record without one as before
                QString shown = q(t.status);
                if (!t.reason.empty()) {
                    const QString words = q(orch::roleCompletionReasonText(t.reason));
                    shown = words.startsWith(shown + QLatin1Char(':')) ? words : shown + QStringLiteral(", ") + words;
                }
                tasks << q(t.role) + QStringLiteral(" (") + shown + QLatin1Char(')');
            }
            plan_->setText(tr("Saved session | status %1 | tasks: %2 | provider: offline (nothing is sent on reopen)")
                               .arg(q(rec->status), tasks.isEmpty() ? tr("none") : tasks.join(QStringLiteral(" > "))));
            log_->setPlainText(tr("Restored from the song workspace. The run log of the previous session is not kept; its outcomes are."));
            budget_->setText(tr("Saved session budgets: steps %1, provider calls %2").arg(rec->maxSteps).arg(rec->providerCalls));
        } else {
            log_->clear();
            budget_->setText(tr("No session (offline by default)"));
        }
        return;
    }
    QStringList roles;
    for (const auto& r : c->roleOrder()) roles << q(r);
    plan_->setText(tr("Plan: %1 | status %2 | provider: %3").arg(roles.join(QStringLiteral(" > ")), q(orch::sessionStatusName(c->status())), svc_->providerModeText()) +
                   (svc_->roleNotice().isEmpty() ? QString() : QStringLiteral(" | ") + svc_->roleNotice()));
    findings_->setRowCount(static_cast<int>(c->findings().size()));
    for (int i = 0; i < static_cast<int>(c->findings().size()); ++i) {
        const auto& f = c->findings()[static_cast<std::size_t>(i)];
        QStringList tracks;
        for (const auto& t : f.tracks) tracks << q(t);
        const QString bars = f.bars > 1 ? QStringLiteral("%1-%2").arg(f.bar).arg(f.bar + f.bars - 1) : QString::number(f.bar);
        const QStringList cells = {q(f.id), q(f.role), q(f.code), q(f.severity), bars, tracks.join(QStringLiteral(", ")), q(f.text)};
        for (int k = 0; k < cells.size(); ++k) findings_->setItem(i, k, new QTableWidgetItem(cells[k]));
    }
    QStringList lines;
    for (const auto& e : c->log().entries()) lines << QStringLiteral("%1 [%2/%3] %4: %5").arg(e.seq).arg(q(e.role), q(e.stage), q(e.event), q(e.message));
    log_->setPlainText(lines.join('\n'));
    const auto& u = c->usage();
    const auto& b = c->config().budget;
    budget_->setText(tr("Steps %1/%2 | provider calls %3/%4 | output tokens %5/%6%7 | proposals %8/%9")
                         .arg(u.steps)
                         .arg(b.maxSteps)
                         .arg(u.providerCalls)
                         .arg(b.providerCallsPerSession)
                         .arg(u.outputTokens)
                         .arg(b.outputTokensPerSession)
                         .arg(u.tokensReported ? QString() : tr(" (not reported)"))
                         .arg(u.proposals)
                         .arg(b.proposalsPerSession));
}

}  // namespace mg::gui
