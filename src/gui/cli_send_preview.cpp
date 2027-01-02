// MG-3588 US2: the Claude Code send preview (see the header).
#include "cli_send_preview.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

#include "accessible_alerts.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/ai/factory.h"
#include "network_mode_link.h"
#include "window_thread.h"

namespace mg::gui {

// MG-4936: what the send's thread and the window share. The thread itself belongs to the window: a job that held it could end
// up being released, and joined, by its own thread.
struct CliSendJob {
    std::atomic<bool> done{false};
    std::shared_ptr<std::atomic<bool>> closing = std::make_shared<std::atomic<bool>>(false);  // the window goes and waits for the thread
    qt::CliSendOutcome out;
};

// MG-4439: a usage reading beside the window. `stop` ends it.
struct CliUsageJob {
    std::atomic<bool> stop{false};
    std::atomic<bool> done{false};
    Result<ai::UsageReading> out = Error{"cli.usage.reader_failed", "the usage was not read"};
};

namespace {
QString pct(double v) { return QString::number(v, 'f', v == static_cast<int>(v) ? 0 : 1) + QLatin1Char('%'); }
}  // namespace

CliSendPreviewDialog::CliSendPreviewDialog(qt::CliStudioRoute& route, qt::CliSendPreview preview, QWidget* parent, ConsentAsk ask)
    : QDialog(parent), route_(route), preview_(std::move(preview)), ask_(std::move(ask)) {
    setObjectName(QStringLiteral("cliSendPreview"));
    setWindowTitle(tr("Send to Claude Code (subscription)"));
    setAccessibleName(tr("Claude Code send preview"));
    auto* column = new QVBoxLayout(this);

    auto* who = new QLabel(tr("AI: %1, version %2, model %3. Nothing is sent until you press Send.")
                               .arg(QString::fromUtf8(qt::kCliRouteLabel), QString::fromStdString(preview_.cliVersion),
                                    QString::fromStdString(preview_.model)),
                           this);
    who->setObjectName(QStringLiteral("cliPreviewRoute"));
    who->setWordWrap(true);
    column->addWidget(who);
    if (!preview_.networkModeChosen) {  // MG-4110 (contracts/notes.md)
        auto* mode = new QLabel(tr("No network mode was chosen in Models > Network mode, so this send goes online. Choose "
                                   "Offline (no network) there to stop Claude Code sends."),
                                this);
        mode->setObjectName(QStringLiteral("cliPreviewNetworkMode"));
        mode->setWordWrap(true);
        column->addWidget(mode);
    }

    auto* textLabel = new QLabel(tr("Text that will be sent (%1 bytes, SHA-256 %2), exactly:")
                                     .arg(preview_.bytes)
                                     .arg(QString::fromStdString(preview_.outboundSha256)),
                                 this);
    textLabel->setObjectName(QStringLiteral("cliPreviewTextHeader"));
    textLabel->setWordWrap(true);
    column->addWidget(textLabel);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName(QStringLiteral("cliPreviewText"));
    text_->setReadOnly(true);
    text_->setAccessibleName(tr("Text that will be sent to Claude Code"));
    text_->setPlainText(QString::fromStdString(preview_.transmittedText()));
    textLabel->setBuddy(text_);
    column->addWidget(text_, 1);

    auto* usage = new QFormLayout();
    five_ = new QDoubleSpinBox(this);
    five_->setObjectName(QStringLiteral("cliPreviewFiveHour"));
    five_->setRange(0, 100);
    five_->setDecimals(1);
    five_->setSuffix(QStringLiteral("%"));
    five_->setAccessibleName(tr("Five-hour usage, as Claude Code shows it"));
    week_ = new QDoubleSpinBox(this);
    week_->setObjectName(QStringLiteral("cliPreviewWeekly"));
    week_->setRange(0, 100);
    week_->setDecimals(1);
    week_->setSuffix(QStringLiteral("%"));
    week_->setAccessibleName(tr("Weekly usage, as Claude Code shows it"));
    usage->addRow(tr("Five-hour usage:"), five_);
    usage->addRow(tr("Weekly usage:"), week_);
    auto* use = new QPushButton(tr("Use these readings"), this);
    use->setObjectName(QStringLiteral("cliPreviewUseReadings"));
    use->setToolTip(tr("Enter both percentages as Claude Code shows them now (/usage). A reading is valid for 10 minutes "
                       "and not after a send."));
    connect(use, &QPushButton::clicked, this, [this] { enterReading(five_->value(), week_->value()); });
    usage->addRow(QString(), use);
    column->addLayout(usage);

    reading_label_ = new QLabel(this);
    reading_label_->setObjectName(QStringLiteral("cliPreviewReading"));
    reading_label_->setWordWrap(true);
    reading_label_->setFocusPolicy(Qt::TabFocus);
    column->addWidget(reading_label_);
    calls_ = new QLabel(this);
    calls_->setObjectName(QStringLiteral("cliPreviewCallsLeft"));
    calls_->setWordWrap(true);
    QString left;
    left += preview_.callsLeft.personal ? tr("Calls left under your cap: %1.").arg(*preview_.callsLeft.personal)
                                        : tr("No personal call cap.");
    if (preview_.callsLeft.proof)
        left += QLatin1Char(' ') + tr("Proof %1 sends left: %2.")
                                       .arg(QString::fromStdString(mg::ai::proofRunName(preview_.proofRun)))
                                       .arg(*preview_.callsLeft.proof);
    else if (!preview_.proofRecordProblem.empty())  // MG-4775
        left += QLatin1Char(' ') + tr("Proof %1 sends left: not known (%2).")
                                       .arg(QString::fromStdString(mg::ai::proofRunName(preview_.proofRun)), QString::fromStdString(preview_.proofRecordProblem));
    calls_->setText(left);
    column->addWidget(calls_);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("cliPreviewStatus"));
    status_->setWordWrap(true);
    status_->setFocusPolicy(Qt::TabFocus);
    column->addWidget(status_);
    openNetworkMode_ = new NetworkModeButton(this);  // MG-4279: closes this preview (nothing is sent) and opens the setting
    openNetworkMode_->setObjectName(QStringLiteral("cliPreviewOpenNetworkMode"));
    column->addWidget(openNetworkMode_, 0, Qt::AlignLeft);

    auto* buttons = new QHBoxLayout();
    send_ = new QPushButton(tr("Send"), this);
    send_->setObjectName(QStringLiteral("cliPreviewSend"));
    send_->setAutoDefault(false);
    stop_ = new QPushButton(tr("Stop"), this);
    stop_->setObjectName(QStringLiteral("cliPreviewStop"));
    stop_->setEnabled(false);
    stop_->setToolTip(tr("Stop the running send. It still counts as a call; it is not resent."));
    cancel_ = new QPushButton(tr("Cancel"), this);
    cancel_->setObjectName(QStringLiteral("cliPreviewCancel"));
    cancel_->setDefault(true);  // the safe default: nothing is sent
    connect(send_, &QPushButton::clicked, this, [this] { (void)pressSend(); });
    connect(stop_, &QPushButton::clicked, this, &CliSendPreviewDialog::pressStop);
    connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
    connect(this, &QDialog::finished, this, &CliSendPreviewDialog::endReading);
    buttons->addStretch(1);
    buttons->addWidget(send_);
    buttons->addWidget(stop_);
    buttons->addWidget(cancel_);
    column->addLayout(buttons);

    ageTimer_ = new QTimer(this);
    ageTimer_->setInterval(15000);
    connect(ageTimer_, &QTimer::timeout, this, &CliSendPreviewDialog::refreshReading);
    ageTimer_->start();
    refreshReading();
    resize(720, 560);
}

CliSendPreviewDialog::~CliSendPreviewDialog() {
    endReading();
    if (!sendRuns()) return;
    // The window is destroyed from outside during a send: the send ends first, because it uses the route. A stop that comes
    // before Claude Code has started is lost, so it is repeated. MG-4936: the outcome stays readable through sharedOutcome().
    *job_->closing = true;
    while (!job_->done) {
        route_.cancel();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    sendWorker_.join();
    *outcome_ = std::move(job_->out);
}

// Ruling 324: while a send runs, only Stop ends it.
void CliSendPreviewDialog::reject() {
    if (sendRuns()) {
        if (!stopAsked_) sayStatus(tr("Claude Code is still working. Press Stop to stop it."), false);
        return;
    }
    QDialog::reject();
}

bool CliSendPreviewDialog::sendRuns() const { return sendWorker_.joinable(); }

void CliSendPreviewDialog::enterReading(double fiveHourPercent, double weeklyPercent) {
    endReading();  // these figures count, not the ones that would still come
    usageFailure_.clear();
    five_->setValue(fiveHourPercent);
    week_->setValue(weeklyPercent);
    reading_ = mg::ai::UsageReading{fiveHourPercent, weeklyPercent, route_.clockNow(), "entered"};
    refreshReading();
}

void CliSendPreviewDialog::refreshReading() {
    if (usageJob_) {
        reading_label_->setText(tr("Reading your five-hour and weekly usage from Claude Code. This can take a few minutes; Send waits for "
                                   "it. You can also enter both figures and press \"Use these readings\"."));
        return;
    }
    if (!usageFailure_.isEmpty()) {
        reading_label_->setText(tr("Your usage could not be read (%1). Nothing is sent without it. Press Send to read it again, or enter "
                                   "both figures that Claude Code shows and press \"Use these readings\".")
                                    .arg(usageFailure_));
        return;
    }
    if (!reading_ && !*outcome_ && usageDue() && !route_.hasConsent(preview_.projectId)) {
        reading_label_->setText(tr("Your five-hour and weekly usage is read after you allow Claude Code for this song; Send asks you "
                                   "first. Nothing is sent before your usage is shown here. You can also enter both figures and press "
                                   "\"Use these readings\"."));
        return;
    }
    if (!reading_) {
        reading_label_->setText(tr("No usage reading yet. Enter the five-hour and weekly usage that Claude Code shows, then "
                                   "press \"Use these readings\". Without a reading nothing is sent."));
        return;
    }
    const qint64 age = std::max<qint64>(0, route_.clockNow() - reading_->readAt);
    reading_label_->setText(tr("Five-hour usage %1, weekly usage %2 (source: %3, %4 s old; valid for 10 minutes, not after "
                               "a send). Pause at %5 five-hour, stop at 100% weekly.")
                                .arg(reading_->fiveHourReported ? pct(reading_->fiveHourPercent) : tr("not reported"),
                                     reading_->weeklyReported ? pct(reading_->weeklyPercent) : tr("not reported"),
                                     QString::fromStdString(reading_->source))
                                .arg(age)
                                .arg(pct(route_.state().settings.pauseLimitPercent)));
}

void CliSendPreviewDialog::setAutoUsageRead(bool on) {
    autoRead_ = on;
    refreshReading();
}

bool CliSendPreviewDialog::usageDue() const {
    return autoRead_ && route_.connected() && mg::ai::readingDue(reading_, route_.clockNow());
}

// MG-4439: the usage is read when the window opens, so that the person sees it before Send. Reading it starts Claude Code, so
// nothing is read before the person's consent or while the network mode keeps Claude Code from running.
void CliSendPreviewDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    if (event->spontaneous() || job_ || usageJob_ || !usageDue()) return;
    if (!route_.hasConsent(preview_.projectId) || qt::offlineRefusal(route_.offlineCheck())) return;
    (void)readUsage(false);
}

bool CliSendPreviewDialog::limitHeld() const {
    const auto hold = route_.storedUsageHold();
    return hold && (hold->code == "cli.usage.weekly_stop" || hold->code == "cli.usage.five_hour_pause");
}

QString CliSendPreviewDialog::readUsage(bool pressed) {
    reading_.reset();
    usageFailure_.clear();
    // MG-4858: a press while a refused limit holds asks Claude Code itself; the stored refusal would only be shown again.
    limitRead_ = pressed && limitHeld();
    // MG-4672: the consent is asked for again right before Claude Code starts; the reading may have waited for another one.
    const auto allowed = [&route = route_, project = preview_.projectId]() -> std::optional<Error> {
        if (route.hasConsent(project)) return std::nullopt;
        return Error{"consent.required", "allow Claude Code for this project first; nothing was started"};  // as decideSend says it
    };
    if (synchronous_) {
        const mg::ai::UsageConsent consent(allowed);
        usageCame(route_.readUsage(std::nullopt, nullptr, limitRead_), pressed);
        return reading_ ? QStringLiteral("usage.shown") : refusedCode_;
    }
    auto job = std::make_shared<CliUsageJob>();
    usageJob_ = job;
    send_->setEnabled(false);
    setStatus(QString());
    refreshReading();
    usageWorker_ = std::thread([&route = route_, job, allowed, past = limitRead_] {  // MG-4936: nothing of the window
        const mg::ai::UsageConsent consent(allowed);
        job->out = route.readUsage(std::nullopt, &job->stop, past);
        job->done = true;
    });
    auto* poll = new QTimer(this);
    poll->setInterval(50);
    connect(poll, &QTimer::timeout, this, [this, poll, job, pressed] {
        if (usageJob_ == job && !job->done) return;
        poll->stop();
        poll->deleteLater();
        if (usageJob_ != job) return;  // ended by endReading()
        usageWorker_.join();
        usageJob_.reset();
        usageCame(job->out, pressed);
    });
    poll->start();
    return QStringLiteral("usage.reading");
}

void CliSendPreviewDialog::usageCame(const Result<mg::ai::UsageReading>& r, bool pressed) {
    send_->setEnabled(true);
    if (r) {
        reading_ = r.value();
        if (pressed) sayStatus(tr("Your usage is shown above. Nothing was sent yet; press Send to send."), false);
    } else {
        usageFailure_ = QString::fromStdString(r.error().code + ": " + r.error().message);
        if (pressed) {
            refusedCode_ = QString::fromStdString(r.error().code);
            sayStatus(usageFailure_ + QStringLiteral("; nothing was sent."), true);
        }
    }
    refreshReading();
}

void CliSendPreviewDialog::endReading() {
    if (!usageJob_) return;
    usageJob_->stop = true;
    usageWorker_.join();
    usageJob_.reset();
    send_->setEnabled(true);
}

QString CliSendPreviewDialog::pressSend() {
    if (job_ || usageJob_) return QStringLiteral("cli.busy");
    refusedCode_.clear();
    // MG-4104: Offline chosen after this preview: refused first, before the consent question and the usage read (which
    // starts Claude Code); nothing is started or sent.
    if (auto off = qt::offlineRefusal(route_.offlineCheck())) {
        refusedCode_ = QString::fromStdString(off->code);
        sayStatus(QString::fromStdString(off->code + ": " + off->message), true);
        return refusedCode_;
    }
    // Consent: once per project, for this CLI version and model.
    if (!route_.hasConsent(preview_.projectId)) {
        const QString wording =
            qt::CliStudioRoute::consentWording(QString::fromStdString(preview_.cliVersion), QString::fromStdString(preview_.model));
        bool accepted = false;
        if (ask_) {
            accepted = ask_(wording);
        } else {
            QMessageBox box(QMessageBox::Question, tr("Allow Claude Code (subscription)?"), wording, QMessageBox::NoButton, this);
            auto* allow = box.addButton(tr("Allow"), QMessageBox::AcceptRole);
            auto* deny = box.addButton(tr("Do not allow"), QMessageBox::RejectRole);
            box.setDefaultButton(deny);
            box.exec();
            accepted = box.clickedButton() == allow;
        }
        if (!accepted) {
            refusedCode_ = QStringLiteral("consent.required");
            sayStatus(tr("consent.required: Claude Code was not allowed for this project; nothing was sent."), true);
            return QStringLiteral("consent.required");
        }
        if (auto c = route_.recordConsent(preview_.projectId); !c) {
            sayStatus(QString::fromStdString(c.error().code + ": " + c.error().message), true);
            return QString::fromStdString(c.error().code);
        }
    }
    // MG-3662, MG-4439: no fresh reading -> Claude Code's own usage report. This press only reads and shows it; the next one
    // sends. A failure is shown with its code; nothing is guessed.
    if (usageDue()) return readUsage(true);
    const mg::ai::GuardDecision d = route_.check(preview_, reading_);
    // MG-4858: the record of the holds was lost and figures were typed in: this press reads the usage, as without figures.
    if (d.code == mg::ai::kUsageStateMissingCode && autoRead_) return readUsage(true);
    // The same for a refused limit in the record: only a reading ends it early. Right after such a reading the press shows the refusal
    // once, and the next one reads again, as its text says.
    if (autoRead_ && reading_ && (!limitRead_ || reading_->source == "entered") &&
        (d.code == "cli.usage.weekly_stop" || d.code == "cli.usage.five_hour_pause") && limitHeld())
        return readUsage(true);
    if (!d.allow) {
        limitRead_ = false;
        route_.recordRefusal(preview_, d);  // refusals.jsonl in the project's provider folder; nothing started
        refusedCode_ = QString::fromStdString(d.code);
        sayStatus(QString::fromStdString(d.code + ": " + d.message), true);
        refreshReading();
        return QString::fromStdString(d.code);
    }
    if (const Status st = lastCheck_ ? lastCheck_() : okStatus(); !st.ok()) {
        refusedCode_ = QString::fromStdString(st.error().code);
        sayStatus(QString::fromStdString(st.error().code + ": " + st.error().message), true);
        return refusedCode_;
    }
    send_->setEnabled(false);
    cancel_->setEnabled(false);
    stop_->setEnabled(true);
    setStatus(sendingText());
    stopAsked_ = false;
    route_.forgetStop();  // MG-4805: from here on Stop belongs to this send
    job_ = std::make_shared<CliSendJob>();
    const auto reading = reading_;
    auto preview = preview_;
    // MG-4999: the window joins the send's thread before it goes, so it is there whenever this is called.
    preview.onSilence = [this](bool outputCame) { QMetaObject::invokeMethod(this, [this, outputCame] { silence(outputCame); }, Qt::QueuedConnection); };
    if (synchronous_) {
        finish(route_.send(preview, reading));
        return QString::fromStdString((*outcome_)->decision.code);
    }
    auto job = job_;
    // MG-4936: the thread owns copies of all it uses. The route outlives the window, which joins the thread before it goes.
    if (preview.lastCheck)  // MG-4805: it asks the window's thread, which doesn't answer while this window waits for the send to end
        preview.lastCheck = [check = std::move(preview.lastCheck), closing = job->closing] {
            return inWindowThread<Status>(closing, check, Status::fail(qt::kCliStoppedBeforeStart, "the window was closed"));
        };
    sendWorker_ = std::thread([&route = route_, preview, job, reading] {
        job->out = route.send(preview, reading);
        job->done = true;
    });
    auto* poll = new QTimer(this);
    poll->setInterval(50);
    connect(poll, &QTimer::timeout, this, [this, poll, job] {
        if (!job->done) {
            if (stopAsked_) route_.cancel();
            return;
        }
        poll->stop();
        poll->deleteLater();
        sendWorker_.join();
        finish(std::move(job->out));
    });
    poll->start();
    return QStringLiteral("allow");
}

void CliSendPreviewDialog::pressStop() {
    if (!job_) return;
    stopAsked_ = true;
    if (sendRuns()) setStatus(tr("Stopping the request. Nothing is sent again."));
    route_.cancel();
}

QString CliSendPreviewDialog::sendingText() const {
    return tr("Sending to Claude Code. Press Stop to stop it; a started send counts and is not resent.");
}

// MG-4999 (ruling 359): a long silence is said; it stops nothing and sends nothing again.
void CliSendPreviewDialog::silence(bool outputCame) {
    if (!sendRuns() || stopAsked_) return;  // what the end or Stop has said stays
    if (outputCame) return setStatus(sendingText());
    const int seconds = route_.program() ? route_.program()->noOutputMs / 1000 : 0;
    sayStatus(tr("Claude Code has written nothing for %1. The request may have gone out; nothing is sent again by itself. It goes on; press Stop to stop it.")
                  .arg(seconds >= 60 ? tr("%1 min").arg(seconds / 60) : tr("%1 s").arg(seconds)), false);
}

void CliSendPreviewDialog::finish(qt::CliSendOutcome out) {
    *outcome_ = std::move(out);
    const qt::CliSendOutcome& o = **outcome_;
    stop_->setEnabled(false);
    cancel_->setEnabled(true);
    cancel_->setText(tr("Close"));
    reading_.reset();  // a reading is never valid after a send
    refreshReading();
    if (!o.started) {
        setStatus(QString::fromStdString(o.decision.code + ": " + o.decision.message));
        send_->setEnabled(true);
        job_.reset();
    } else if (o.response.ok) {
        setStatus(tr("Call %1 finished. The reply is shown in the studio; nothing was applied yet.").arg(o.callNumber));
    } else if (ai::factory::networkHolds(o.response.failure.code)) {  // MG-4227, MG-4279: stopped by the network mode; it may be charged
        setStatus(tr("Call %1 was stopped (%2): %3. It counted as a call.")
                             .arg(o.callNumber)
                             .arg(QString::fromStdString(o.response.failure.code), QString::fromStdString(o.response.failure.message)));
    } else if (o.response.failure.kind == ai::FailureKind::Cancelled) {
        setStatus(tr("Call %1 was stopped. It counts as a call and is not sent again.").arg(o.callNumber));
    } else {
        setStatus(tr("Call %1 failed (%2). It counted as a call; it is not resent and no other AI is used.")
                             .arg(o.callNumber)
                             .arg(QString::fromStdString(o.response.failure.code)));
    }
    emit sendFinished();
}

void CliSendPreviewDialog::setStatus(const QString& text) {
    status_->setText(text);
    openNetworkMode_->follow(text);
}

// MG-4866: why Send did nothing, or what to press. The result of a send is said by the window that asked for it.
void CliSendPreviewDialog::sayStatus(const QString& text, bool interrupts) {
    setStatus(text);
    announce(this, interrupts ? AlertLevel::Assertive : AlertLevel::Polite, text);
}

QString CliSendPreviewDialog::outboundText() const { return text_->toPlainText(); }
QString CliSendPreviewDialog::readingText() const { return reading_label_->text(); }
QString CliSendPreviewDialog::callsLeftText() const { return calls_->text(); }
QString CliSendPreviewDialog::statusText() const { return status_->text(); }

}  // namespace mg::gui
