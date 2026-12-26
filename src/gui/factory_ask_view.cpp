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
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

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
    release_ = button("factoryAskRelease", tr("&Release"), tr("Release the rest of the batch"));
    pause_ = button("factoryAskPause", tr("&Pause"), tr("Pause the batch"));
    stop_ = button("factoryAskStop", tr("S&top"), tr("Stop the batch"));
    open_ = button("factoryAskOpen", tr("&Open song"), tr("Open the selected song as a new song"));
    close_ = button("factoryAskClose", tr("&Close"), tr("Close; before Approve nothing is sent"));
    lay->addLayout(row);
    for (QPushButton* b : {approve_, release_, pause_, stop_, open_}) b->setEnabled(false);
    connect(approve_, &QPushButton::clicked, this, [this] { (void)approve(); });
    connect(release_, &QPushButton::clicked, this, [this] { (void)release(); });
    connect(pause_, &QPushButton::clicked, this, [this] { (void)(state_ == QLatin1String("paused") || state_ == QLatin1String("stopped") ? resume() : pause()); });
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
        (void)hold_.askStop();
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
    if (auto st = fac::writeConsent(run_, plan_->planSha256, now(), thisProgramSha256()); !st.ok()) {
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
    emit batchChanged();
    return true;
}

QString FactoryAskView::heldText() const {
    return hold_.stopAsked() ? tr("The batch is stopped. No further song is sent until you press Resume.")
                             : tr("The batch is paused. No further song is sent until you press Resume.");
}

void FactoryAskView::showHeld() {
    updateButtons();
    showAsked(heldText());
}

void FactoryAskView::showWaiting() {
    showAsked((hold_.stopAsked() ? tr("Stop asked. No further song is sent until you press Resume.") : tr("Pause asked. No further song is sent until you press Resume.")) +
              QLatin1Char(' ') + hold_.waitsFor());
}

void FactoryAskView::showAsked(const QString& text) {
    const QString why = hold_.note();
    setStatus(why.isEmpty() ? text : text + QLatin1Char('\n') + why);
}

void FactoryAskView::updateButtons() {
    const bool going = state_ == QLatin1String("running"), paused = state_ == QLatin1String("paused"),
               stopped = state_ == QLatin1String("stopped"), waiting = state_ == QLatin1String("waiting_for_release");
    release_->setEnabled(waiting);
    pause_->setText(paused || stopped ? tr("&Resume") : tr("&Pause"));
    pause_->setAccessibleName(paused || stopped ? tr("Resume the batch") : tr("Pause the batch"));
    pause_->setEnabled(going || paused || stopped);
    stop_->setEnabled(going || paused || waiting);
}

FactoryAskView::Left FactoryAskView::left() const {
    Left l;
    if (!plan_) return l;
    l.total = static_cast<int>(plan_->cells.size());
    auto states = fac::cellStates(run_, true);  // while a step runs, a song without an outcome is under way
    if (!states.ok()) return l;
    std::error_code ec;
    const bool pilotOnly = plan_->releaseStep && !fs::exists(run_ / "release.json", ec);
    int place = 0;
    for (const auto& s : states.value()) {
        const bool inStep = !pilotOnly || place++ < plan_->pilot;
        if (s.state == "sending") ++l.going;
        else if (s.state != "pending") ++l.ended;
        else if (inStep) ++l.waiting;
    }
    return l;
}

QString FactoryAskView::startedText(int going) {
    if (going <= 0) return tr("No song is under way.");
    if (going == 1) return tr("1 song has already started; it finishes first and can still cost.");
    return tr("%1 songs have already started; they finish first and can still cost.").arg(going);
}

FactoryAskView::CloseAnswer FactoryAskView::askToClose(bool wholeProgram) {
    const Left l = left();
    const QString text = l.waiting == 0   ? tr("No other song of this batch waits to be sent.")
                         : l.waiting == 1 ? tr("1 song of this batch is not made yet. It will go on being sent to Claude Code.")
                                          : tr("%1 songs of this batch are not made yet. They will go on being sent to Claude Code.").arg(l.waiting);
    QMessageBox box(QMessageBox::Question, tr("A batch of songs is being made"), text, QMessageBox::NoButton,
                    wholeProgram && parentWidget() ? parentWidget() : this);
    box.setObjectName(QStringLiteral("factoryBatchCloseBox"));
    box.setInformativeText(wholeProgram ? startedText(l.going) + QLatin1Char(' ') + tr("If you stop the batch, the studio closes when they have ended.")
                                        : startedText(l.going));
    auto* stopIt = box.addButton(tr("&Stop after the current song"), QMessageBox::DestructiveRole);
    auto* keep = wholeProgram ? nullptr : box.addButton(tr("&Keep going"), QMessageBox::AcceptRole);
    auto* back = box.addButton(tr("&Back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);  // ruling 299: Enter and Esc neither stop nor go on with paid work
    box.setEscapeButton(back);
    box.exec();
    if (box.clickedButton() == stopIt) return CloseAnswer::StopAfterCurrent;
    return keep && box.clickedButton() == keep ? CloseAnswer::KeepGoing : CloseAnswer::Back;
}

void FactoryAskView::reject() {
    if (running() && !stopAsked()) {
        const CloseAnswer answer = askToClose(false);
        if (answer == CloseAnswer::Back) return;
        // The run may have ended while the question was open; then nothing is left to stop.
        if (answer == CloseAnswer::StopAfterCurrent && running()) {
            (void)stop();
            if (!askedNote().isEmpty()) return;  // MG-4852: it holds in this studio only; the reason stays readable
        }
    }
    QDialog::reject();
}

void FactoryAskView::showEvent(QShowEvent* e) {
    QDialog::showEvent(e);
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
    ro.clock = env_.clock;
    if (env_.usage) {  // MG-3662: a fresh reading before every send, kept as the run's usage.json
        ro.usage = [usage = env_.usage, run = run_]() -> std::optional<mg::ai::UsageReading> {
            auto r = usage();
            if (r) (void)fac::writeUsage(run, r->fiveHourPercent, r->weeklyPercent, r->readAt, r->fiveHourReported, r->weeklyReported);  // MG-3770
            return r;
        };
    }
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
    setStatus(tr("Making songs..."));
    state_ = QStringLiteral("running");  // MG-4852: a resumed batch can be paused again
    updateButtons();
    worker_.setFuture(QtConcurrent::run([arm = *arm_, cells = plan_->cells, sha = plan_->poolSha256, resolve = env_.resolve, ro] {
        return fac::runFactory(arm, cells, sha, resolve, ro);
    }));
    emit batchChanged();
}

void FactoryAskView::finishStep() {
    const auto res = worker_.result();
    if (!res.ok()) {
        code_ = QString::fromStdString(res.error().code);
        // MG-4227, MG-4279: Offline and "Local only" only pause the batch; Resume goes on with it once the mode allows it.
        state_ = fac::networkHolds(res.error().code) ? QStringLiteral("paused") : QStringLiteral("refused");
        showError(code_, QString::fromStdString(res.error().message));
    } else {
        const auto& r = res.value();
        state_ = QString::fromStdString(r.state);
        code_ = QString::fromStdString(r.code);
        sendsTotal_ += r.sends;
        QString text;
        // MG-4852: asked while the last songs of the pilot were in flight, so the runner had no song left to hold; or Stop was asked
        // after the runner had already ended the round for a Pause or a limit. Stop wins, in the state and in the code.
        const bool stopWins = hold_.stopAsked() && (r.state == "waiting_for_release" || r.state == "paused");
        if (stopWins || (hold_.pauseAsked() && r.state == "waiting_for_release")) {
            state_ = stopWins ? QStringLiteral("stopped") : QStringLiteral("paused");
            code_ = QString::fromLatin1(hold_.heldCode());
            text = heldText();
        } else if (r.state == "waiting_for_release")
            text = tr("The pilot is done: listen to it, then Release the rest (nothing more is sent until then).");
        else if (r.state == "done")
            text = tr("All songs are done.");
        else
            text = tr("The batch is %1%2%3").arg(state_, code_.isEmpty() ? QString() : QStringLiteral(" [%1]").arg(code_),
                                                 r.message.empty() ? QString() : QStringLiteral(": ") + QString::fromStdString(r.message));
        if (auto c = fac::completion(run_); c.ok()) text += QLatin1Char('\n') + QString::fromStdString(fac::completionLine(c.value()));
        if (state_ == QLatin1String("stopped") || state_ == QLatin1String("paused")) showAsked(text);  // MG-4852: the reason stays readable
        else setStatus(text);
    }
    updateButtons();
    refreshSongs();
    emit runFinished(state_, code_);
    emit batchChanged();
}

namespace {
fs::path attemptFolder(const fs::path& run, int cell, int attempt) {
    const std::string number = std::to_string(cell);
    return run / "cells" / (std::string(number.size() < 3 ? 3 - number.size() : 0, '0') + number) / ("attempt-" + std::to_string(attempt));
}
// Replied, or held with a join that a person accepted (MG-3912).
bool canOpen(const fs::path& run, const fac::CellState& s) {
    std::error_code ec;
    return s.state == "replied" || (s.state == "held" && fs::exists(attemptFolder(run, s.number, s.attempt) / "acceptance.json", ec));
}
}  // namespace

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
                    open = canOpen(run_, s);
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
        if (s.number == cell && canOpen(run_, s)) {
            attempt = s.attempt;
            title = s.title;
        }
    if (attempt == 0) {
        showError(QStringLiteral("factory.ask.not_delivered"), tr("song %1 has no delivered reply").arg(cell));
        return false;
    }
    const fs::path dir = attemptFolder(run_, cell, attempt);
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
        if (!worker_.isRunning() && worker_.isFinished()) {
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
    env.arm = [route]() -> Result<fac::Arm> {
        if (auto off = qt::offlineRefusal(route->offlineCheck())) return Result<fac::Arm>::fail(off->code, off->message);  // MG-4104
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
        return qt::makeCheckedFactoryCliRoute(std::move(f), arm.cliVersion);  // MG-4116: the version, the effort and the flags
    };
    env.usage = [route]() -> std::optional<mg::ai::UsageReading> {
        auto r = route->readUsage();
        if (!r.ok()) return std::nullopt;  // no fresh reading: the runner's guard holds the send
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
