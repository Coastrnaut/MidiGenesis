// AI song creation flow (MG-592). See ai_song_flow.h.
#include "ai_song_flow.h"

#include <algorithm>
#include <exception>
#include <utility>

#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/ai/grammar_decoding.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScopeGuard>
#include <QShowEvent>
#include <QSpinBox>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrent>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/response_isolation.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/section_changes.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "network_mode_link.h"
#include "midigenesis/workspace/name_list.h"
#include "midigenesis/workspace/private_present.h"
#include "refused_plan_dialog.h"
#include "wait_notice.h"
#include "window_thread.h"

namespace mg::gui {

namespace {
constexpr const char* kNotAskedAgain = "plan.cancelled";  // MG-4749

QString qs(const std::string& s) { return QString::fromStdString(s); }
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), static_cast<int>(s.size())); }

QString sourceText(const orch::PlanProvenance& p) {
    if (p.source == orch::kPlanSourceOffline)
        return AiSongFlow::tr("the built-in offline planner (fallback: %1)").arg(qs(p.fallbackReason));
    QString who = qs(p.provider);
    if (!p.model.empty()) who += QStringLiteral(" / ") + qs(p.model);
    if (p.mock) who += AiSongFlow::tr(" (mock provider, protocol test, not a real model)");
    if (p.personRepaired) who += AiSongFlow::tr(" (refused plan repaired by you)");  // MG-624
    return who;
}

QString waitingText(int seconds, const QString& who) {  // MG-4822
    return AiSongFlow::tr("Waiting %1 s before asking %2, which asked for this pause after too many requests. Nothing has been sent yet; Cancel "
                          "step now costs nothing.")
        .arg(seconds)
        .arg(who);
}
QString answerPlace() { return AiSongFlow::tr(" You can read, copy or save it above."); }  // MG-5292: goes when the box is empty
// MG-5293 (contracts/cut-answer.md, points 6 and 7): what the box says of an answer that is no usable plan (U6 to U9), and where the
// message points to it (U2, U3, U4b).
QString leftWordsNote(const orch::LlmPlanOutcome& out, const ai::StructuredResponse& reply) {
    QStringList notes;
    if (out.keptPart == orch::kKeptEarlierPlan) notes << AiSongFlow::tr("This is what came of the second answer.");
    if (out.keptPart == orch::kKeptBeginning) notes << AiSongFlow::tr("The song keeps the beginning of this answer.");
    ai::UnusedAnswer answer = ai::unusedAnswerOf(reply);
    answer.refusedByCheck = answer.refusedByCheck || out.partRefused;
    return (notes + AiAnswerBox::checkNotes(answer)).join(QLatin1Char(' '));
}
QString leftWordsPlace(const orch::LlmPlanOutcome& out) {
    if (out.keptPart == orch::kKeptEarlierPlan) return AiSongFlow::tr(" What came of the second answer is above.");
    if (out.keptPart == orch::kKeptBeginning) return AiSongFlow::tr(" You can read, copy or save all of it above.");
    return answerPlace();
}
QString cancelledWaitText(const QString& who) {
    return AiSongFlow::tr("Cancelled while waiting: the plan request to %1 was not sent and costs nothing. You can ask again; Continue offline uses "
                          "the built-in planner.")
        .arg(who);
}
}  // namespace

AiSongFlow::AiSongFlow(StudioDocument* doc, ComposerSessionService* composer, QObject* parent) : QObject(parent), doc_(doc), composer_(composer) {
    watcher_ = new QFutureWatcher<ai::StructuredResponse>(this);
    connect(watcher_, &QFutureWatcher<ai::StructuredResponse>::finished, this, &AiSongFlow::onReply);
    waitNotice_ = std::make_unique<WaitNotice>([this] { return status_; }, [this](const QString& s) { setStatus(s); }, [this](int seconds) {
        return waitingText(seconds, ask_ ? qs(ask_->who.provider) : tr("the provider"));
    });
    pause_ = new QTimer(this);
    pause_->setInterval(100);
    connect(pause_, &QTimer::timeout, this, &AiSongFlow::lookAtThePause);
    const auto otherSong = [this] { dropHeld(tr("Not asked: another song was opened while the plan request waited. Nothing was sent.")); };
    if (doc_) {
        connect(doc_, &StudioDocument::workspaceAttached, this, otherSong);
        connect(doc_, &StudioDocument::songLoaded, this, otherSong);
        connect(doc_, &StudioDocument::projectOpened, this, otherSong);
    }
    if (composer_) {
        connect(composer_, &ComposerSessionService::updated, this, &AiSongFlow::composerUpdated);
        connect(composer_, &ComposerSessionService::unstoredAnswerChanged, this, [this] {  // MG-5292: the status holds the session's words
            const QString place = ComposerSessionService::unstoredAnswerPlace();
            if (!composer_->unstoredAnswer() && status_.contains(place)) setStatus(QString(status_).remove(place));
        });
    }
    status_ = tr("Step 1 of 5: describe the song in the Brief tab, then choose Ask AI for a plan.");
}

AiSongFlow::~AiSongFlow() {
    *closing_ = true;
    if (watcher_->isRunning()) {
        if (inFlight_) inFlight_->cancel();
        watcher_->waitForFinished();
    }
}

// Keep the request reserved through queued completion and any recorded repair.
bool AiSongFlow::isBusy() const { return ask_.has_value() || held_.has_value() || (composer_ && composer_->isRunning() && generating_); }

void AiSongFlow::waitForIdle() {
    for (int i = 0; i < 1000; ++i) {
        while (watcher_->isRunning()) {  // a request asks this thread for the locks before it leaves
            QCoreApplication::processEvents();
            QThread::msleep(1);
        }
        QCoreApplication::processEvents();
        if (composer_ && composer_->isRunning()) {
            composer_->waitForRun();
            QCoreApplication::processEvents();
        }
        if (!ask_ && !held_ && !(composer_ && composer_->isRunning())) return;
    }
}

ws::WorkspaceService* AiSongFlow::song() const { return doc_ ? doc_->workspaceService() : nullptr; }

std::string AiSongFlow::branch() const {
    const QString b = doc_ ? doc_->activeBranch() : QString();
    return b.isEmpty() ? std::string("main") : b.toStdString();
}

void AiSongFlow::setStep(composer::AiFlowStep s) {
    step_ = s;
    emit stepChanged(s);
}

void AiSongFlow::setStatus(const QString& s) {
    status_ = s;
    emit statusChanged(s);
}

void AiSongFlow::announceFallback(const QString& reason) {
    fallbackReason_ = reason.isEmpty() ? tr("no AI connection") : reason;
    fallbackShown_ = false;
    setStep(composer::AiFlowStep::Plan);
    setStatus(tr("AI planning is not available: %1. You can continue offline with the built-in planner, or fix the "
                 "connection and ask again. Nothing is sent automatically.")
                  .arg(fallbackReason_));
    emit fallbackRequired(fallbackReason_);
}

bool AiSongFlow::begin() {
    ws::WorkspaceService* svc = song();
    if (!svc) {
        setStep(composer::AiFlowStep::Brief);
        setStatus(tr("Open or create a song first (File > New song...); the flow saves every step in the song."));
        return false;
    }
    if (isBusy()) {
        emit stepChanged(step_);
        return true;
    }
    planner_.reset();
    (void)planner(*svc);
    (void)noteRun();  // MG-4871: a run that the song could not note before
    auto snap = composer::flowSnapshot(*svc, branch());
    if (!snap.ok()) {
        setStatus(tr("The saved flow could not be read: %1").arg(qs(snap.error().message)));
        return false;
    }
    const auto& s = snap.value();
    proposal_.reset();
    named_.reset();
    const QString before = std::exchange(attempt_, {});
    acceptPlanValue_.clear();  // MG-1280: a choice is not remembered across a reopen
    refused_ = s.latest && orch::planTextCanBeRepaired(*s.latest);
    if (s.latest && s.step != composer::AiFlowStep::Plan && (s.latest->status == orch::LlmPlanStatus::Proposed || s.latest->status == orch::LlmPlanStatus::OfflineFallback) &&
        s.latest->draft) {
        orch::LlmPlanOutcome o;
        o.status = s.latest->status;
        o.attempt = s.latest->attempt;
        o.draft = *s.latest->draft;
        o.mgl = s.latest->mgl;
        o.provenance = s.latest->provenance;
        o.divergences = s.latest->divergences;  // MG-1280: the conflicts are offered again (choices off)
        o.flags = s.latest->flags;              // MG-1982: the panel offers a new plan for a plan without notes
        proposal_ = o;
        attempt_ = qs(o.attempt);
    }
    if (attempt_ != before) chosenRoles_.reset();  // MG-3985: the roles were chosen for another plan
    composer::AiFlowStep step = s.step;
    if (step == composer::AiFlowStep::Generate && composer_ && composer_->hasSession() && !composer_->isRunning())
        step = composer::AiFlowStep::Approve;
    if (step == composer::AiFlowStep::Review && !proposal_) step = composer::AiFlowStep::Plan;  // MG-4416: nothing to review
    setStep(step);
    emit planValueChoicesChanged();
    switch (step) {
        case composer::AiFlowStep::Brief:
            setStatus(tr("Step 1 of 5: describe the song in the Brief tab, then choose Ask AI for a plan."));
            break;
        case composer::AiFlowStep::Plan:
            setStatus(s.note.empty() ? tr("Step 2 of 5: the brief is saved. Choose Ask AI for a plan.") : qs(s.note));
            break;
        case composer::AiFlowStep::Review:
            setStatus(tr("Step 3 of 5: review the stored plan from %1 in Plan card and Plan editor, then choose Approve plan and generate.")
                          .arg(sourceText(proposal_->provenance)) +
                      (s.note.empty() ? QString() : QLatin1Char(' ') + qs(s.note)));
            emit planReady(proposal_->draft, qs(proposal_->mgl), sourceText(proposal_->provenance));
            break;
        case composer::AiFlowStep::Generate:
            // MG-4749: Resume is named only when it is offered (a cancelled run isn't).
            setStatus(composer_ && composer_->resumeInfo().available
                          ? tr("Step 4 of 5: the plan is approved and its session started. If the generation was interrupted, "
                               "choose Resume interrupted run in the composer Session tab (answered turns are not sent again).")
                          : tr("Step 4 of 5: the plan is approved and its session started."));
            refreshAdoptedPlan(true);
            if (startable_ && unclear_)  // MG-4871 (owner wording, draft)
                setStatus(tr("Step 4 of 5: the plan is approved. The song does not say whether its generation has already run. Look first "
                             "whether the Session tab or the song already holds its changes. Start generation makes new ones; nothing is sent "
                             "until then."));
            else if (startable_)  // MG-4871 (owner wording, draft)
                setStatus(tr("Step 4 of 5: the plan is approved, but its generation has not started. Choose Start generation; "
                             "nothing is sent until then."));
            else if (ran_ && !(composer_ && composer_->resumeInfo().available))
                setStatus(tr("Step 4 of 5: %1").arg(ranAlreadyText()));
            else if (!unreadCode_.empty())
                setStatus(tr("Step 4 of 5: the plan is approved.") + QLatin1Char(' ') + notOfferedText());
            if (rolesUnknown())  // MG-3985 (owner wording, draft)
                setStatus(status_ + QLatin1Char(' ') + tr("The approval does not say which roles were chosen: check them below first."));
            return true;
        case composer::AiFlowStep::Approve:
            setStatus(tr("Step 5 of 5: approve or reject each generated change in the Session tab."));
            break;
    }
    refreshAdoptedPlan(true);  // MG-3775: the adopted plan and its sections, also after a reopen
    return true;
}

LockInTheWay AiSongFlow::lockInTheWayOf(const orch::PlanDraft& base) const {
    if (!composer_ || !mgl::compositionHasLocks(doc_->comp())) return {};
    return composer_->lockObstacleOf(qs(composer::standInPlanText(base)));
}

void AiSongFlow::sayNotAsked(const LockInTheWay& lock) {
    fallbackReason_.clear();  // the built-in plan is no way round the lock
    fallbackShown_ = false;
    if (!lock.readable) {  // MG-4362
        setStatus(tr("Not asked: the song's region locks can't be read, so nobody can tell what is protected. Nothing was sent. Remove those "
                     "locks in the Region locks panel, or go back to a version whose locks can be read, then ask again."));
        return;
    }
    setStatus(tr("Not asked: a plan from this brief cannot keep what is locked in this song: %1. Nothing was sent. Unlock it and "
                 "ask again, or make the new song in a song folder of its own.")
                  .arg(lock.why));
}

std::optional<AiSongFlow::Connection> AiSongFlow::clearedToSend(
    const QString& button, const std::function<std::optional<PlanQuestion>(ws::WorkspaceService&)>& question, QString* namesNote) {
    if (isBusy()) {
        setStatus(tr("The flow is busy; wait for the current step or cancel it."));
        return std::nullopt;
    }
    ws::WorkspaceService* svc = song();
    if (!svc) {
        setStatus(tr("Open or create a song first (File > New song...); the flow saves every step in the song."));
        return std::nullopt;
    }
    if (const auto no = ai::privateRefusal(svc->presentPrivateMarks().marks)) {  // MG-4338: before consent and any record
        setStatus(qs(no->message));
        return std::nullopt;
    }
    // MG-4783: the generation would be refused for it, so no plan is asked for and paid first.
    if (const QString no = composer_ ? composer_->unreadableRecords(false) : QString(); !no.isEmpty()) {
        setStatus(no);
        return std::nullopt;
    }
    // MG-4707 FR-009, ruling 489: said before the brief is saved, because a read-only song refuses that save with a store's error.
    // A song with damaged records is read-only too; then the damage is the reason to name (MG-4783).
    if (doc_->workspaceReadOnly())
        if (const auto paused = doc_->paidWorkPause()) {
            const QString damaged = composer_ ? composer_->unreadableRecords(true) : QString();
            setStatus(damaged.isEmpty() ? *paused : damaged);
            return std::nullopt;
        }
    (void)planner(*svc);
    std::optional<PlanQuestion> q = question(*svc);
    if (!q) return std::nullopt;
    if (const auto no = ai::privateTextRefusal({q->words})) {
        setStatus(qs(no->message));
        return std::nullopt;
    }
    if (anotherPlanAi(button)) return std::nullopt;  // MG-4844: before anything is saved, recorded or sent
    if (unstoredAnswer_ && answerDropCheck_ && !answerDropCheck_()) {  // MG-5292: after the refusals, before anything is saved, recorded or sent
        setStatus(tr("Nothing was sent. The earlier reply is kept above."));
        return std::nullopt;
    }
    if (q->save && !q->save(*q)) return std::nullopt;  // the brief is saved before anything is asked
    // MG-4043: a lock that the session would refuse is told before anything is asked or paid. A plan that is in review stays.
    if (const LockInTheWay lock = lockInTheWayOf(q->base); !lock.isEmpty()) {
        sayNotAsked(lock);
        return std::nullopt;
    }
    base_ = std::move(q->base);
    briefHash_ = std::move(q->briefHash);
    Connection c = provider_ ? provider_() : Connection{nullptr, tr("no AI connection is set up"), {}};
    if (c.provider && anotherPlanAi(button)) return std::nullopt;  // MG-4844: the questions took time
    if (c.provider && composer_ && ai::mayCharge(*c.provider))
        if (const QString no = composer_->unreadableRecords(); !no.isEmpty()) {
            setStatus(no);
            return std::nullopt;
        }
    if (c.provider) {  // MG-4149: read anew for each question; a list that cannot be read stops it before it is recorded
        auto list = ws::readNameList(settingsFile_.toStdString());
        if (!list.ok()) {
            setStatus(tr("Nothing was asked: %1").arg(qs(list.error().message)));
            return std::nullopt;
        }
        if (namesNote && list.value().present)
            *namesNote = QLatin1Char(' ') + tr("%1 name(s) of your list are checked.").arg(qulonglong(list.value().names.size()));
        planner_->setArtistDenyList(std::move(list.value().names));
    }
    refused_ = false;
    if (!c.provider) {
        announceFallback(c.unavailable);
        return std::nullopt;
    }
    const ai::ProviderCapabilities caps = c.provider->capabilities();
    const ai::GrammarOption grammar{c.constrainToGrammar};
    if (const auto refusal = ai::grammarRefusal(caps, grammar)) {  // MG-1254: never sent without the grammar instead
        announceFallback(qs(*refusal));
        return std::nullopt;
    }
    orch::PlanPromptOptions options = planner_->promptOptions();
    options.grammarFormat = !grammar.enabled ? std::string() : caps.grammarFormat.empty() ? std::string(ai::kGrammarFormatEbnf) : caps.grammarFormat;
    planner_->setPromptOptions(options);
    return c;
}

QString AiSongFlow::layerLimits() const {
    if (!layerLimits_ || layers() == 0) return {};
    const orch::PlanPromptOptions options = planner_ ? planner_->promptOptions() : orch::PlanPromptOptions{};
    const composer::SongBrief b = brief_ ? brief_() : composer::SongBrief{};
    return layerLimits_(layers(), orch::llmPlanRequest(composer::planDraftFromBrief(b), {}, orch::kDefaultLlmPlanMaxTokens, {}, options));
}

bool AiSongFlow::askForPlan() {
    QString namesNote;
    const auto c = clearedToSend(
        step() == composer::AiFlowStep::Review ? tr("Ask for a new plan") : tr("Ask AI for a plan"),
        [this](ws::WorkspaceService& svc) -> std::optional<PlanQuestion> {
            composer::SongBrief b = brief_ ? brief_() : composer::SongBrief{};
            // MG-1982 T017: "Ask for a new plan" is offered for a plan in review also when the song was opened again, where the
            // Brief tab is empty. Then the new plan is asked for with the brief saved in the song before the plan shown.
            if (composer::briefIsEmpty(b) && step() == composer::AiFlowStep::Review)
                if (auto stored = composer::loadBriefDraft(svc, branch()); stored.ok() && stored.value()) b = *stored.value();
            PlanQuestion q;
            q.words = composer::canonicalBriefText(b);
            q.base = composer::planDraftFromBrief(b);
            q.save = [this, &svc, b](PlanQuestion& asked) {
                auto ticket = composer::saveForDispatchAndRecord(svc, branch(), b, "plan");  // MG-4806: no entry in History, no request
                if (!ticket.ok()) {
                    setStep(composer::AiFlowStep::Brief);
                    const bool full = ticket.error().code == "composer.history.full";  // MG-5256
                    setStatus((full ? tr("Nothing was asked. %1") : tr("Nothing was asked: %1")).arg(qs(ticket.error().message)));
                    return false;
                }
                asked.briefHash = ticket.value().hash;
                return true;
            };
            return q;
        },
        &namesNote);
    if (!c) return false;
    const orch::PlanProviderLabel who = orch::labelOf(*c->provider, c->model.toStdString());
    return afterThePause(c->provider, qs(who.provider), [this, c = *c, who, namesNote] {
        if (const auto paused = mg::qt::paidWorkPause()) {  // MG-4707 FR-002: before the request is recorded; nothing is sent
            setStatus(QString::fromStdString(*paused));
            return false;
        }
        auto ask = planner_->begin(*base_, briefHash_, who, c.maxTokens);
        if (!ask.ok()) {
            setStatus(ask.error().code == ws::kPartReadCode  // MG-5313 (owner wording, draft)
                          ? tr("Nothing was sent: part of the song's records can't be read (%1).").arg(qs(ask.error().code))
                          : tr("Nothing was sent: the request could not be recorded (%1).").arg(qs(ask.error().message)));
            return false;
        }
        fallbackReason_.clear();
        fallbackShown_ = false;
        ask_ = std::move(ask).take();
        dropUnstoredAnswer();  // MG-5292: the person has let it go, or saved it
        inFlight_ = c.provider;
        setStep(composer::AiFlowStep::Plan);
        setStatus(tr("Step 2 of 5: asking %1 for the plan (the request is recorded; it is not resent automatically)...")
                      .arg(qs(ask_->who.provider) + (ask_->who.mock ? tr(" (mock provider, not a real model)") : QString())) +
                  namesNote);
        sendAsync();
        return true;
    });
}

bool AiSongFlow::afterThePause(const std::shared_ptr<ai::ModelProvider>& provider, const QString& who, std::function<bool()> go) {
    if (provider->pauseBeforeNextMs() <= 0) return go();
    fallbackReason_.clear();
    fallbackShown_ = false;
    held_ = Held{provider, who, std::move(go), song(), branch()};
    setStep(composer::AiFlowStep::Plan);
    pause_->start();
    lookAtThePause();
    return true;
}

void AiSongFlow::lookAtThePause() {
    if (!held_) return;
    if (song() != held_->song || branch() != held_->branch)
        return dropHeld(tr("Not asked: another song or branch was opened while the plan request waited. Nothing was sent."));
    if (const std::int64_t ms = held_->provider->pauseBeforeNextMs(); ms > 0) {
        if (const QString s = waitingText(static_cast<int>((ms + 999) / 1000), held_->who); s != status_) setStatus(s);
        return;
    }
    // What the person marked private or locked during the wait holds too: nothing is recorded or sent before this look.
    if (const auto no = ai::privateRefusal(held_->song->presentPrivateMarks().marks)) return dropHeld(qs(no->message));
    if (const LockInTheWay lock = lockInTheWayOf(*base_); !lock.isEmpty()) {
        dropHeld(QString());
        sayNotAsked(lock);
        return;
    }
    pause_->stop();
    const Held now = std::move(*held_);
    held_.reset();
    now.go();
}

void AiSongFlow::dropHeld(const QString& why) {
    if (!held_) return;
    pause_->stop();
    held_.reset();
    if (!why.isEmpty()) setStatus(why);
}

void AiSongFlow::sendAsync() {
    std::shared_ptr<ai::ModelProvider> p = inFlight_;
    ai::StructuredRequest req = ask_->request;
    // MG-4740: the request may wait for its turn or for a rate limit; the locks are asked again when it is about to leave.
    // MG-5429: and the account, also when the key file's next one would take over from a refused one.
    const AccountInUse account = named_ ? named_->account : AccountInUse();
    req.keyCheck = account.keyCheck();
    req.lastCheck = [this, closing = closing_, base = *base_, account]() -> Status {
        if (Status st = account.still(); !st.ok()) return st;
        return inWindowThread<Status>(closing, [this, base]() -> Status {
            sendLock_ = lockInTheWayOf(base);
            if (!sendLock_.isEmpty()) return Status::fail(orch::kPlanLocked, sendLock_.why.toStdString());
            const auto paused = mg::qt::paidWorkPause();  // MG-4707 FR-002: a save that failed during the wait
            return paused ? Status::fail(mg::qt::kPersistencePausedCode, *paused) : okStatus();
        }, Status::fail(kNotAskedAgain, "the window was closed"));
    };
    cancelled_ = cancelledWait_ = false;
    watcher_->setFuture(QtConcurrent::run([p, req] { return p->send(req); }));
    waitNotice_->follow(waitOf(p));
}

orch::SongSessionPlanner& AiSongFlow::planner(ws::WorkspaceService& song) {
    if (!planner_) {
        planner_ = std::make_unique<orch::SongSessionPlanner>(song);
        planner_->setKeepUnusedText(true);  // MG-5293
    }
    return *planner_;
}

void AiSongFlow::setUnstoredAnswer(AiAnswerBox::Answer answer, const QString& note, const QString& place) {
    unstoredAnswer_ = std::move(answer);
    unstoredNote_ = note;
    unstoredPlace_ = place;
    emit unstoredAnswerChanged();
}

void AiSongFlow::dropUnstoredAnswer() {
    if (!unstoredAnswer_) return;
    unstoredAnswer_.reset();
    unstoredNote_.clear();
    const QString place = std::exchange(unstoredPlace_, {});
    emit unstoredAnswerChanged();
    if (!place.isEmpty() && status_.contains(place)) setStatus(QString(status_).remove(place));
}

// MG-5293 (contracts/cut-answer.md, U1 to U4b).
QString AiSongFlow::keptWords(const orch::LlmPlanOutcome& out) const {
    if (out.refusedMgl.empty()) {
        if (unstoredAnswer_) return tr("Its text isn't kept in the song.") + unstoredPlace_;
        return out.status == orch::LlmPlanStatus::Refused ? tr("The reply held no MGL text to keep; choose Show refused plan to type a plan yourself.") : QString();
    }
    if (out.keptPart == orch::kKeptBeginning) return tr("The beginning of its text (64 KiB) is kept in this song: choose Show refused plan.") + unstoredPlace_;
    if (out.keptPart == orch::kKeptEarlierPlan)
        return tr("The plan that came first is kept in this song: choose Show refused plan to read and repair it locally.") + unstoredPlace_;
    return tr("Its text is kept in this song: choose Show refused plan to read and repair it locally.");
}

std::optional<orch::PlanStep> AiSongFlow::takeReply(const ai::StructuredResponse& reply) {
    QString why;
    try {
        if (auto step = planner_->receive(*ask_, reply); step.ok()) return std::move(step).take();
        else why = qs(step.error().message);
    } catch (const std::exception& e) {
        why = QString::fromUtf8(e.what());
    }
    AiAnswerBox::Answer answer{std::move(ask_->unstoredText), "plan-" + ask_->attempt, ai::mayCharge(*inFlight_), {}, true};
    ask_.reset();
    inFlight_.reset();
    requestLeft_ = false;
    const bool words = !answer.text.empty();
    if (words) setUnstoredAnswer(std::move(answer), {}, answerPlace());
    setStatus((words ? tr("The AI's answer arrived but could not be stored in the song: %1.") : tr("The outcome of the request could not be stored in the song: %1.")).arg(why) +
              (words ? answerPlace() : QString()) + tr(" Nothing more is sent, and the request keeps an unknown outcome."));
    return std::nullopt;
}

void AiSongFlow::onReply() {
    waitNotice_->stop();
    const auto endTold = qScopeGuard([this] {  // MG-4441: at every way out, or closing would wait for ever
        if (!ask_) emit requestEnded(!unstoredAnswer_);
    });
    if (!ask_ || !planner_) return;
    ai::StructuredResponse reply = watcher_->result();
    requestLeft_ = requestLeft_ || reply.ok || reply.usage.reported || !ai::failedBeforeSending(reply.failure);  // MG-4784
    // The repair is a second paid request, so the song is asked again before it is recorded or sent: MG-4740 the locks, unless the
    // person has cancelled (MG-4749), which is told in its own words below.
    repairLock_ = {};
    planner_->setNextRequestCheck([this] {
        repairLock_ = base_ && !cancelled_ ? lockInTheWayOf(*base_) : LockInTheWay{};
        return repairLock_.isEmpty();
    });
    auto step = takeReply(reply);
    if (!step) return;
    if (cancelled_ && step->status == orch::LlmPlanStatus::NeedsRepair) {
        // MG-4749: the answer that was paid for needs another request; after Cancel it is recorded as not sent.
        reply = ai::failedResponse(*inFlight_, ai::makeFailure(ai::FailureKind::Cancelled, kNotAskedAgain,
                                                               tr("you cancelled, and the plan that arrived was not complete or not valid; it was not asked "
                                                                  "for again").toStdString()));
        if (step = takeReply(reply); !step) return;
    }
    if (step->status == orch::LlmPlanStatus::NeedsRepair) {
        // MG-4707 FR-002: the repair is a paid request too. Saving is asked about again right before its send; while saving
        // the song fails, the repair is recorded as not sent and the outcome below says why.
        if (const auto paused = mg::qt::paidWorkPause()) {
            reply = ai::failedResponse(*inFlight_, ai::makeFailure(ai::FailureKind::PolicyRefused, mg::qt::kPersistencePausedCode,
                                                                   *paused + " The repair request was not sent"));
            if (step = takeReply(reply); !step) return;
        } else {
            setStatus(tr("The plan was not valid; asking once more with the reasons (the repair request is recorded)..."));
            sendAsync();
            return;
        }
    }
    if (!reply.ok && reply.failure.code == orch::kPlanLocked) repairLock_ = {qs(reply.failure.message), sendLock_.readable};
    if (!ask_->unstoredText.empty())  // MG-5293: what the song doesn't keep of an answer that is no usable plan
        setUnstoredAnswer({std::move(ask_->unstoredText), "plan-" + ask_->attempt, ai::mayCharge(*inFlight_), {}, false},
                          leftWordsNote(*step->outcome, reply), leftWordsPlace(*step->outcome));
    ask_.reset();
    inFlight_.reset();
    // MG-4227: how a call ended that the network mode stopped (it may be charged) is told in its own words. MG-4314: and so is
    // a text that is too long, with what to do.
    const std::string& code = reply.failure.code;
    // MG-4379: and so is a lost limit, with the way to confirm it.
    // MG-4735: and so is a spending limit, with its value, what is used and where it is set; and a wait that the provider asked for (MG-4822).
    const bool limit = reply.failure.kind == ai::FailureKind::LimitExceeded && (code.rfind("budget.", 0) == 0 || code == "consent.max_requests");
    const bool told = !reply.ok && (limit || code == "net.uncertain_delivery" || code == kNotAskedAgain || code == AccountInUse::kChangedCode || code == mg::qt::kPersistencePausedCode || code == ai::kPrivacyTextTooLong || code == ai::kLimitsUnconfirmedCode ||
                                    ai::factory::networkHolds(code));
    const std::string shown = ai::messageWithRemedy(reply.failure);  // MG-1303: a billing refusal and an overload say what to do
    showOutcome(*step->outcome, told || (!reply.ok && shown != reply.failure.message) ? qs(shown) : QString());
    // MG-4784: after a Cancel; net.uncertain_delivery has said it in its own words.
    if (cancelled_ && requestLeft_ && step->status == orch::LlmPlanStatus::ProviderFailed && code != "net.uncertain_delivery")
        setStatus(qs(ai::verbs::cancelledAfterSend()) + QLatin1Char(' ') + status_);
    requestLeft_ = false;
    repairLock_ = {};
}

void AiSongFlow::showOutcome(const orch::LlmPlanOutcome& out, const QString& detail) {
    refused_ = out.status == orch::LlmPlanStatus::Refused || (out.status == orch::LlmPlanStatus::ProviderFailed && !out.refusedMgl.empty());
    const QString kept = keptWords(out);
    switch (out.status) {
        case orch::LlmPlanStatus::Proposed:
        case orch::LlmPlanStatus::OfflineFallback: {
            proposal_ = out;
            named_.reset();  // MG-4844
            attempt_ = qs(out.attempt);
            acceptPlanValue_.clear();  // MG-1280: a new proposal starts with every choice off
            chosenRoles_.reset();      // MG-1589: and with the default role choice
            fallbackReason_.clear();
            fallbackShown_ = false;
            setStep(composer::AiFlowStep::Review);
            const QString src = sourceText(out.provenance);
            // Research mismatch item 11b: the plan's tempo or metre never replaces the brief's silently; each difference
            // is named here (stored with the proposal). MG-1280: it is used only when the person ticks its choice in the
            // step panel ("Use the plan's ...").
            QString diverged;
            for (const auto& d : out.divergences) diverged += QLatin1Char(' ') + qs(orch::divergenceText(d, out.translation));
            // MG-1982: a plan without notes, what the plan left out of the brief and what a repair removed.
            const std::string review = composer::planReviewNote(out.flags, out.translation, out.repair);
            if (!review.empty()) diverged += QLatin1Char(' ') + qs(review);
            setStatus(tr("Step 3 of 5: a plan from %1 is stored (%2 sections, %3 repair turn(s)). Review it in Plan card and Plan "
                         "editor, then choose Approve plan and generate.")
                          .arg(src)
                          .arg(qulonglong(out.draft.sections.size()))
                          .arg(out.provenance.repairTurns) +
                      diverged);
            emit planReady(out.draft, qs(out.mgl), src);
            emit planValueChoicesChanged();
            break;
        }
        case orch::LlmPlanStatus::Refused: {
            if (!repairLock_.isEmpty()) {  // MG-4740: the built-in plan is no way round the lock, so it is not offered
                fallbackReason_.clear();
                fallbackShown_ = false;
                setStatus((repairLock_.readable
                               ? tr("The model's plan was not valid, and it was not asked again: a plan from this brief cannot keep what is locked in this "
                                    "song: %1. Unlock it and ask again, or make the new song in a song folder of its own.")
                                     .arg(repairLock_.why)
                               : tr("The model's plan was not valid, and it was not asked again: %1.").arg(repairLock_.why) + QLatin1Char(' ') +
                                     LockInTheWay::wayOut(tr("ask again"))) +
                          QLatin1Char(' ') + kept);
                break;
            }
            QStringList rs;
            for (const auto& r : out.reasons) rs << qs(r.code) + (r.where.empty() ? QString() : QStringLiteral(" (") + qs(r.where) + QStringLiteral(")"));
            if (!out.reasons.empty() && (out.reasons.front().code == ai::kPinMismatchCode || out.reasons.front().code == ai::kPinNotReportedCode))
                announceFallback(tr("the model's plan was not used: %1").arg(qs(out.reasons.front().message)));  // MG-4969
            else announceFallback(tr("the model's plan was refused after one repair turn: %1").arg(rs.join(QStringLiteral(", "))));
            // MG-624: the refused text was saved beside its reasons before this is shown.
            setStatus(status_ + QLatin1Char(' ') + kept);
            break;
        }
        case orch::LlmPlanStatus::ProviderFailed:
            if (!repairLock_.isEmpty()) {  // MG-4740
                if (out.failureCode == orch::kPlanLocked && out.provenance.attempts <= 1) {
                    sayNotAsked(repairLock_);
                    break;
                }
                fallbackReason_.clear();  // the first request was sent, so nothing is said about that
                fallbackShown_ = false;
                setStatus(repairLock_.readable
                              ? tr("The model's plan was not complete, and the rest was not asked for: a plan from this brief cannot keep what is locked in "
                                   "this song: %1. Unlock it and ask again, or make the new song in a song folder of its own.")
                                    .arg(repairLock_.why)
                              : tr("The model's plan was not complete, and the rest was not asked for: %1.").arg(repairLock_.why) + QLatin1Char(' ') +
                                    LockInTheWay::wayOut(tr("ask again")));
                break;
            }
            announceFallback(tr("the plan request failed (%1, %2)").arg(qs(out.failureKind), qs(out.failureCode)) +
                             (detail.isEmpty() ? QString() : QStringLiteral(": ") + detail));
            // MG-1316: a rate limit is told in its own words; Continue offline stays offered and Retry this step is added.
            if (out.failureKind == ai::failureKindName(ai::FailureKind::RateLimited))
                setStatus(tr("The plan request was rate limited by %1. Nothing is sent automatically. Retry this step sends the same "
                             "request once; Continue offline uses the built-in planner.")
                              .arg(qs(out.provenance.provider.empty() ? (ask_ ? ask_->who.provider : std::string()) : out.provenance.provider)));
            else if (out.failureCode == ai::kRateLimitWaitCode)  // MG-4822: held back; the retry stays
                setStatus(tr("The plan request to %1 was held back: %2. Retry this step sends the same request once when the wait is over; "
                             "Continue offline uses the built-in planner.")
                              .arg(qs(out.provenance.provider), detail));
            else if (out.failureCode == "budget.cancelled" && cancelledWait_)  // MG-4822: refused before it left
                setStatus(cancelledWaitText(qs(out.provenance.provider)));
            break;
        default: break;
    }
    if (out.status == orch::LlmPlanStatus::ProviderFailed && !kept.isEmpty()) setStatus(status_ + QLatin1Char(' ') + kept);  // MG-5293
}

std::optional<orch::PlanAttemptView> AiSongFlow::refusedAttempt() const {
    ws::WorkspaceService* svc = song();
    if (!svc) return std::nullopt;
    orch::SongSessionPlanner planner(*svc);
    auto h = planner.history();
    if (!h.ok() || h.value().empty() || !orch::planTextCanBeRepaired(h.value().back())) return std::nullopt;
    return h.value().back();
}

orch::PlanDraft AiSongFlow::repairBase() const {
    if (base_) return *base_;
    // After reopening: the brief saved before the plan was asked for.
    if (ws::WorkspaceService* svc = song()) {
        auto b = composer::loadBriefDraft(*svc, branch());
        if (b.ok() && b.value()) return composer::planDraftFromBrief(*b.value());
    }
    return orch::defaultPlanDraft();
}

std::vector<orch::PlanReason> AiSongFlow::checkRepair(const QString& text) const {
    auto list = ws::readNameList(settingsFile_.toStdString());  // MG-4149
    if (!list.ok()) return {orch::PlanReason{list.error().code, {}, list.error().message, {}}};
    return orch::checkLlmPlanReply(text.toStdString(), repairBase(), orch::repairCheckOptions(std::move(list.value().names))).reasons;
}

Result<orch::LlmPlanOutcome> AiSongFlow::saveRepair(const QString& text) {
    if (isBusy()) return Error{"gui.flow.busy", tr("The flow is busy; wait for the current step.").toStdString()};
    ws::WorkspaceService* svc = song();
    if (!svc) return Error{"gui.flow.no_song", tr("Open a song first.").toStdString()};
    const auto view = refusedAttempt();
    if (!view) return Error{"orch.llmplan.not_refused", tr("There is no refused plan to repair.").toStdString()};
    (void)planner(*svc);
    auto list = ws::readNameList(settingsFile_.toStdString());  // MG-4149: the list as it is now
    if (!list.ok()) {
        setStatus(tr("The repaired plan was not saved: %1").arg(qs(list.error().message)));
        return list.error();
    }
    planner_->setArtistDenyList(std::move(list.value().names));
    auto out = planner_->repairRefused(view->attempt, text.toStdString(), repairBase(), orch::TaskActor::user());
    if (!out.ok()) {
        setStatus(tr("The repaired plan was not saved: %1").arg(qs(out.error().message)));
        return out;
    }
    if (out.value().status == orch::LlmPlanStatus::Proposed) {
        showOutcome(out.value());  // saved above, shown now; nothing was sent
    } else {
        QStringList rs;
        for (const auto& r : out.value().reasons) rs << qs(r.code) + (r.where.empty() ? QString() : QStringLiteral(" (") + qs(r.where) + QStringLiteral(")"));
        setStatus(tr("Your edited plan is saved but not valid yet: %1. Fix it in Show refused plan, ask again or continue offline.")
                      .arg(rs.join(QStringLiteral(", "))));
    }
    return out;
}

bool AiSongFlow::retryAvailable() const {
    ws::WorkspaceService* svc = song();
    if (!svc || isBusy()) return false;
    orch::SongSessionPlanner planner(*svc);
    auto h = planner.history();
    return h.ok() && !h.value().empty() && orch::planAttemptRateLimited(h.value().back());
}

bool AiSongFlow::retryPlanStep() {
    std::string failed;  // the rate-limited attempt
    const auto c = clearedToSend(tr("Retry this step"), [this, &failed](ws::WorkspaceService&) -> std::optional<PlanQuestion> {
        auto h = planner_->history();
        if (!retryAvailable() || !h.ok() || h.value().empty()) {
            setStatus(tr("Nothing was sent: only a rate-limited plan request can be retried."));
            return std::nullopt;
        }
        failed = h.value().back().attempt;
        PlanQuestion q;
        q.base = repairBase();  // never the Brief tab: the brief saved for the failed request, and it is not saved again
        q.words = composer::standInPlanText(q.base);
        q.briefHash = h.value().back().provenance.briefHash;
        return q;
    });
    if (!c) return false;
    const orch::PlanProviderLabel who = orch::labelOf(*c->provider, c->model.toStdString());
    return afterThePause(c->provider, qs(who.provider), [this, c = *c, who, failed] {
        if (const auto paused = mg::qt::paidWorkPause()) {  // MG-4707 FR-002: before the request is recorded; nothing is sent
            setStatus(QString::fromStdString(*paused));
            return false;
        }
        auto ask = planner_->retryRateLimited(failed, *base_, who, c.maxTokens);
        if (!ask.ok()) {
            setStatus(tr("Nothing was sent: %1").arg(qs(ask.error().message)));
            return false;
        }
        fallbackReason_.clear();
        fallbackShown_ = false;
        ask_ = std::move(ask).take();
        dropUnstoredAnswer();  // MG-5292: the person has let it go, or saved it
        inFlight_ = c.provider;
        setStep(composer::AiFlowStep::Plan);
        setStatus(tr("Step 2 of 5: asking %1 again for the plan with the same request (recorded as a retry; it is not resent automatically)...")
                      .arg(qs(ask_->who.provider) + (ask_->who.mock ? tr(" (mock provider, not a real model)") : QString())));
        sendAsync();
        return true;
    });
}

bool AiSongFlow::continueOffline() {
    if (isBusy()) return false;
    if (!fallbackAnnounced() || !fallbackShown_) {
        setStatus(tr("The offline planner is used only after the fallback was announced; ask for a plan first."));
        return false;
    }
    ws::WorkspaceService* svc = song();
    if (!svc || !planner_ || !base_) {
        setStatus(tr("Ask for a plan first; the brief is saved then."));
        return false;
    }
    auto out = planner_->planOffline(*base_, briefHash_, orch::FallbackAnnouncement{fallbackReason_.toStdString(), true});
    if (!out.ok()) {
        setStatus(tr("The offline plan was not made: %1").arg(qs(out.error().message)));
        return false;
    }
    showOutcome(out.value());
    return true;
}

std::vector<orch::PlanDivergence> AiSongFlow::planValueConflicts() const {
    if (step_ != composer::AiFlowStep::Review || !proposal_) return {};
    return proposal_->divergences;
}

void AiSongFlow::setUsePlanValue(const std::string& field, bool use) {
    const auto conflicts = planValueConflicts();
    if (std::none_of(conflicts.begin(), conflicts.end(), [&](const orch::PlanDivergence& d) { return d.field == field; })) return;
    const auto it = std::find(acceptPlanValue_.begin(), acceptPlanValue_.end(), field);
    if (use == (it != acceptPlanValue_.end())) return;
    if (use) {
        acceptPlanValue_.push_back(field);
    } else {
        acceptPlanValue_.erase(it);
    }
    emit planValueChoicesChanged();
    emit reviewChanged();  // MG-3988: the line names the value
}

void AiSongFlow::planValueEdited(const QString& field) {
    const std::optional<ReviewedPlan> reviewed = review_ ? review_() : std::nullopt;
    if (!reviewed || !reviewed->refusal.isEmpty()) return;  // another plan: its values say nothing about this one
    for (const auto& d : planValueConflicts()) {
        if (qs(d.field) != field) continue;
        if (orch::usesPlanValue(reviewed->draft, d)) setUsePlanValue(d.field, true);
        else if (orch::usesPlanValue(reviewed->draft, orch::PlanDivergence{d.field, d.plan, d.brief})) setUsePlanValue(d.field, false);
    }
}

void AiSongFlow::takeEditorValues() {
    const std::optional<ReviewedPlan> reviewed = review_ ? review_() : std::nullopt;
    if (reviewed && reviewed->refusal.isEmpty())
        for (const auto& d : planValueConflicts())
            if (orch::usesPlanValue(reviewed->draft, d)) setUsePlanValue(d.field, true);
    emit reviewChanged();
}

Result<std::vector<orch::PlanValueDecision>> AiSongFlow::decideValues(orch::PlanDraft& draft) const {
    auto decided = orch::planValueDecisions(proposal_->divergences, acceptPlanValue_);
    if (!decided.ok()) return decided.error();
    std::vector<orch::PlanValueDecision> decisions = std::move(decided).take();
    draft = orch::applyPlanValueDecisions(draft, proposal_->divergences, decisions);
    return decisions;
}

QString AiSongFlow::reviewLine() const {
    if (step_ != composer::AiFlowStep::Review || !proposal_) return {};
    const std::optional<ReviewedPlan> reviewed = review_ ? review_() : std::nullopt;
    QString line = reviewed ? reviewed->line : tr("Approve uses the AI's plan as it came.");
    if (reviewed && !reviewed->refusal.isEmpty()) return line;
    // MG-3988: each field in which brief and plan differ, with the value that approval would use now and whose it is.
    orch::PlanDraft draft = reviewed ? reviewed->draft : proposal_->draft;
    const auto decisions = decideValues(draft);
    if (!decisions.ok() || decisions.value().empty()) return line;
    QStringList fields;
    for (const auto& d : decisions.value()) {
        if (d.decision == orch::kDecisionPlanAccepted) fields << tr("%1 %2 (the AI plan's)").arg(qs(d.field), qs(d.plan));
        else if (d.decision == orch::kDecisionBriefKept) fields << tr("%1 %2 (the brief's)").arg(qs(d.field), qs(d.brief));
        else if (d.field == orch::kDivergenceKey && !orch::planKeyFromText(d.value).ok())
            fields << tr("key \"%1\" can't be read, so approval will stop").arg(qs(d.value));
        else fields << tr("%1 %2 (yours, from the Plan editor)").arg(qs(d.field), qs(d.value));
    }
    return line + tr(" Where brief and plan differ: %1.").arg(fields.join(QStringLiteral("; ")));
}

QString AiSongFlow::unusedLine() const {
    if (step_ != composer::AiFlowStep::Review || !proposal_ || !review_) return {};
    const std::optional<ReviewedPlan> reviewed = review_();
    return reviewed && reviewed->refusal.isEmpty() ? reviewed->unused : QString();
}

namespace {
constexpr int kRoleCalls = 32;  // of one generation, shared by its roles

QString namedText(const AiSongFlow::NamedAi& ai) {
    return ai.key.isEmpty() ? AiSongFlow::tr("No AI can be used (%1), so the roles run offline.").arg(ai.unavailable)
                            : AiSongFlow::tr("%1. The roles send up to %2 requests.").arg(ai.goesTo).arg(kRoleCalls) + ai.account.text();
}
}  // namespace

QString AiSongFlow::rolesGoTo() {
    const bool review = step() == composer::AiFlowStep::Review && proposal_ && proposal_->provenance.source == orch::kPlanSourceModel;
    const bool start = step() == composer::AiFlowStep::Generate && startable_ && startSource_ == orch::kPlanSourceModel;
    if (!(review || start) || !namedNow_) return {};
    if (!named_) named_ = nameAnew();
    return namedText(*named_) + (start ? approvedWith() : QString());
}

namespace {
QString planText(const AiSongFlow::NamedAi& ai) {
    return ai.key.isEmpty() ? AiSongFlow::tr("No AI can be used (%1).").arg(ai.unavailable)
                            : AiSongFlow::tr("%1. One request for the plan; one repair request may follow.").arg(ai.goesTo) + ai.account.text();
}
bool beforeThePlan(composer::AiFlowStep s) { return s == composer::AiFlowStep::Brief || s == composer::AiFlowStep::Plan; }
}  // namespace

AiSongFlow::NamedAi AiSongFlow::nameAnew() {
    const ws::WorkspaceService* svc = song();
    if (const std::string id = svc ? svc->info().id.str() : std::string(); id != std::exchange(knownAccountSong_, id)) knownAccount_.reset();
    NamedAi ai = namedNow_();
    if (ai.account.text().isEmpty()) return ai;  // no Claude account
    if (knownAccount_) ai.account = *knownAccount_;
    else if (ai.account.named()) knownAccount_ = ai.account;
    return ai;
}

QString AiSongFlow::planGoesTo() {
    if (!beforeThePlan(step()) || !namedNow_) return {};
    if (!named_) named_ = nameAnew();
    return planText(*named_);
}

void AiSongFlow::nameThePlansAi(bool anew) {
    if (beforeThePlan(step()) && !isBusy() && named_ && (anew || named_->key.isEmpty())) named_.reset();
}

bool AiSongFlow::anotherPlanAi(const QString& button) {
    if (!namedNow_) return false;
    const NamedAi now = namedNow_();
    const NamedAi before = named_ ? *named_ : nameAnew();
    named_ = now;
    if (now.key.isEmpty()) return false;  // none can be used now: the reason is told as always, and nothing is sent
    if (now.key == before.key) {
        named_ = before;
        return accountRefused(before.account);
    }
    if (now.account.named()) knownAccount_ = now.account;  // the refused press names it
    setStatus(tr("Nothing was asked or sent: the AI has changed since this page named it. Before: %1 Now: %2 Press %3 again to go on with it.")
                  .arg(planText(before), planText(now), button));
    return true;
}

QString AiSongFlow::approvedWith() const {
    if (approvedAi_) {
        if (qs(approvedAi_->key) == named_->key) return {};
        if (approvedAi_->key.empty()) return tr(" The plan was approved when no AI could be used.");
        if (qs(approvedAi_->name) == named_->who) return tr(" The plan was approved with the same model at another address.");
        return tr(" The plan was approved with %1.").arg(qs(approvedAi_->name));
    }
    // An approval of an earlier version names no AI; the plan names the model that wrote it.
    if (startAuthor_.empty() || qs(startAuthor_) == named_->key.section(QLatin1Char('|'), 1)) return {};
    return tr(" The plan was made by %1; its approval doesn't say which AI was named then.").arg(qs(startAuthor_));
}

// After a No the page goes on naming the account from before, so the next press asks again.
bool AiSongFlow::accountRefused(AccountInUse account, const QString& earlier) {
    std::optional<NamedAi> shown = named_;  // the window may name it anew while the question is open
    QString why;
    const bool yes = account.agreed(&why, earlier);
    if (yes && !account.mark().empty()) knownAccount_ = account;
    else if (yes && account.named()) knownAccount_.reset();  // ruling 639: no key is stored at all, which the connection tells; the page names it anew
    if (yes && shown) shown->account = std::move(account);
    named_ = std::move(shown);
    if (!yes) setStatus(tr("Nothing was started or sent: %1.").arg(why));
    return !yes;
}

bool AiSongFlow::anotherAi(const QString& button) {
    if (rolesGoTo().isEmpty()) return false;
    const NamedAi now = namedNow_();
    if (now.key == named_->key) return !now.key.isEmpty() && accountRefused(named_->account);
    const QString before = namedText(*named_);
    named_ = now;
    if (now.account.named()) knownAccount_ = now.account;
    setStatus(tr("Nothing was started or sent: the AI has changed since this plan was shown. Before: %1 Now: %2 Press %3 again to go on with it.")
                  .arg(before, namedText(now), button));
    return true;
}

bool AiSongFlow::approvePlan() {
    if (isBusy()) return false;
    ws::WorkspaceService* svc = song();
    orch::SessionService* sessions = sessions_ ? sessions_() : nullptr;
    if (!svc || !planner_ || !proposal_ || !sessions || !composer_) {
        setStatus(tr("There is no stored plan to approve yet."));
        return false;
    }
    // MG-4844: the roles ask the AI that is named beside the button, and no other.
    if (anotherAi(tr("Approve plan and generate"))) return false;
    // MG-1589: the chosen roles are checked first, so an invalid choice approves and starts nothing.
    auto roles = orch::aiSongRolesFor(chosenRoles());
    if (!roles.ok()) {
        setStatus(tr("Not approved: %1 (%2). Nothing was started.").arg(qs(roles.error().message), qs(roles.error().code)));
        return false;
    }
    const std::optional<orch::CompositionBrief> leadBrief = leadBriefFor(roles.value());
    {
        orch::SessionConfig check;
        check.roles = roles.value();
        check.brief = leadBrief;
        if (auto bad = orch::validateSessionConfig(check)) {
            setStatus(tr("Not approved: %1. Change the chosen roles; nothing was started.").arg(qs(*bad)));
            return false;
        }
    }
    // MG-3985: the Plan editor's content when it comes from this AI plan, saved or not; another plan stops the approval.
    const std::optional<ReviewedPlan> reviewed = review_ ? review_() : std::nullopt;
    if (reviewed && !reviewed->refusal.isEmpty()) {
        setStatus(tr("Not approved: %1 Nothing was started or sent.").arg(reviewed->refusal));
        return false;
    }
    orch::PlanDraft draft = reviewed ? reviewed->draft : proposal_->draft;
    draft.brief.layers = proposal_->draft.brief.layers;  // MG-3538: the Plan editor has no field for these two
    draft.brief.tuning = proposal_->draft.brief.tuning;
    // MG-1280: each conflicting field takes the plan's value when its choice is on and the brief's value otherwise. MG-3988: a
    // value of the person's own in the Plan editor, neither the brief's nor the plan's, is used instead. The decisions are
    // recorded at adoption.
    const std::vector<orch::PlanDivergence> conflicts = proposal_->divergences;
    const std::vector<std::string> accept = acceptPlanValue_;
    std::vector<orch::PlanValueDecision> decisions;
    if (!conflicts.empty()) {
        auto decided = decideValues(draft);
        if (!decided.ok()) {
            setStatus(tr("Not approved: %1 (%2)").arg(qs(decided.error().message), qs(decided.error().code)));
            return false;
        }
        decisions = std::move(decided).take();
    }
    // The generation plan is checked before anything is stored, so a plan the roles cannot run is never approved.
    auto mgl = composer::generationPlanText(proposal_->mgl, draft);
    if (!mgl.ok()) {
        setStatus(tr("Not approved: %1").arg(qs(mgl.error().message)));
        return false;
    }
    // MG-4043: asked again for this plan and the locks as they are now, before the approval is stored.
    if (const LockInTheWay lock = composer_->lockObstacleOf(qs(mgl.value())); !lock.isEmpty()) {
        if (!lock.readable) {  // MG-4362: nobody can unlock what cannot be read
            setStatus(tr("Not approved: %1. Nothing was started or sent, and the plan is kept.").arg(lock.why) + QLatin1Char(' ') +
                      LockInTheWay::wayOut(tr("approve again")));
            return false;
        }
        setStatus(tr("Not approved: the plan cannot keep what is locked in this song: %1. Nothing was started or sent, and the plan is "
                     "kept: unlock it and approve again.")
                      .arg(lock.why));
        return false;
    }
    orch::DurableSessionConfig cfg;
    cfg.mode = ws::SessionMode::Guided;
    cfg.branch = branch();
    // MG-5313: an approval that is there is told first, then the connection is looked up (it may ask for consent), and only then is the
    // approval stored: with a model behind it, only when the song's entries could be read to their end.
    const std::string attempt = proposal_->attempt;
    const auto had = planner_->resumeApproved(attempt, *sessions, false);
    const Connection connection =
        !had.ok() && had.error().code != "orch.llmplan.has_run" ? connectionFor(proposal_->provenance.source) : Connection{};
    if (!proposal_ || proposal_->attempt != attempt) return false;  // the song was changed while the question stood there
    if (anotherAi(tr("Approve plan and generate"))) return false;    // MG-4844: the question took time
    if (!proposal_ || proposal_->attempt != attempt) return false;   // MG-5429: so did the one about the account
    const bool asksModel = connection.provider != nullptr;
    // MG-3985: kept with the approval, so that Start generation uses the same roles later.
    orch::ApprovedRun run{chosenRoles(), {}, {}, {}};
    if (named_ && !rolesGoTo().isEmpty()) run.asks = orch::ApprovedRun::NamedAi{named_->key.toStdString(), named_->who.toStdString(), named_->account.mark()};  // MG-4844
    if (leadBrief) {
        run.leadGenre = leadBrief->genre;
        run.leadSeconds = leadBrief->durationSeconds;
    }
    auto adopted = conflicts.empty() ? planner_->adoptAndStart(attempt, draft, cfg, *sessions, orch::TaskActor::user(), asksModel, run)
                                     : planner_->adoptAndStart(attempt, draft, accept, cfg, *sessions, orch::TaskActor::user(), asksModel, run);
    if (!adopted.ok()) {
        // MG-4871 (judge): one text for each case (owner wording, drafts).
        const std::string& code = adopted.error().code;
        if (code == "orch.llmplan.stored_unread" || code == "orch.llmplan.adopted") {
            // The plan is approved (now or before): the way on is Start generation, never a second approval.
            setStep(composer::AiFlowStep::Generate);
            refreshAdoptedPlan(false);
            setStatus((code == "orch.llmplan.adopted" ? tr("This plan is already approved. ")
                                                      : tr("The plan is approved and stored, but it could not be read back (%1). ").arg(qs(orch::storedUnreadCode(adopted.error())))) +
                      (startable_ ? tr("Choose Start generation; nothing was sent.") : tr("Nothing was sent.")));
        } else if (code == "ws.service.read_only" || svc->readOnly()) {
            setStatus(tr("Not approved: the song is open read-only, so the approval can't be stored. Nothing was stored or sent; open the "
                         "song from a folder you can write to."));
        } else {
            // The approval is one step, so after any other failure nothing of it is stored.
            setStatus(tr("Not approved: %1 (%2). Nothing was stored or sent; the plan is kept, approve it again.")
                          .arg(qs(adopted.error().message), qs(adopted.error().code)));
        }
        return false;
    }
    // MG-1280 FR-004a: each conflicting field with the value used and where it came from.
    QString decided;
    for (const auto& d : decisions)
        decided += QLatin1Char(' ') + (d.decision == orch::kDecisionPlanAccepted
                                           ? tr("%1 %2: the plan's value (chosen).").arg(qs(d.field), qs(d.plan))
                                       : d.decision == orch::kDecisionEditorValue
                                           ? tr("%1 %2: your value from the Plan editor.").arg(qs(d.field), qs(d.value))
                                           : tr("%1 %2: the brief's value (kept).").arg(qs(d.field), qs(d.brief)));
    acceptPlanValue_.clear();
    return startRun(adopted.value(), connection, qs(mgl.value()), roles.value(), leadBrief, decided, false, {});
}

std::optional<orch::CompositionBrief> AiSongFlow::leadBriefFor(const std::vector<std::string>& roles) const {
    if (std::find(roles.begin(), roles.end(), orch::kLeadComposerRole) == roles.end()) return std::nullopt;
    const composer::SongBrief b = brief_ ? brief_() : composer::SongBrief{};
    orch::CompositionBrief cb;
    cb.genre = b.genre;
    cb.durationSeconds = b.durationSeconds.value_or(60.0);
    cb.title = "AI song flow";
    return cb;
}

// The roles use the same connection that planned (its consent was given there). A plan that was made offline has none.
AiSongFlow::Connection AiSongFlow::connectionFor(const std::string& planSource) {
    if (planSource != orch::kPlanSourceModel) return {};
    return provider_ ? provider_() : Connection{nullptr, tr("no AI connection is set up"), {}};
}

bool AiSongFlow::startRun(const orch::PlanAdoption& adopted, const Connection& connection, const QString& mgl, const std::vector<std::string>& roles,
                          std::optional<orch::CompositionBrief> leadBrief, const QString& decided, bool askFirst, const QString& rolesNote) {
    ComposerSessionService::StartParams p;
    p.seed = 1;
    std::shared_ptr<ai::ModelProvider> roleProvider;
    QString generationNote, roleModel, profile;
    if (adopted.provenance.source == orch::kPlanSourceModel) {
        roleProvider = connection.provider;  // without one the generation runs offline and the status says so
        roleModel = connection.model;
        profile = connection.profile;  // MG-1313
        if (!roleProvider) generationNote = tr(" The roles run offline: %1.").arg(connection.unavailable);
    } else {
        generationNote = tr(" The roles run offline (the plan came from the offline fallback).");
    }
    const bool mayHaveRun = askFirst && roleProvider;
    if (mayHaveRun || !rolesNote.isEmpty()) {  // MG-4871, MG-3985 (owner wording, draft)
        QStringList question;
        if (mayHaveRun)
            question << tr("This plan's generation may already have run; the song does not say whether it has. Look first whether the Session tab or the song "
                           "already holds its changes.\n\nA new generation asks the AI again.") +
                            (ai::mayCharge(*roleProvider) ? QLatin1Char(' ') + tr("That can cost money.") : QString());
        if (!rolesNote.isEmpty()) question << rolesNote;
        question << (mayHaveRun ? tr("Start the generation all the same?") : tr("Start the generation with these roles?"));
        if (!startAgainPrompter_ || !startAgainPrompter_(question.join(QStringLiteral("\n\n")))) {
            refreshAdoptedPlan(false);
            setStatus(mayHaveRun ? tr("Not started: this plan's generation may already have run. Nothing was sent.")
                                 : tr("Not started: check the roles that work on the song, then choose Start generation. Nothing was sent."));
            return false;
        }
    }
    p.useProvider = roleProvider != nullptr;
    if (roleProvider && named_) p.account = named_->account;  // MG-5429
    // MG-611: the roles use their musical tools when the connection reports tool use; each tool loop is recorded on the
    // adopted session's task of the same role. MG-607 follow-up 2026-12-02: the generation gets the session maximum of 32
    // provider calls, shared fairly between the roles that may use the provider (Coordinator::fairCallShare), so every
    // generation role gets a short tool loop instead of the first few roles spending the budget (the connection's spend
    // limit still applies); without tool use the single requests stay within the same cap.
    p.useTools = true;
    p.providerCalls = kRoleCalls;
    // MG-614 (research EP-1): the generation specialists (form, melody, bass, rhythm, orchestrator) run too, each on its own
    // track with its tool set and the guard facts of that track, inside the same 32 calls shared fairly.
    p.roles = roles;  // MG-1589: the person's choice (default: orch::aiSongSessionRoles())
    p.leadBrief = leadBrief;
    if (roleProvider && roleProvider->capabilities().toolUse)  // MG-611 T022: say so, with the cost note
        generationNote += tr(" The roles may use musical tools: up to %1 provider calls (%2).")
                              .arg(p.providerCalls)
                              .arg(ComposerSessionService::toolCostNote());
    composer_->setDurableLoopSession(adopted.start.session.record.id);
    const bool started = composer_->startFromPlanText(mgl, p, roleProvider, roleModel, profile);
    if (started && !composer_->roleNotice().isEmpty()) generationNote += QLatin1Char(' ') + composer_->roleNotice();  // MG-1313
    generating_ = started;  // set after the start: a refused start must not look like a finished generation
    if (started) startedRoles_ = p.roles;
    runToNote_ = started ? adopted.provenance.attempt : std::string();
    (void)noteRun();
    if (!started) {
        // MG-4871: the plan stays approved; the step moves on and offers Start generation instead of a second approval.
        const QString why = composer_->statusText();
        setStep(composer::AiFlowStep::Generate);
        refreshAdoptedPlan(false);
        setStatus(tr("The plan is approved (session %1) but the generation did not start: %2%3")
                      .arg(qs(adopted.start.session.record.id.str()), why,
                           startable_ ? tr(" Choose Start generation to start it; nothing was sent.") : QString()));
        return false;
    }
    setStep(composer::AiFlowStep::Generate);
    planTextNote_.clear();  // MG-3986: another plan is approved now
    refreshAdoptedPlan(false);  // MG-3775
    setStatus(tr("Step 4 of 5: generating the song through the roles from the approved plan (session %1, %2 task(s) ready, %3)...%4")
                  .arg(qs(adopted.start.session.record.id.str()))
                  .arg(qulonglong(adopted.readied.size()))
                  .arg(composer_->providerModeText(), generationNote) +
              decided);
    emit planValueChoicesChanged();
    emit generationStarted();
    return true;
}

// MG-4871 FR-009: that this plan's generation has started is stored, also of an offline one, which leaves no other record. Tried again
// when the run ends if the song could not store it at the start.
QString AiSongFlow::noteRun() {
    if (runToNote_.empty() || !planner_) return {};
    const Status st = planner_->noteRunStarted(runToNote_);
    if (st.ok() || st.error().code == "orch.llmplan.unknown") {  // unknown: another song is open now
        runToNote_.clear();
        return {};
    }
    return qs(st.error().message);
}

// MG-4871 (second outside reading N1): the composer's record of now, which may be newer than the stored one, and what the song holds.
composer::PlanRunTrace AiSongFlow::runTrace(const orch::PlanAttemptView& approved) const {
    if (!runToNote_.empty() && runToNote_ == approved.attempt) return composer::PlanRunTrace::Ran;  // it ran in this window; only the note is missing
    if (composer_ && approved.session)
        if (const auto r = composer_->resumeInfo(); r.session == qs(approved.session->str()) && !r.neverRan) return composer::PlanRunTrace::Ran;
    return composer::planRunTrace(*song(), approved);
}

// MG-4871 (outside reading S3, S4): the plan's generation has run and can't be resumed; what can be done (owner wording, draft).
QString AiSongFlow::ranAlreadyText() const {
    const QString ended = tr("the generation of this plan has already run."), stopped = tr("the generation of this plan was started, but it did not finish.");
    QString text = ended;
    auto* svc = song();
    if (auto snap = svc ? composer::flowSnapshot(*svc, branch()) : Result<composer::AiFlowSnapshot>(composer::AiFlowSnapshot{});
        snap.ok() && snap.value().latest && snap.value().latest->session) {
        const orch::PlanAttemptView& v = *snap.value().latest;
        const auto r = composer_ ? composer_->resumeInfo() : ComposerSessionService::ResumeInfo{};
        if (r.session == qs(v.session->str()) && !r.neverRan) {  // the composer's own record of this run
            if (r.state != QLatin1String("done")) text = stopped + (r.reason.isEmpty() ? QString() : QLatin1Char(' ') + tr("It can't be resumed: %1.").arg(r.reason));
        } else if (!v.runStarted && runTrace(v) != composer::PlanRunTrace::Ran) {
            text = stopped;  // only requests or begun tasks tell of it
        }
    }
    return text + QLatin1Char(' ') +
           tr("Its open changes, if there are any, are in the Session tab. To generate again, open Plan card, choose Advanced, copy the plan's text "
              "into the MGL plan panel, and choose Start from MGL plan in the Session tab.");
}

// MG-4871: Start generation for an approved plan whose run never started. It approves nothing again and sends nothing
// itself; the run's requests follow the usual consent and limits (owner wording of the texts, draft).
bool AiSongFlow::startGeneration() {
    if (isBusy()) return false;
    ws::WorkspaceService* svc = song();
    orch::SessionService* sessions = sessions_ ? sessions_() : nullptr;
    if (!svc || !planner_ || !sessions || !composer_) {
        setStatus(tr("Not started: there is no approved plan to start here. Nothing was sent."));
        return false;
    }
    if (svc->readOnly()) {
        setStatus(tr("Not started: the song is open read-only, so the generation cannot be stored. Nothing was sent."));
        return false;
    }
    if (generating_ || composer_->isRunning()) {  // a second press while its run goes on (owner wording, draft)
        setStatus(tr("Not started: the generation of this plan is already running. Nothing was sent."));
        return false;
    }
    auto snap = composer::flowSnapshot(*svc, branch());
    if (!snap.ok() || !snap.value().latest) {
        setStatus(tr("Not started: the approved plan could not be read. Nothing was sent."));
        return false;
    }
    const orch::PlanAttemptView v = *snap.value().latest;
    if (v.session)
        if (const auto r = composer_->resumeInfo(); r.available && r.session == qs(v.session->str())) {
            startable_ = false;  // MG-4871 (judge): never a second paid run of the same plan (owner wording, draft)
            setStatus(tr("Not started: this plan's run was interrupted after it had sent requests. Choose Resume interrupted run in the Session tab to go on with it; nothing "
                         "was sent."));
            return false;
        }
    auto adopted = planner_->resumeApproved(v.attempt, *sessions, false);  // MG-5313: a generation that has run is told before any question
    const auto refused = [&] {
        startable_ = false;
        setStatus(adopted.error().code == "orch.llmplan.has_run" ? tr("Not started: %1 Nothing was sent.").arg(ranAlreadyText())
                                                                 : tr("Not started: %1. Nothing was sent.").arg(qs(adopted.error().message)));
        return false;
    };
    if (!adopted.ok()) return refused();
    const auto trace = runTrace(v);
    if (trace == composer::PlanRunTrace::Ran) {
        startable_ = false;
        setStatus(tr("Not started: %1 Nothing was sent.").arg(ranAlreadyText()));
        return false;
    }
    // MG-3985: the roles of the approval. An approval that doesn't name them: the person is asked, with the roles that are ticked now.
    auto roles = orch::aiSongRolesFor(v.approvedRun ? v.approvedRun->roles : chosenRoles());
    if (!roles.ok()) {
        setStatus(tr("Not started: %1 (%2). Nothing was sent.").arg(qs(roles.error().message), qs(roles.error().code)));
        return false;
    }
    orch::PlanEditor editor(*svc);
    auto loaded = editor.load(*v.adoptedPlan);
    if (!loaded.ok()) {
        setStatus(tr("Not started: the approved plan could not be read (%1). Nothing was sent.").arg(qs(loaded.error().code)));
        return false;
    }
    auto mgl = composer::generationPlanText(v.mgl, loaded.value().draft);
    if (!mgl.ok()) {
        setStatus(tr("Not started: %1. Nothing was sent.").arg(qs(mgl.error().message)));
        return false;
    }
    (void)rolesGoTo();  // names the AI and its account, if the page hasn't yet
    if (named_) named_->account.readAtPress();  // ruling 620: named from the settings; its key is read by this press
    const std::string shownAccount = named_ ? named_->account.mark() : std::string();
    if (anotherAi(tr("Start generation"))) return false;  // MG-4844: up to 32 requests go to the AI that the page names, or none
    const Connection connection = connectionFor(v.provenance.source);
    if (anotherAi(tr("Start generation"))) return false;  // the recipient question took time
    const bool askedBefore = agreedPlan_ == v.attempt && !agreedAccount_.mark().empty() && agreedAccount_.same();
    if (connection.provider && named_ && !askedBefore && named_->account.mark() == shownAccount) {  // MG-5429: else this press has asked already
        const AccountInUse approved = named_->account.agreedWith(v.approvedRun && v.approvedRun->asks ? v.approvedRun->asks->account : std::string());
        if (!approved.same() && accountRefused(approved, tr("the account that this plan was approved with"))) return false;
    }
    if (connection.provider && named_) {
        agreedPlan_ = v.attempt;
        agreedAccount_ = named_->account;
    }
    if (connection.provider) {
        adopted = planner_->resumeApproved(v.attempt, *sessions, true);
        if (!adopted.ok()) return refused();
    }
    startable_ = false;
    std::optional<orch::CompositionBrief> leadBrief = leadBriefFor(roles.value());
    QString rolesNote;
    if (v.approvedRun) {
        if (leadBrief) {
            leadBrief->genre = v.approvedRun->leadGenre;
            leadBrief->durationSeconds = v.approvedRun->leadSeconds;
        }
    } else {  // owner wording, draft
        QStringList names;
        for (const auto& c : orch::aiSongRoleChoices())
            if (std::find(roles.value().begin(), roles.value().end(), c.role) != roles.value().end()) names << qs(c.title);
        rolesNote = tr("The approval of this plan does not say which roles were chosen. These would work on the song: %1.").arg(names.join(QStringLiteral(", ")));
        if (leadBrief)  // the approval doesn't name these two either
            rolesNote += QLatin1Char(' ') + tr("The lead composer takes genre and length from the Brief tab as it is now (genre: %1, length: %2 seconds).")
                                                .arg(leadBrief->genre ? qs(*leadBrief->genre) : tr("not set"))
                                                .arg(leadBrief->durationSeconds.value_or(60.0));
    }
    if (!startRun(adopted.value(), connection, qs(mgl.value()), roles.value(), leadBrief, QString(), trace == composer::PlanRunTrace::Unclear, rolesNote)) {
        refreshAdoptedPlan(false);
        return false;
    }
    return true;
}

std::vector<std::string> AiSongFlow::chosenRoles() const {
    if (approvedRoles_ && (step_ == composer::AiFlowStep::Generate || step_ == composer::AiFlowStep::Approve)) return *approvedRoles_;
    if (chosenRoles_) return *chosenRoles_;
    std::vector<std::string> v;
    for (const auto& c : orch::aiSongRoleChoices())
        if (c.defaultOn) v.push_back(c.role);
    return v;
}

void AiSongFlow::setRoleChosen(const std::string& role, bool on) {
    if (startable_ && approvedRoles_) return;  // MG-3985: approved with the plan
    auto v = chosenRoles();
    for (const auto& c : orch::aiSongRoleChoices())
        if (c.role == role && c.alwaysOn) return;  // the reviewer and the coordinator always run
    const auto it = std::find(v.begin(), v.end(), role);
    if (on && it == v.end()) v.push_back(role);
    if (!on && it != v.end()) v.erase(it);
    chosenRoles_ = std::move(v);
    emit rolesChanged();
}

// MG-5313 (owner wording, draft): in the place of Start generation.
QString AiSongFlow::notOfferedText() const {
    return tr("Start generation isn't offered: part of the song's records can't be read (%1), so nobody can tell whether this plan's generation has already run. "
              "Nothing was sent. Choose File > Compose with AI to look again.").arg(qs(unreadCode_));
}

// MG-3775: the adopted plan's sections and their states, read from the stored records (nothing is sent).
void AiSongFlow::refreshAdoptedPlan(bool showPlan) {
    startable_ = ran_ = unclear_ = false;
    approvedRoles_.reset();
    unreadCode_.clear();
    startSource_.clear();
    startAuthor_.clear();
    approvedAi_.reset();
    planSections_.clear();
    planSectionsNote_.clear();
    if (showPlan) planTextNote_.clear();
    ws::WorkspaceService* svc = song();
    if (svc && (step_ == composer::AiFlowStep::Generate || step_ == composer::AiFlowStep::Approve)) {
        auto snap = composer::flowSnapshot(*svc, branch());
        if (snap.ok() && snap.value().latest && snap.value().latest->adoptedPlan) {
            const orch::PlanAttemptView& v = *snap.value().latest;
            if (v.approvedRun) approvedRoles_ = v.approvedRun->roles;  // MG-3985
            if (v.approvedRun) approvedAi_ = v.approvedRun->asks;      // MG-4844
            startSource_ = v.provenance.source;
            startAuthor_ = v.provenance.model;
            orch::PlanEditor editor(*svc);
            auto loaded = editor.load(*v.adoptedPlan);
            if (!loaded.ok()) {
                planSectionsNote_ = tr("The approved plan could not be read (%1).").arg(qs(loaded.error().code));
            } else {
                const orch::PlanDraft& draft = loaded.value().draft;
                std::optional<orch::SessionView> session;
                bool approved = true;
                if (v.session) {
                    std::unique_ptr<orch::SessionService> own;
                    orch::SessionService* sessions = sessions_ ? sessions_() : nullptr;
                    if (!sessions) {
                        own = std::make_unique<orch::SessionService>(svc->store());
                        sessions = own.get();
                    }
                    // MG-4871: an approved plan whose generation never started offers Start generation (nothing is sent).
                    if (planner_ && !generating_ && !(composer_ && composer_->isRunning())) {
                        // MG-5313: only a generation that asks a model is held back by entries that can be read only in part.
                        const bool byModel = v.provenance.source == orch::kPlanSourceModel;
                        auto unused = planner_->resumeApproved(v.attempt, *sessions, byModel);
                        if (byModel && !unused.ok() && unused.error().code == ws::kPartReadCode) {
                            if (connected_ ? connected_() : static_cast<bool>(provider_)) unreadCode_ = unused.error().code;
                            else unused = planner_->resumeApproved(v.attempt, *sessions, false);
                        }
                        startable_ = unused.ok();
                        ran_ = !unused.ok() && unused.error().code == "orch.llmplan.has_run";
                    }
                    // MG-4871 (judge): a run of this session that was interrupted is resumed, never started again.
                    if ((startable_ || !unreadCode_.empty()) && composer_) {
                        const auto r = composer_->resumeInfo();
                        if (r.available && r.session == qs(v.session->str())) {
                            startable_ = false;
                            unreadCode_.clear();
                        }
                    }
                    if (startable_) {  // N1: a song of an earlier version has no mark of its own
                        const auto trace = runTrace(v);
                        ran_ = trace == composer::PlanRunTrace::Ran;
                        startable_ = !ran_;
                        unclear_ = trace == composer::PlanRunTrace::Unclear;
                    }
                    auto l = sessions->load(*v.session);
                    if (!l.ok()) {
                        planSectionsNote_ = tr("The session of the approved plan could not be read (%1).").arg(qs(l.error().code));
                    } else {
                        session = std::move(l).take();
                        orch::GuidedMode guided(*svc, *sessions);
                        auto st = guided.status(*v.session);
                        approved = st.ok() && st.value().planApproved;
                    }
                }
                if (planSectionsNote_.isEmpty()) planSections_ = composer::planSectionStates(draft, session ? &*session : nullptr, approved);
                if (showPlan) {
                    if (auto text = composer::generationPlanText(v.mgl, draft); text.ok())
                        emit adoptedPlanReady(qs(text.value()), tr("the approved plan"));
                    else planTextNote_ = tr("The approved plan can't be shown: %1").arg(qs(text.error().message));  // MG-3986: said, not dropped
                }
                if (planSectionsNote_.isEmpty()) planSectionsNote_ = unreadCode_.empty() ? planTextNote_ : notOfferedText();
            }
        }
    }
    emit planSectionsChanged();
}

void AiSongFlow::composerUpdated() {
    if (!composer_ || !composer_->isRunning()) refreshAdoptedPlan(false);  // MG-3775: a decision or a finished run changes the states
    if (!composer_ || composer_->isRunning()) return;
    const QString notNoted = noteRun();
    if (!generating_) return;
    generating_ = false;
    GenerationEnd end;
    for (const auto& r : composer_->proposalRows()) end.open += r.approvable ? 1 : 0;
    end.details = composer_->statusText();
    if (const orch::Coordinator* c = composer_->coordinator()) {
        end.status = c->status();
        // MG-3013: whether every role finished, as its own sentence (never folded into "finished"); MG-3517: who did not work.
        const QString roles = qs(orch::roleCompletionText(orch::roleCompletions(c->roleOrder(), c->usage(), c->roleOutcomes(), c->status())));
        if (!end.details.contains(roles)) end.roles = roles;
        end.notRun = qs(orch::songSpecialistsText(orch::songSpecialists(c->roleOrder(), c->usage().skippedRoles, c->usage().startedRoles)));
        // MG-614: how many proposals each role staged (0 included), so the person and research see which roles contributed.
        for (const auto& [role, n] : c->stagedByRole()) end.staged << QStringLiteral("%1 %2").arg(qs(role)).arg(n);
        if (const orch::CompositionState* state = composer_->state())
            for (const auto& s : orch::sectionsWithChanges(state->current()->project.score, c->proposals()))
                end.waiting << tr("%1 (bars %2-%3): %4").arg(qs(s.label)).arg(s.fromBar).arg(s.toBar).arg(s.waiting);
    } else {
        end.status = orch::SessionStatus::Failed;  // a run that left no session did not finish
    }
    setStep(composer::AiFlowStep::Approve);
    setStatus(generationEndText(end) +
              (notNoted.isEmpty() ? QString()  // MG-4871 N2 (owner wording, draft)
                                  : QLatin1Char(' ') + tr("The song could not note that this plan's generation has run: %1. The studio tries again when you choose File > "
                                                          "Compose with AI. If you close the studio before that, it may offer Start generation for this plan again; that "
                                                          "would be a second run.").arg(notNoted)));
}

QString AiSongFlow::generationEndText(const GenerationEnd& end) {
    QString how;
    switch (end.status) {
        case orch::SessionStatus::Completed: how = tr("generation finished"); break;
        case orch::SessionStatus::BudgetExhausted: how = tr("generation is paused at its step limit"); break;
        case orch::SessionStatus::Cancelled: how = tr("generation is paused, it was cancelled"); break;
        case orch::SessionStatus::Failed: how = tr("generation failed"); break;
        case orch::SessionStatus::Idle:
        case orch::SessionStatus::AwaitingApproval: how = tr("generation waits for a decision"); break;
    }
    QString text = tr("Step 5 of 5: %1; %n change(s) wait for your decision in the Session tab. %2", "", end.open).arg(how, end.details);
    if (!end.roles.isEmpty()) text += QLatin1Char(' ') + end.roles;
    if (!end.waiting.isEmpty()) text += tr(" Sections with changes waiting: %1.").arg(end.waiting.join(QStringLiteral(", ")));
    if (!end.staged.isEmpty()) text += tr(" Staged per role: %1.").arg(end.staged.join(QStringLiteral(", ")));
    if (!end.notRun.isEmpty()) text += QLatin1Char(' ') + end.notRun;
    return text;
}

void AiSongFlow::cancel() {
    if (held_) {  // MG-4822: nothing of it was stored, so there is no outcome to record
        const QString who = held_->who;
        dropHeld(QString());
        announceFallback(tr("you cancelled the plan request before it was sent"));
        setStatus(cancelledWaitText(who));
        return;
    }
    if (ask_) cancelled_ = true;  // MG-4749
    if (watcher_->isRunning() && inFlight_) {
        cancelledWait_ = inFlight_->waitBeforeSendMs() > 0;  // MG-4822
        waitNotice_->stop();
        inFlight_->cancel();
        setStatus(cancelledWait_ ? tr("Cancelling the wait; the plan request had not been sent when you cancelled.")
                                 : tr("Cancelling the plan request; its recorded outcome stays unknown until it answers. Nothing is resent."));
    }
    if (generating_ && composer_) composer_->cancel();
}

// ======================================================================= panel

AiSongFlowPanel::AiSongFlowPanel(AiSongFlow* flow, QWidget* parent) : QWidget(parent), flow_(flow) {
    if (!flow_->hasStartAgainPrompter())  // MG-4871
        flow_->setStartAgainPrompter([this](const QString& question) {
            return QMessageBox::question(this, tr("Start generation"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
        });
    auto* lay = new QVBoxLayout(this);
    auto* title = new QLabel(tr("Compose a song with AI: brief, AI plan, plan review, generation through the roles, approval. "
                                "Every step is saved in the song before it is shown."),
                             this);
    title->setWordWrap(true);
    lay->addWidget(title);
    steps_ = new QLabel(this);
    steps_->setObjectName(QStringLiteral("aiSongSteps"));
    steps_->setAccessibleName(tr("Compose with AI steps"));
    steps_->setTextFormat(Qt::PlainText);
    lay->addWidget(steps_);
    answer_ = new AiAnswerBox(this);  // MG-5292: a plan's answer that the song could not store
    lay->addWidget(answer_);
    showUnstoredAnswer(answer_, flow_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("aiSongStatus"));
    status_->setAccessibleName(tr("Compose with AI status"));
    status_->setWordWrap(true);
    status_->setTextFormat(Qt::PlainText);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    lay->addWidget(status_);
    openNetworkMode_ = new NetworkModeButton(this);
    openNetworkMode_->setObjectName(QStringLiteral("aiSongOpenNetworkMode"));
    lay->addWidget(openNetworkMode_, 0, Qt::AlignLeft);
    // MG-3538: how many layers the song gets; the same value as in the Brief tab.
    layersRow_ = new QWidget(this);
    auto* layersLay = new QHBoxLayout(layersRow_);
    layersLay->setContentsMargins(0, 0, 0, 0);
    auto* layersLabel = new QLabel(tr("&Layers:"), layersRow_);
    layers_ = new QSpinBox(layersRow_);
    layers_->setObjectName(QStringLiteral("aiSongLayers"));
    layers_->setAccessibleName(tr("Number of layers of the AI song, drums included"));
    layers_->setAccessibleDescription(tr("How many tracks the AI song has, drums included. Not set: the AI decides."));
    layers_->setRange(orch::kMinSongLayers - 1, orch::kMaxSongLayers);
    layers_->setSpecialValueText(tr("Not set"));
    layersLabel->setBuddy(layers_);
    layersInfo_ = new QLabel(layersRow_);
    layersInfo_->setObjectName(QStringLiteral("aiSongLayersInfo"));
    layersInfo_->setAccessibleName(tr("Limits and cost of the plan"));
    layersInfo_->setWordWrap(true);
    layersInfo_->setTextFormat(Qt::PlainText);
    layersLay->addWidget(layersLabel);
    layersLay->addWidget(layers_);
    layersLay->addWidget(layersInfo_, 1);
    lay->addWidget(layersRow_);
    connect(layers_, &QSpinBox::valueChanged, this, [this](int value) {
        flow_->chooseLayers(value >= orch::kMinSongLayers ? value : 0);
        refreshLayers();
    });
    // MG-3985: which plan Approve uses (shown at plan review only).
    reviewLine_ = new QLabel(this);
    reviewLine_->setObjectName(QStringLiteral("aiSongReviewLine"));
    reviewLine_->setAccessibleName(tr("Plan that Approve uses"));
    reviewLine_->setWordWrap(true);
    reviewLine_->setTextFormat(Qt::PlainText);
    lay->addWidget(reviewLine_);
    unusedLine_ = new QLabel(this);
    unusedLine_->setObjectName(QStringLiteral("aiSongUnusedLine"));
    unusedLine_->setAccessibleName(tr("Changes that this song will not use"));
    unusedLine_->setWordWrap(true);
    unusedLine_->setTextFormat(Qt::PlainText);
    lay->addWidget(unusedLine_);
    connect(flow_, &AiSongFlow::reviewChanged, this, [this] { refreshReviewLine(); });
    // MG-1280: the per-field plan value choices (shown at plan review only).
    choices_ = new QWidget(this);
    choices_->setObjectName(QStringLiteral("aiSongPlanValueChoices"));
    choices_->setAccessibleName(tr("Plan values that differ from the brief"));
    auto* choiceLay = new QVBoxLayout(choices_);
    choiceLay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(choices_);
    // MG-1589: one choice per role profile (shown at plan review): which roles generate the song.
    roles_ = new QWidget(this);
    roles_->setObjectName(QStringLiteral("aiSongRoleChoices"));
    roles_->setAccessibleName(tr("Roles that generate the song"));
    auto* rolesLay = new QGridLayout(roles_);
    rolesLay->setContentsMargins(0, 0, 0, 0);
    rolesTitle_ = new QLabel(roles_);
    rolesTitle_->setObjectName(QStringLiteral("aiSongRolesTitle"));
    rolesTitle_->setWordWrap(true);
    rolesLay->addWidget(rolesTitle_, 0, 0, 1, 4);
    int idx = 0;
    for (const auto& c : orch::aiSongRoleChoices()) {
        auto* box = new QCheckBox(qs(c.title), roles_);
        box->setObjectName(QStringLiteral("roleChoice_") + qs(c.role));
        box->setEnabled(!c.alwaysOn);
        box->setToolTip(c.alwaysOn ? tr("%1 always runs.").arg(qs(c.title)) : tr("Let the %1 work on the song.").arg(qs(c.title)));
        const std::string role = c.role;
        connect(box, &QCheckBox::toggled, this, [this, role, box](bool on) {
            flow_->setRoleChosen(role, on);
            box->setAccessibleName(box->text() + (on ? tr(": on") : tr(": off")));
        });
        rolesLay->addWidget(box, 1 + idx / 4, idx % 4);
        roleBoxes_.push_back(box);
        ++idx;
    }
    lay->addWidget(roles_);
    connect(flow_, &AiSongFlow::stepChanged, this, [this] { refreshRoles(); });
    connect(flow_, &AiSongFlow::planValueChoicesChanged, this, [this] { refreshRoles(); });
    connect(flow_, &AiSongFlow::rolesChanged, this, [this] { refreshRoles(); });
    connect(flow_, &AiSongFlow::planSectionsChanged, this, [this] {  // MG-3985, MG-4844: Start generation is offered or not
        refreshRoles();
        refreshGoesTo();
    });
    connect(flow_, &AiSongFlow::statusChanged, this, [this] { refreshRoles(); });
    // MG-3775: the adopted plan's sections and where each stands (generate and approve only).
    sections_ = new QListWidget(this);
    sections_->setObjectName(QStringLiteral("aiSongPlanSections"));
    sections_->setAccessibleName(tr("Plan sections"));
    sections_->setAccessibleDescription(tr("Each section of the approved plan with its bars and where it stands."));
    sections_->setSelectionMode(QAbstractItemView::NoSelection);
    sections_->setMaximumHeight(140);
    lay->addWidget(sections_);
    connect(flow_, &AiSongFlow::planSectionsChanged, this, [this] { refreshSections(); });
    goesTo_ = new QLabel(this);
    goesTo_->setObjectName(QStringLiteral("aiSongRolesGoTo"));
    goesTo_->setAccessibleName(tr("The AI that the roles ask"));
    goesTo_->setTextFormat(Qt::PlainText);
    goesTo_->setWordWrap(true);
    lay->addWidget(goesTo_);
    auto* row = new QHBoxLayout;
    primary_ = new QPushButton(this);
    primary_->setObjectName(QStringLiteral("aiSongPrimary"));
    offline_ = new QPushButton(tr("Continue offline"), this);
    offline_->setObjectName(QStringLiteral("aiSongOffline"));
    offline_->setAccessibleName(tr("Continue offline with the built-in planner"));
    newPlan_ = new QPushButton(tr("Ask for a new plan"), this);
    newPlan_->setObjectName(QStringLiteral("aiSongNewPlan"));
    newPlan_->setAccessibleName(tr("Ask the AI for a new plan instead of this one"));
    retry_ = new QPushButton(tr("Retry this step"), this);
    retry_->setObjectName(QStringLiteral("aiSongRetry"));
    retry_->setAccessibleName(tr("Retry the rate-limited plan request"));
    refused_ = new QPushButton(tr("Show refused plan"), this);
    refused_->setObjectName(QStringLiteral("aiSongRefused"));
    refused_->setAccessibleName(tr("Show the refused plan and its reasons to repair it locally"));
    auto* cancel = new QPushButton(tr("Cancel step"), this);
    cancel->setObjectName(QStringLiteral("aiSongCancel"));
    cancel->setAccessibleName(tr("Cancel the running step"));
    row->addWidget(primary_);
    row->addWidget(newPlan_);
    row->addWidget(retry_);
    row->addWidget(offline_);
    row->addWidget(refused_);
    row->addWidget(cancel);
    row->addStretch(1);
    lay->addLayout(row);
    lay->addStretch(1);
    connect(primary_, &QPushButton::clicked, this, [this] { (void)triggerPrimary(); });
    connect(offline_, &QPushButton::clicked, flow_, [this] { (void)flow_->continueOffline(); });
    connect(retry_, &QPushButton::clicked, flow_, [this] { (void)flow_->retryPlanStep(); });
    connect(newPlan_, &QPushButton::clicked, flow_, [this] { (void)flow_->askForPlan(); });
    connect(refused_, &QPushButton::clicked, this, [this] { (void)openRefusedPlan(); });
    connect(cancel, &QPushButton::clicked, flow_, &AiSongFlow::cancel);
    connect(flow_, &AiSongFlow::stepChanged, this, [this] { refresh(); });
    connect(flow_, &AiSongFlow::statusChanged, this, [this] { refresh(); });
    connect(flow_, &AiSongFlow::fallbackRequired, this, [this] { refresh(); });
    connect(flow_, &AiSongFlow::planValueChoicesChanged, this, [this] { refreshChoices(); });
    connect(flow_, &AiSongFlow::stepChanged, this, [this] { refreshChoices(); });
    refresh();
    refreshChoices();
    refreshRoles();
    refreshSections();
}

// MG-3775: one row per section, "<label>: bars <from>-<to> - <state>"; the reason when the records cannot be read.
void AiSongFlowPanel::refreshSections() {
    sections_->clear();
    for (const auto& r : flow_->planSections())
        sections_->addItem(tr("%1: bars %2-%3 - %4").arg(qs(r.label)).arg(r.fromBar).arg(r.toBar).arg(qs(r.state)));
    if (!flow_->planSectionsNote().isEmpty()) sections_->addItem(flow_->planSectionsNote());
    sections_->setVisible(sections_->count() > 0);
}

void AiSongFlowPanel::showConnection() {
    flow_->nameThePlansAi(false);
    refresh();
}

void AiSongFlowPanel::refreshGoesTo() {
    // A page out of sight names nothing yet: the AI may change before the person comes to it.
    const QString plan = isVisible() ? flow_->planGoesTo() : QString();
    goesTo_->setText(plan.isEmpty() ? flow_->rolesGoTo() : plan);
    const QString what = plan.isEmpty() ? tr("The AI that the roles ask") : tr("The AI that is asked for the plan");
    // The spoken name holds the shown text too, so a screen reader hears which AI it is (accessibility rule label.hidden).
    goesTo_->setAccessibleName(goesTo_->text().isEmpty() ? what : what + QStringLiteral(": ") + goesTo_->text());
    goesTo_->setVisible(!goesTo_->text().isEmpty());
}

void AiSongFlowPanel::refreshRoles() {
    const auto chosen = flow_->chosenRoles();
    const auto choices = orch::aiSongRoleChoices();
    // MG-3985: beside Start generation the page shows the roles of the approval, or asks for them when it names none.
    const bool atStart = flow_->step() == composer::AiFlowStep::Generate && flow_->canStartGeneration();
    rolesTitle_->setText(!atStart ? tr("Roles that work on the song (the reviewer and the coordinator always run):")
                         : flow_->rolesUnknown()
                             ? tr("The approval of this plan does not say which roles were chosen. Check them before you start (the reviewer and the coordinator always run):")
                             : tr("Roles that you approved with this plan (the reviewer and the coordinator always run):"));
    for (std::size_t i = 0; i < roleBoxes_.size() && i < choices.size(); ++i) {
        const bool on = choices[i].alwaysOn || std::find(chosen.begin(), chosen.end(), choices[i].role) != chosen.end();
        const QSignalBlocker quiet(roleBoxes_[i]);
        roleBoxes_[i]->setChecked(on);
        roleBoxes_[i]->setEnabled(!choices[i].alwaysOn && !(atStart && !flow_->rolesUnknown()));
        roleBoxes_[i]->setAccessibleName(roleBoxes_[i]->text() + (on ? tr(": on") : tr(": off")));
    }
    roles_->setVisible(flow_->step() == composer::AiFlowStep::Review || atStart);
}

void AiSongFlowPanel::refreshChoices() {
    const auto conflicts = flow_->planValueConflicts();
    QString key = flow_->attempt();
    for (const auto& d : conflicts) key += QLatin1Char('|') + qs(d.field) + QLatin1Char('=') + qs(d.plan);
    if (key == choicesKey_ && choiceBoxes_.size() == conflicts.size()) {
        const auto accepted = flow_->acceptedPlanValues();
        for (std::size_t i = 0; i < conflicts.size(); ++i)
            choiceBoxes_[i]->setChecked(std::find(accepted.begin(), accepted.end(), conflicts[i].field) != accepted.end());
        choices_->setVisible(!conflicts.empty());
        return;
    }
    choicesKey_ = key;
    for (auto* b : choiceBoxes_) delete b;
    choiceBoxes_.clear();
    for (const auto& d : conflicts) {
        // Both values in the text (not colour alone); reachable with Tab, toggled with Space.
        auto* box = new QCheckBox(tr("Use the plan's %1 (plan %2, brief %3)").arg(qs(d.field), qs(d.plan), qs(d.brief)), choices_);
        // One literal name per conflict field (the GUI inventory reads literal object names only).
        if (d.field == orch::kDivergenceTempo) box->setObjectName(QStringLiteral("planValueChoice_tempo"));
        else if (d.field == orch::kDivergenceKey) box->setObjectName(QStringLiteral("planValueChoice_key"));  // MG-3988
        else box->setObjectName(QStringLiteral("planValueChoice_meter"));
        box->setAccessibleName(box->text());
        const std::string field = d.field;
        const auto accepted = flow_->acceptedPlanValues();
        box->setChecked(std::find(accepted.begin(), accepted.end(), field) != accepted.end());
        connect(box, &QCheckBox::toggled, flow_, [this, field](bool on) { flow_->setUsePlanValue(field, on); });
        choices_->layout()->addWidget(box);
        choiceBoxes_.push_back(box);
    }
    choices_->setVisible(!conflicts.empty());
}

void AiSongFlowPanel::refreshReviewLine() {
    const QString line = flow_->reviewLine();
    reviewLine_->setText(line);
    reviewLine_->setVisible(!line.isEmpty());
    const QString unused = flow_->unusedLine();
    unusedLine_->setText(unused);
    unusedLine_->setVisible(!unused.isEmpty());
}

void AiSongFlowPanel::refreshLayers() {
    const int chosen = flow_->layers();
    const QSignalBlocker quiet(layers_);
    layers_->setValue(chosen == 0 ? layers_->minimum() : chosen);
    layersInfo_->setText(flow_->layerLimits());
    const auto step = flow_->step();
    layersRow_->setVisible(step == composer::AiFlowStep::Brief || step == composer::AiFlowStep::Plan);
    layers_->setEnabled(!flow_->isBusy());
}

void AiSongFlowPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (!e->spontaneous()) flow_->nameThePlansAi(true);  // MG-4844: not when the window comes back from the taskbar
    refresh();  // a fallback announced while the tab was hidden counts as shown only now
}

RefusedPlanDialog* AiSongFlowPanel::openRefusedPlan() {
    if (!flow_->hasRefusedPlan()) return nullptr;
    if (!dialog_) dialog_ = new RefusedPlanDialog(flow_, this);
    dialog_->reload();
    dialog_->show();
    dialog_->raise();
    dialog_->activateWindow();
    return dialog_;
}

bool AiSongFlowPanel::triggerPrimary() {
    switch (flow_->step()) {
        case composer::AiFlowStep::Brief:
        case composer::AiFlowStep::Plan: return flow_->askForPlan();
        case composer::AiFlowStep::Review: return flow_->approvePlan();
        case composer::AiFlowStep::Generate:
            if (flow_->canStartGeneration()) return flow_->startGeneration();  // MG-4871
            return flow_->begin();
        case composer::AiFlowStep::Approve: return flow_->begin();
    }
    return false;
}

void AiSongFlowPanel::refresh() {
    const int current = composer::aiFlowStepNumber(flow_->step());
    QStringList lines;
    for (int i = 0; i < composer::kAiFlowStepCount; ++i) {
        const auto s = static_cast<composer::AiFlowStep>(i);
        const int n = i + 1;
        const QString state = n < current ? tr("done") : n == current ? tr("current step") : tr("to do");
        lines << tr("%1. %2 - %3").arg(n).arg(qs(composer::aiFlowStepLabel(s)), state);
    }
    steps_->setText(lines.join(QLatin1Char('\n')));
    status_->setText(flow_->statusText());
    refreshGoesTo();
    openNetworkMode_->follow(status_->text());
    switch (flow_->step()) {
        case composer::AiFlowStep::Brief:
        case composer::AiFlowStep::Plan: primary_->setText(tr("Ask AI for a plan")); break;
        case composer::AiFlowStep::Review: primary_->setText(tr("Approve plan and generate")); break;
        case composer::AiFlowStep::Generate:
            primary_->setText(flow_->canStartGeneration() ? tr("Start generation") : tr("Show progress"));  // MG-4871 (owner wording, draft)
            break;
        case composer::AiFlowStep::Approve: primary_->setText(tr("Show the changes")); break;
    }
    refreshLayers();
    refreshReviewLine();
    primary_->setAccessibleName(primary_->text());
    primary_->setEnabled(!flow_->isBusy());
    // MG-1982: the status line advises a new plan, so the step offers one. Nothing is asked until the button is pressed.
    const auto& plan = flow_->proposal();
    newPlan_->setVisible(flow_->step() == composer::AiFlowStep::Review && plan && mgl::countsApart(plan->flags));
    newPlan_->setEnabled(!flow_->isBusy());
    offline_->setVisible(flow_->fallbackAnnounced());
    retry_->setVisible(flow_->retryAvailable());  // MG-1316
    refused_->setVisible(flow_->hasRefusedPlan() && flow_->step() == composer::AiFlowStep::Plan);
    // The status line above is the announcement; it counts as shown once this panel is on screen.
    if (flow_->fallbackAnnounced() && isVisible()) flow_->noteFallbackShown();
}

}  // namespace mg::gui
