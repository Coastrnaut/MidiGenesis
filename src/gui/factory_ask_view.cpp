// MG-3665: the "ask for N songs" view (see factory_ask_view.h).
#include "factory_ask_view.h"

#include <QCoreApplication>
#include <ctime>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "accessible_alerts.h"
#include "ai_connection_wiring.h"
#include "ai_verb_transport.h"
#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "network_mode_link.h"

namespace mg::gui {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {
std::function<FactoryAskView*(QWidget*)>& panelHook() {
    static std::function<FactoryAskView*(QWidget*)> hook;
    return hook;
}
std::function<std::optional<FactoryAskView::Env>(QWidget*)>& envSource() {
    static std::function<std::optional<FactoryAskView::Env>(QWidget*)> source;
    return source;
}
QString osUserName() {
    for (const char* name : {"USERNAME", "USER"})
        if (const auto v = platform::getEnv(name); v && !v->empty()) return QString::fromStdString(*v);
    return QStringLiteral("person");
}
}  // namespace

FactoryAskView::FactoryAskView(Env env, QWidget* parent) : QDialog(parent), env_(std::move(env)) {
    setObjectName(QStringLiteral("factoryAskView"));
    setWindowTitle(tr("Make a batch of songs"));
    if (env_.author.isEmpty()) env_.author = osUserName();
    hold_.setFlagFile(env_.flagFile);
    auto* lay = new QVBoxLayout(this);
    plan_label_ = new QLabel(this);
    plan_label_->setObjectName(QStringLiteral("factoryAskPlan"));
    plan_label_->setWordWrap(true);
    plan_label_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    lay->addWidget(plan_label_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("factoryAskStatus"));
    status_->setWordWrap(true);
    status_->setAccessibleName(tr("Batch status"));
    lay->addWidget(status_);
    openNetworkMode_ = new NetworkModeButton(this);
    openNetworkMode_->setObjectName(QStringLiteral("factoryAskOpenNetworkMode"));
    lay->addWidget(openNetworkMode_, 0, Qt::AlignLeft);
    songs_ = new QListWidget(this);
    songs_->setObjectName(QStringLiteral("factoryAskSongs"));
    songs_->setAccessibleName(tr("Songs of this batch"));
    lay->addWidget(songs_, 1);
    auto* row = new QHBoxLayout;
    auto button = [&](const char* name, const QString& text, const QString& access) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(QString::fromLatin1(name));
        b->setAccessibleName(access);
        b->setAutoDefault(false);
        b->setDefault(false);  // FR-013: Approve, Release, Pause and Stop are never the default button
        row->addWidget(b);
        return b;
    };
    approve_ = button("factoryAskApprove", tr("&Approve"), tr("Approve this plan once and make the pilot songs"));
    release_ = button("factoryAskRelease", tr("R&elease"), tr("Release the rest of the batch"));
    pause_ = button("factoryAskPause", tr("&Pause"), tr("Pause the batch"));
    stop_ = button("factoryAskStop", tr("S&top"), tr("Stop the batch"));
    open_ = button("factoryAskOpen", tr("&Open song"), tr("Open the selected song as a new song"));
    close_ = button("factoryAskClose", tr("&Close"), tr("Close; before Approve nothing is sent"));
    lay->addLayout(row);
    for (QPushButton* b : {approve_, release_, pause_, stop_, open_}) b->setEnabled(false);
    connect(approve_, &QPushButton::clicked, this, [this] { (void)approve(); });
    connect(release_, &QPushButton::clicked, this, [this] { (void)release(); });
    connect(pause_, &QPushButton::clicked, this, [this] { (void)(state_ == QLatin1String("running") || state_ == QLatin1String("waiting_for_release") ? pause() : resume()); });
    connect(stop_, &QPushButton::clicked, this, [this] { (void)stop(); });
    connect(open_, &QPushButton::clicked, this, [this] {
        if (auto* item = songs_->currentItem()) (void)openDelivered(item->data(Qt::UserRole).toInt());
    });
    connect(songs_, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) {
        open_->setEnabled(item && item->data(Qt::UserRole + 1).toBool());
    });
    connect(close_, &QPushButton::clicked, this, &FactoryAskView::reject);
    connect(&worker_, &QFutureWatcher<Result<fac::RunResult>>::finished, this, &FactoryAskView::finishStep);
}

FactoryAskView::~FactoryAskView() {
    if (worker_.isRunning()) {  // the window goes away mid-run: the runner stops between sends (never mid-send)
        // MG-4852: the request in memory holds whatever the folder does; the wait is for the songs already started only.
        if (!hold_.pauseAsked()) (void)hold_.askStop();  // MG-4850 (ruling 325): a Pause stays a Pause
        worker_.waitForFinished();
    }
}

std::int64_t FactoryAskView::now() const {
    return env_.clock ? env_.clock() : static_cast<std::int64_t>(QDateTime::currentSecsSinceEpoch());
}

void FactoryAskView::setStatus(const QString& text) {
    status_->setText(text);
    openNetworkMode_->follow(text);
}

void FactoryAskView::showError(const QString& code, const QString& message) {
    setStatus(tr("[%1] %2").arg(code, message));
    announce(this, AlertLevel::Assertive, status_->text());  // MG-4866
}

bool FactoryAskView::plan(const mg::ai::BatchRequest& request) {
    if (plan_) {
        showError(QStringLiteral("factory.ask.planned"), tr("this view already holds a plan; a new request opens a new view"));
        return false;
    }
    if (!env_.arm) {
        showError(QStringLiteral("factory.route_unavailable"), tr("no AI is chosen for the batch; nothing was planned"));
        return false;
    }
    auto arm = env_.arm();
    if (!arm.ok()) {
        showError(QString::fromStdString(arm.error().code), QString::fromStdString(arm.error().message));
        return false;
    }
    const std::int64_t t = now();
    const fs::path dir = pathFromUtf8(env_.runsFolder.toStdString()) / mg::ai::runFolderName(t, request.profile, request.count);
    auto p = mg::factory::planAsk(request, arm.value(), dir, static_cast<std::uint64_t>(t));
    if (!p.ok()) {
        showError(QString::fromStdString(p.error().code), QString::fromStdString(p.error().message));
        return false;
    }
    plan_ = p.value();
    arm_ = arm.value();
    run_ = dir;
    hold_.useFolder(run_);
    const auto& a = *arm_;
    QStringList lines;
    lines << tr("Songs: %1 (%2)").arg(request.count).arg(QString::fromStdString(request.profile));
    if (!request.note.empty()) lines << tr("Your other words, on every brief: \"%1\"").arg(QString::fromStdString(request.note));
    lines << (plan_->releaseStep ? tr("Pilot: %1 songs first; the other %2 wait for Release").arg(plan_->pilot).arg(request.count - plan_->pilot)
                                 : tr("Pilot: all %1 songs (no Release step)").arg(plan_->pilot));
    lines << tr("Prompt sheet: %1").arg(QString::fromStdString(a.sheet));
    lines << tr("Private parts: a song batch sends no part of the open song");  // MG-4341
    lines << tr("AI: %1 %2%3").arg(QString::fromStdString(a.route), QString::fromStdString(a.model),
                                   a.cliVersion.empty() ? QString() : tr(" (Claude Code %1)").arg(QString::fromStdString(a.cliVersion)));
    lines << tr("Arm label: %1").arg(QString::fromStdString(a.label));
    lines << tr("Songs made at once: %1").arg(fac::kDefaultJobs);
    if (a.route == "cli")
        lines << tr("Guard: pauses at %1% of the five-hour window, stops at %2% of the week; your usage is read before every send")
                     .arg(a.pauseLimit)
                     .arg(mg::ai::kCliWeeklyStopPercent);
    lines << tr("Worst case: %1 sends of at most %2 output tokens each").arg(request.count).arg(a.maxTokens);
    lines << tr(fac::kRestartCostText);  // MG-4397
    if (const std::string w = fac::continuationWarning(a); !w.empty()) lines << tr("Warning: %1").arg(QString::fromStdString(w));  // MG-3912
    lines << tr("Plan sha256: %1").arg(QString::fromStdString(plan_->planSha256));
    lines << tr("Run folder: %1").arg(QDir::toNativeSeparators(QString::fromStdString(pathToUtf8(run_))));
    plan_label_->setText(lines.join(QLatin1Char('\n')));
    state_ = QStringLiteral("planned");
    setStatus(tr("Nothing has been sent. Approve once to make the pilot songs."));
    approve_->setEnabled(true);
    refreshSongs();
    return true;
}

namespace {
// MG-4369 FR-013: the program that approves and runs the batch, as the Run page and the command line name it. An unreadable
// file gives "", which never matches a consent, so the person is asked again.
std::string thisProgramSha256() {
    return mg::envelope::programSha256(pathFromUtf8(QCoreApplication::applicationFilePath().toStdString()));
}
}  // namespace

bool FactoryAskView::approve() {
    if (!plan_ || approved_ || running()) return false;
    if (auto st = fac::writeConsent(run_, plan_->planSha256, now(), thisProgramSha256(), env_.consentStore); !st.ok()) {
        showError(QString::fromStdString(st.error().code), QString::fromStdString(st.error().message));
        return false;
    }
    approved_ = true;
    approve_->setEnabled(false);
    runStep();
    return true;
}

bool FactoryAskView::release() {
    if (!approved_ || running() || state_ != QLatin1String("waiting_for_release")) return false;
    if (auto st = fac::releaseRun(run_, env_.author.toStdString(), now()); !st.ok()) {
        showError(QString::fromStdString(st.error().code), QString::fromStdString(st.error().message));
        return false;
    }
    release_->setEnabled(false);
    runStep();
    return true;
}

// MG-4852: the request holds first, the window says so, and only then the file is written, which can take long on a slow folder.
bool FactoryAskView::pause() {
    if (!approved_) return false;
    const auto show = [this] { running() ? showWaiting() : showHeld(); };
    if (!running() && state_ == QLatin1String("waiting_for_release")) state_ = QStringLiteral("paused");
    (void)hold_.askPause([this, show] {
        show();
        status_->repaint();
    });
    show();  // again, with the reason when the file could not be written
    sayHeld();
    emit batchChanged();
    return true;
}

bool FactoryAskView::resume() {
    if (!approved_ || running()) return false;
    if (auto st = hold_.clear(true); !st.ok()) {  // MG-4852: never a Resume that does nothing
        QString why = QString::fromStdString(st.error().message);
        why[0] = why.at(0).toUpper();
        showError(QString::fromStdString(st.error().code),
                  tr("%1. The batch stays held; nothing more was sent. Close the program that uses the file, then press Resume again.").arg(why));
        return false;
    }
    runStep();
    return true;
}

bool FactoryAskView::stop() {
    if (!approved_) return false;
    const auto show = [this] { running() ? showWaiting() : showHeld(); };
    if (!running() && state_ != QLatin1String("done")) state_ = QStringLiteral("stopped");
    (void)hold_.askStop([this, show] {
        show();
        status_->repaint();
    });
    show();
    sayHeld();
    emit batchChanged();
    return true;
}

// MG-4866: a press that changes nothing is said at once; a hold between two steps too. While songs are on their way,
// finishStep() says how the step ended.
void FactoryAskView::sayHeld() {
    const bool failed = !hold_.note().isEmpty();
    if (failed || !running()) announce(this, failed ? AlertLevel::Assertive : AlertLevel::Polite, status_->text());
}

QString FactoryAskView::heldText() const {
    return hold_.stopAsked() ? tr("The batch is stopped. No further song is sent until you press Resume.")
         : hold_.pausedBySessionEnd() ? FactoryRunHold::sessionEndText(tr("Resume"))
                                      : tr("The batch is paused. No further song is sent until you press Resume.");
}

QString FactoryAskView::lastMomentText() const {
    const QString text = heldBackText(run_, batchLeft(run_, 0).heldBack);
    return text.isEmpty() ? text : QLatin1Char('\n') + text;
}

void FactoryAskView::showHeld() {
    updateButtons();
    showAsked(heldText() + lastMomentText());
}

void FactoryAskView::showWaiting() {
    showAsked((hold_.stopAsked()              ? tr("Stop asked. No further song is sent until you press Resume.")
               : hold_.pausedBySessionEnd() ? FactoryRunHold::sessionEndText(tr("Resume"))
                                            : tr("Pause asked. No further song is sent until you press Resume.")) +
              QLatin1Char(' ') + hold_.waitsFor());
}

void FactoryAskView::showAsked(const QString& text) {
    const QString why = hold_.note();
    setStatus(why.isEmpty() ? text : text + QLatin1Char('\n') + why);
}

void FactoryAskView::updateButtons() {
    const bool going = state_ == QLatin1String("running"), paused = state_ == QLatin1String("paused"),
               stopped = state_ == QLatin1String("stopped"), waiting = state_ == QLatin1String("waiting_for_release");
    if (going) stopShown_ = false;
    else if (stopped && hold_.stopAsked()) stopShown_ = true;
    const bool waits = !going && waitsForPerson();  // MG-4850 (ruling 347): also after a refused start or a login that ended
    const bool resumes = paused || stopped || (waits && !waiting);
    release_->setEnabled(waiting);
    pause_->setText(resumes ? tr("Res&ume") : tr("&Pause"));
    pause_->setAccessibleName(resumes ? tr("Resume the batch") : tr("Pause the batch"));
    pause_->setEnabled(going || resumes);
    stop_->setEnabled(going || paused || waiting || waits || (stopped && !askedNote().isEmpty()));  // "Try Stop again" can be done
}

bool FactoryAskView::waitsForPerson() const {
    if (running() || !unfinished() || stopAsked()) return false;
    const BatchLeft l = left();
    return !l.known || l.waiting + l.later + l.heldBack > 0;
}

BatchLeft FactoryAskView::left() const {
    BatchLeft l = batchLeft(run_, hold_.control()->going);
    l.held = hold_.pauseAsked();
    l.idle = !running();
    l.resumeFirst = l.held || (l.idle && state_ != QLatin1String("waiting_for_release"));
    return l;
}

QString FactoryAskView::stateWords() const {
    if (running()) return QString();
    if (state_ == QLatin1String("waiting_for_release")) return tr("waits for Release");
    if (state_ == QLatin1String("paused")) return tr("paused");
    if (state_ == QLatin1String("stopped")) return tr("stopped");
    return state_ == QLatin1String("done") ? tr("done") : tr("not finished");
}

void FactoryAskView::reject() {
    if (running() && !stopAsked()) {
        const BatchCloseAnswer answer = askBatchClose(this, {left()}, false);
        if (answer == BatchCloseAnswer::Back) return;
        // The run may have ended while the question was open; then nothing is left to stop.
        if (answer == BatchCloseAnswer::StopAfterCurrent && running()) {
            (void)stop();
            if (!askedNote().isEmpty()) return;  // MG-4852: it holds in this studio only; the reason stays readable
        }
    }
    QDialog::reject();
}

void FactoryAskView::renew() {
    if (!approved_ || running()) return;
    if (state_ == QLatin1String("stopped") && stopShown_ && !stopAsked()) {
        state_ = QStringLiteral("paused");  // nothing goes on by itself; Resume and Stop are both there
        stopShown_ = false;
        setStatus(tr("Continue was pressed on the Run page, so the batch is no longer stopped. No song is sent from this window until you press Resume.") +
                  lastMomentText());
    }
    updateButtons();
    refreshSongs();
}

void FactoryAskView::showEvent(QShowEvent* e) {
    QDialog::showEvent(e);
    renew();
    emit batchChanged();
}

void FactoryAskView::hideEvent(QHideEvent* e) {
    QDialog::hideEvent(e);
    emit batchChanged();
}

void FactoryAskView::runStep() {
    fac::RunOptions ro;
    ro.planVersion = fac::kPlanVersionArgv;  // MG-4574: the Ask view plans its own new pool (a planned folder keeps its version)
    ro.runDir = run_;
    ro.control = hold_.control();  // MG-4852: Stop and Pause hold without their files too
    ro.programSha256 = thisProgramSha256();  // MG-4369: a consent of another program no longer covers the batch
    ro.attended = true;
    ro.consentStore = env_.consentStore;  // MG-4365: a withdrawal, here or in another program, ends the batch before its next song
    ro.clock = env_.clock;
    const auto kept = [run = run_](std::optional<mg::ai::UsageReading> r) {
        if (r) (void)fac::writeUsage(run, r->fiveHourPercent, r->weeklyPercent, r->readAt, r->fiveHourReported, r->weeklyReported);  // MG-3770
        return r;
    };
    if (env_.usage) ro.usage = [usage = env_.usage, kept] { return kept(usage()); };  // MG-3662: before every send, kept as the run's usage.json
    if (env_.usageFull) ro.usageFull = [full = env_.usageFull, kept](std::int64_t notBefore) { return kept(full(notBefore)); };  // MG-4573
    ro.usageFromReply = env_.usageFromReply;  // MG-3929 FR-014: as the command line's --auto-usage does
    // FR-006: each song's outcome is listed as it arrives (the runner prints one line per finished attempt, after its
    // record; the refresh runs on the GUI thread).
    QPointer<FactoryAskView> self(this);
    ro.print = [self](const std::string&) {
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self] {
            if (!self) return;
            self->refreshSongs();
            if (self->running() && (self->hold_.stopAsked() || self->hold_.pauseAsked())) self->showWaiting();  // MG-4852: the count goes down
            emit self->batchChanged();
        }, Qt::QueuedConnection);
    };
    ro.onWaiting = [self](const std::string& line) {  // MG-5245 FR-019
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, line] {
            if (!self || !self->running() || self->hold_.stopAsked() || self->hold_.pauseAsked()) return;
            self->setStatus(line.empty() ? tr("Making songs...") : QString::fromStdString(line));
        }, Qt::QueuedConnection);
    };
    setStatus(tr("Making songs..."));
    state_ = QStringLiteral("running");  // MG-4852: a resumed batch can be paused again
    updateButtons();
    endTold_ = false;
    worker_.setFuture(QtConcurrent::run([arm = *arm_, cells = plan_->cells, sha = plan_->poolSha256, resolve = env_.resolve, ro] {
        return fac::runFactory(arm, cells, sha, resolve, ro);
    }));
    emit batchChanged();
}

// MG-4866: pilot songs with no reply: refused, failed, cut off or with no known outcome. A held song has arrived.
int FactoryAskView::pilotMissing() const {
    const auto states = fac::cellStates(run_);
    int missing = 0;
    for (std::size_t i = 0; states.ok() && i < states.value().size() && static_cast<int>(i) < plan_->pilot; ++i)
        if (const std::string& s = states.value()[i].state; s != "replied" && s != "held") ++missing;
    return missing;
}

void FactoryAskView::finishStep() {
    endTold_ = true;
    const auto res = worker_.result();
    if (!res.ok()) {
        code_ = QString::fromStdString(res.error().code);
        // MG-4227, MG-4279: Offline and "Local only" only pause the batch; Resume goes on with it once the mode allows it.
        state_ = fac::networkHolds(res.error().code) ? QStringLiteral("paused") : QStringLiteral("refused");
        showError(code_, QString::fromStdString(res.error().message));
        if (hold_.stopAsked()) {  // MG-4850: Stop came while this start was still being checked; Resume must be there, as the words say
            state_ = QStringLiteral("stopped");
            showAsked(status_->text() + QLatin1Char('\n') + heldText());
        }
    } else {
        const auto& r = res.value();
        state_ = QString::fromStdString(r.state);
        code_ = QString::fromStdString(r.code);
        sendsTotal_ += r.sends;
        QString text;
        const int missing = r.state == "waiting_for_release" ? pilotMissing() : 0;
        // MG-4852: asked while the last songs of the pilot were in flight, so the runner had no song left to hold; or Stop was asked
        // after the runner had already ended the round for a Pause or a limit. Stop wins, in the state and in the code.
        const bool stopWins = hold_.stopAsked() && (r.state == "waiting_for_release" || r.state == "paused");
        if (stopWins || (hold_.pauseAsked() && r.state == "waiting_for_release")) {
            state_ = stopWins ? QStringLiteral("stopped") : QStringLiteral("paused");
            code_ = QString::fromLatin1(hold_.heldCode());
            text = heldText();
        } else if (missing > 0) {  // MG-4866: a pilot song that was refused or failed counts as run
            text = tr("The pilot has ended, but %1 of its %2 songs did not arrive. Look at the list before you press Release. Nothing more is "
                      "sent until then.").arg(missing).arg(plan_->pilot);
        } else if (r.state == "waiting_for_release")
            text = tr("The pilot is done: listen to it, then Release the rest (nothing more is sent until then).");
        else if (r.state == "done")
            text = tr("All songs are done.");
        else if ((r.state == "stopped" && hold_.stopAsked() && !lastMomentText().isEmpty()) ||
                 (r.state == "paused" && hold_.pausedBySessionEnd() && code_.startsWith(QLatin1String("factory.pause_"))))
            text = heldText();  // what follows, or who paused it, says more than the runner's words for the command line
        else
            text = tr("The batch is %1%2%3").arg(state_, code_.isEmpty() ? QString() : QStringLiteral(" [%1]").arg(code_),
                                                 r.message.empty() ? QString() : QStringLiteral(": ") + QString::fromStdString(r.message));
        if (auto c = fac::completion(run_); c.ok()) text += QLatin1Char('\n') + QString::fromStdString(fac::completionLine(c.value()));
        text += lastMomentText();
        if (state_ == QLatin1String("stopped") || state_ == QLatin1String("paused")) showAsked(text);  // MG-4852: the reason stays readable
        else setStatus(text);
        // MG-4866: said once. A limit or a fault interrupts; the pilot, the end, and the person's own Pause or Stop don't.
        const bool own = code_ == QLatin1String("factory.stop_file") || code_ == QLatin1String("factory.pause_file") || code_ == QLatin1String("factory.stop_asked") ||
                         code_ == QLatin1String("factory.pause_asked");
        announce(this, (r.state == "waiting_for_release" && missing == 0) || r.state == "done" || own ? AlertLevel::Polite : AlertLevel::Assertive, status_->text());
    }
    updateButtons();
    refreshSongs();
    emit runFinished(state_, code_);
    emit batchChanged();
}

void FactoryAskView::refreshSongs() {
    const int current = songs_->currentItem() ? songs_->currentItem()->data(Qt::UserRole).toInt() : 0;
    songs_->clear();
    if (!plan_) return;
    auto states = fac::cellStates(run_, fac::runnerAlive(run_, static_cast<std::int64_t>(std::time(nullptr))).value_or(false))  /* MG-3914 */;
    for (const auto& c : plan_->cells) {
        std::string st = "pending", code, repeats;
        bool open = false;
        if (states.ok())
            for (const auto& s : states.value())
                if (s.number == c.number) {
                    st = s.state;
                    code = s.code;
                    open = songCanBeOpened(run_, s);
                    repeats = s.repeatsNote;  // MG-4369: said in plain words when Claude Code repeated the request
                }
        auto* item = new QListWidgetItem(QStringLiteral("%1  %2  %3%4").arg(c.number, 3, 10, QLatin1Char('0'))
                                             .arg(QString::fromStdString(c.title), QString::fromStdString(st),
                                                  code.empty() ? QString() : QStringLiteral(" [%1]").arg(QString::fromStdString(code))),
                                         songs_);
        if (!repeats.empty()) item->setText(item->text() + QStringLiteral("  ") + QString::fromStdString(repeats));
        item->setData(Qt::UserRole, c.number);
        item->setData(Qt::UserRole + 1, open);
        if (c.number == current) songs_->setCurrentItem(item);
    }
}

bool FactoryAskView::openDelivered(int cell) {
    if (!plan_) return false;
    auto states = fac::cellStates(run_, fac::runnerAlive(run_, static_cast<std::int64_t>(std::time(nullptr))).value_or(false))  /* MG-3914 */;
    if (!states.ok()) return false;
    int attempt = 0;
    std::string title;
    for (const auto& s : states.value())
        if (s.number == cell && songCanBeOpened(run_, s)) {
            attempt = s.attempt;
            title = s.title;
        }
    if (attempt == 0) {
        showError(QStringLiteral("factory.ask.not_delivered"), tr("song %1 has no delivered reply").arg(cell));
        return false;
    }
    const fs::path dir = songAttemptFolder(run_, cell, attempt);
    auto recordText = platform::readLimited(dir / "record.json", std::size_t{16} << 20);
    const auto record = Json::parse(recordText.ok() ? recordText.value() : std::string());
    auto text = fac::songText(dir, record.ok() ? record.value() : Json::object());  // MG-3912
    if (!text.ok()) {
        showError(QString::fromStdString(text.error().code), QString::fromStdString(text.error().message));
        return false;
    }
    mg::ai::verbs::VerbRequest req;
    req.verb = mg::ai::verbs::Verb::Create;
    req.sentence = plan_->request.sentence;
    const chart::Dialect dialect = chart::dialectFromName(plan_->request.profile).value_or(chart::Dialect::Industrial);
    auto chk = mg::ai::verbs::checkVerbReply(req, nullptr, text.value().text, dialect);
    if (!chk.ok() || chk.value().kind != mg::ai::verbs::ReplyKind::ChartSong || !chk.value().diagnostics.empty()) {
        showError(QStringLiteral("factory.ask.not_a_song"), tr("song %1's reply is not a chart song; it stays in the run folder").arg(cell));
        return false;
    }
    if (!env_.openSong || !arm_) return false;
    const QString why = env_.openSong(QString::fromStdString(title), chk.value().resultChart, chk.value().dialect, *arm_);  // MG-4146
    if (!why.isEmpty()) {
        showError(QStringLiteral("factory.ask.open"), why);
        return false;
    }
    QString opened = tr("Song %1 opened as a new song.").arg(cell);
    for (const auto& w : text.value().warnings) opened += tr(" Warning: %1.").arg(QString::fromStdString(w));
    setStatus(opened);
    return true;
}

bool FactoryAskView::running() const { return worker_.isRunning(); }

bool FactoryAskView::waitIdle(int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        if (endTold_ && !worker_.isRunning() && worker_.isFinished()) {
            QCoreApplication::processEvents();
            return true;
        }
        QThread::msleep(5);
    }
    return false;
}

QString FactoryAskView::runDir() const { return QString::fromStdString(pathToUtf8(run_)); }
QString FactoryAskView::planText() const { return plan_label_->text(); }
QString FactoryAskView::statusText() const { return status_->text(); }

void FactoryAskView::setEnvSource(std::function<std::optional<Env>(QWidget*)> source) { envSource() = std::move(source); }

std::optional<FactoryAskView::Env> FactoryAskView::envFor(QWidget* window) {
    if (envSource()) return envSource()(window);
    auto* wiring = window ? window->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
    if (!wiring) return std::nullopt;
    const std::string chosen = chosenVerbRoute();
    std::shared_ptr<qt::CliStudioRoute> route = wiring->cliRoute();
    if (!route) return std::nullopt;
    if (chosen == "cli") return cliEnv(route);
    Env env;
    env.runsFolder = QDir::cleanPath(QDir(QFileInfo(route->settingsFile()).absolutePath()).filePath(QStringLiteral("../factory-runs")));
    {
        env.arm = []() -> Result<fac::Arm> {
            return Result<fac::Arm>::fail("factory.route_unavailable",
                                          "a batch runs on Claude Code (subscription) in the studio for now; the Claude API "
                                          "factory route is not in the studio yet. Nothing was planned or sent.");
        };
        return env;
    }
}

FactoryAskView::Env FactoryAskView::cliEnv(std::shared_ptr<qt::CliStudioRoute> route) {
    Env env;
    env.runsFolder = QDir::cleanPath(QDir(QFileInfo(route->settingsFile()).absolutePath()).filePath(QStringLiteral("../factory-runs")));
    env.consentStore = route->consentPlace();
    env.arm = [route]() -> Result<fac::Arm> {
        if (auto off = qt::offlineRefusal(route->offlineCheck())) return Result<fac::Arm>::fail(off->code, off->message);  // MG-4104
        if (const Status read = route->load(); !read) return read.error();  // MG-4793: the file as it is now
        if (!route->connected() || !route->program())
            return Result<fac::Arm>::fail("factory.cli_missing", "Claude Code is chosen but not connected; nothing was planned");
        const auto& s = route->state().settings;
        // MG-4116: before a plan is made or shown (so before consent). A program updated since the last look is asked again,
        // and the plan names the version that will run.
        qt::CliProgram program = *route->program();
        const auto refusal = qt::factoryProgramRefusal(program, std::nullopt, s.effort);
        route->setProgram(program);
        if (refusal) return Result<fac::Arm>::fail(refusal->code, refusal->message);
        Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("cli")}, {"model", Json(s.model)},
                          {"cli_version", Json(route->program()->cliVersion)}, {"pause_limit", Json(s.pauseLimitPercent)}});
        if (!s.effort.empty()) j["effort"] = Json(s.effort);
        return fac::parseArm(j, fs::path());
    };
    env.resolve = [route](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
        using R = Result<std::unique_ptr<fac::Route>>;
        if (auto off = qt::offlineRefusal(route->offlineCheck())) return R::fail(off->code, off->message);  // MG-4104: no program starts
        if (arm.route != "cli" || !route->program()) return R::fail("factory.route_unavailable", "Claude Code is not connected");
        qt::FactoryCliRouteFacts f;
        f.program = *route->program();
        f.model = arm.model;
        f.effort = arm.effort;
        f.maxTokens = arm.maxTokens;
        f.allowContinuation = arm.allowContinuation;
        f.timeoutMs = arm.wallLimitS * 1000;
        f.offline = route->offlineCheck();  // MG-4227: a later Offline refuses the run's next send
        f.usageHold = [route]() { return route->storedUsageHold(); };  // MG-4462: the Ask view sends through Claude Code too
        f.usageStart = [route]() { return route->recordStart(); };     // MG-4858
        return qt::makeCheckedFactoryCliRoute(std::move(f), arm.cliVersion);  // MG-4116: the version, the effort and the flags
    };
    env.usage = [route]() -> std::optional<mg::ai::UsageReading> {
        auto r = route->readUsage();
        if (!r.ok()) return std::nullopt;  // no fresh reading: the runner's guard holds the send
        return r.value();
    };
    env.usageFull = [route](std::int64_t notBefore) -> std::optional<mg::ai::UsageReading> {  // MG-4573
        auto r = route->readUsageFull(notBefore);
        if (!r.ok()) return std::nullopt;
        return r.value();
    };
    env.usageFromReply = [route](const std::string& rawStream) -> std::optional<mg::ai::UsageReading> {
        auto u = route->shareReplyReading(rawStream);
        if (u) u->source = u->shared ? "shared-" + u->source : u->source;  // as factory_host.cpp names it
        return u;
    };
    return env;
}

void FactoryAskView::setPanelHook(std::function<FactoryAskView*(QWidget*)> hook) { panelHook() = std::move(hook); }
FactoryAskView* FactoryAskView::openFromPanel(QWidget* parent) { return panelHook() ? panelHook()(parent) : nullptr; }

}  // namespace mg::gui
