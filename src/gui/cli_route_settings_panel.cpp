// MG-3588 US1: Claude Code (subscription) settings (see the header).
#include "cli_route_settings_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QFileInfo>
#include <QFormLayout>
#include <QFuture>
#include <QFutureWatcher>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

#include "network_mode_link.h"
#include "withdrawal_message.h"

namespace mg::gui {

CliRouteSettingsPanel::CliRouteSettingsPanel(std::shared_ptr<qt::CliStudioRoute> route, Finder finder, QWidget* parent)
    : QWidget(parent), route_(std::move(route)), finder_(std::move(finder)) {
    setObjectName(QStringLiteral("cliRouteSettings"));
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    auto* box = new QGroupBox(tr("Claude Code (subscription)"), this);
    box->setObjectName(QStringLiteral("cliRouteGroup"));
    column->addWidget(box);
    auto* form = new QFormLayout(box);

    chosen_ = new QCheckBox(tr("Use Claude Code (subscription) for the studio's AI actions"), box);
    chosen_->setObjectName(QStringLiteral("cliRouteChosen"));
    chosen_->setToolTip(tr("Off by default. Every send is previewed and needs your Send; consent is asked per project."));
    form->addRow(chosen_);
    setup_ = new QLabel(box);  // MG-1303
    setup_->setObjectName(QStringLiteral("cliRouteSetup"));
    setup_->setAccessibleName(tr("What Claude Code will start"));
    setup_->setTextFormat(Qt::PlainText);
    setup_->setWordWrap(true);
    setup_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    form->addRow(setup_);
    turnOn_ = new QPushButton(tr("Turn on Claude Code"), box);
    turnOn_->setObjectName(QStringLiteral("cliRouteTurnOn"));
    form->addRow(turnOn_);
    connect(turnOn_, &QPushButton::clicked, this, [this] { (void)turnOnAsShown(); });
    auto* progRow = new QHBoxLayout();
    program_ = new QLineEdit(box);
    program_->setObjectName(QStringLiteral("cliRouteProgram"));
    program_->setPlaceholderText(tr("Found on the PATH when empty"));
    program_->setAccessibleName(tr("Claude Code program"));
    auto* find = new QPushButton(tr("Find Claude Code"), box);
    find->setObjectName(QStringLiteral("cliRouteFind"));
    find->setToolTip(tr("Looks for the claude program and asks it for its version. Nothing is sent to a model."));
    progRow->addWidget(program_, 1);
    progRow->addWidget(find);
    form->addRow(tr("Program:"), progRow);
    model_ = new QLineEdit(box);
    model_->setObjectName(QStringLiteral("cliRouteModel"));
    model_->setAccessibleName(tr("Claude Code model (full id)"));
    model_->setPlaceholderText(tr("A full model id starting with claude-"));
    form->addRow(tr("Model:"), model_);
    effort_ = new QComboBox(box);
    effort_->setObjectName(QStringLiteral("cliRouteEffort"));
    for (const char* e : {"", "low", "medium", "high", "xhigh", "max"}) effort_->addItem(*e ? QString::fromLatin1(e) : tr("default"), QString::fromLatin1(e));
    form->addRow(tr("Effort:"), effort_);
    pause_ = new QDoubleSpinBox(box);
    pause_->setObjectName(QStringLiteral("cliRoutePauseLimit"));
    pause_->setRange(1, 95);
    pause_->setDecimals(1);
    pause_->setSuffix(QStringLiteral("%"));
    pause_->setAccessibleName(tr("Pause sends at this five-hour usage (95% or lower)"));
    form->addRow(tr("Pause at five-hour usage:"), pause_);
    form->addRow(tr("Stop at weekly usage:"), new QLabel(tr("100% (fixed)"), box));
    cap_ = new QSpinBox(box);
    cap_->setObjectName(QStringLiteral("cliRouteCallCap"));
    cap_->setRange(0, 100000);
    cap_->setSpecialValueText(tr("no cap"));
    cap_->setAccessibleName(tr("Your own call cap (0 = no cap)"));
    form->addRow(tr("Your call cap:"), cap_);
    size_ = new QSpinBox(box);
    size_->setObjectName(QStringLiteral("cliRouteSizeLimit"));
    size_->setRange(1, static_cast<int>(mg::ai::kCliMaxRequestBytes));
    size_->setSuffix(tr(" bytes"));
    form->addRow(tr("Largest request:"), size_);
    proof_ = new QComboBox(box);
    proof_->setObjectName(QStringLiteral("cliRouteProofRun"));
    proof_->addItem(tr("none"), QStringLiteral("none"));
    for (const char* p : {"D", "B", "E", "C"}) proof_->addItem(tr("proof %1").arg(QString::fromLatin1(p)), QString::fromLatin1(p));
    proof_->setToolTip(tr("A proof run draws on the durable 24-send proof budget (D 4, B 6, E 4, C 10). It is never reset."));
    form->addRow(tr("Proof run:"), proof_);
    auto* buttons = new QHBoxLayout();
    auto* apply = new QPushButton(tr("Apply"), box);
    apply->setObjectName(QStringLiteral("cliRouteApply"));
    auto* withdraw = new QPushButton(tr("Withdraw consent"), box);
    withdraw->setObjectName(QStringLiteral("cliRouteWithdraw"));
    withdraw->setToolTip(tr("Withdraw Claude Code consent for every project; the next send asks again."));
    buttons->addWidget(apply);
    buttons->addWidget(withdraw);
    buttons->addStretch(1);
    form->addRow(buttons);
    announcement_ = new QLabel(box);
    announcement_->setObjectName(QStringLiteral("cliRouteAnnouncement"));
    announcement_->setWordWrap(true);
    form->addRow(announcement_);
    status_ = new QLabel(box);
    status_->setObjectName(QStringLiteral("cliRouteStatus"));
    status_->setAccessibleName(tr("Claude Code settings: last result"));
    status_->setWordWrap(true);
    status_->setFocusPolicy(Qt::TabFocus);
    form->addRow(status_);
    startNew_ = new QPushButton(box);
    startNew_->setObjectName(QStringLiteral("cliRouteStartNew"));
    form->addRow(startNew_);
    connect(startNew_, &QPushButton::clicked, this, [this] { (void)startNewSettings(); });
    openNetworkMode_ = new NetworkModeButton(box);
    openNetworkMode_->setObjectName(QStringLiteral("cliRouteOpenNetworkMode"));
    form->addRow(openNetworkMode_);

    connect(chosen_, &QCheckBox::toggled, this, [this](bool on) { (void)setChosen(on); });
    for (auto* b : box->findChildren<QPushButton*>()) b->setAutoDefault(false);  // MG-5007: Enter connects and withdraws nothing
    connect(find, &QPushButton::clicked, this, [this] { (void)findProgram(); });
    connect(apply, &QPushButton::clicked, this, [this] { (void)applySettings(); });
    connect(withdraw, &QPushButton::clicked, this, [this] { (void)withdrawConsent(); });
    refresh();
}

void CliRouteSettingsPanel::refresh() {
    const auto& st = route_->state();
    const QSignalBlocker block(chosen_);
    chosen_->setChecked(st.chosen);
    model_->setText(QString::fromStdString(st.settings.model));
    effort_->setCurrentIndex(std::max(0, effort_->findData(QString::fromStdString(st.settings.effort))));
    pause_->setValue(st.settings.pauseLimitPercent);
    cap_->setValue(st.settings.personalCallCap.value_or(0));
    size_->setValue(static_cast<int>(st.settings.sizeLimitBytes));
    proof_->setCurrentIndex(std::max(0, proof_->findData(QString::fromStdString(mg::ai::proofRunName(st.settings.proofRun)))));
    program_->setText(route_->program() ? route_->program()->program : st.programPath);
    // MG-4793: an unreadable settings file is named here as long as the status line below does not say it already.
    const QString problem = route_->settingsProblem() ? QString::fromStdString(route_->settingsProblem()->message) : QString();
    if (!problem.isEmpty() && !status_->text().contains(problem)) announcement_->setText(problem);
    else announcement_->setText(st.chosen ? tr("Connected AI: %1").arg(route_->announcement())
                                     : tr("Claude Code is not used. Turn it on above to choose it."));
    if (st.chosen || !problem.isEmpty()) shown_.reset();
    setup_->setVisible(shown_.has_value());
    turnOn_->setVisible(shown_.has_value());
    if (shown_)
        setup_->setText(tr("For each send, the studio starts this program on this computer:") + QLatin1Char('\n') + QString::fromStdString(shown_->text) + QLatin1Char('\n') +
                        tr("<rules> and <text> stand for the text that you see before each send. A new model or effort changes the command."));
    startNew_->setVisible(!problem.isEmpty());
    startNew_->setText(askedNew_ ? tr("Yes, start with new settings") : tr("Start with new settings"));
}

QString CliRouteSettingsPanel::show(const QString& text, bool askedNew) {
    askedNew_ = askedNew;
    status_->setText(text);
    status_->setAccessibleDescription(text);
    openNetworkMode_->follow(text);
    refresh();
    emit routeChanged();
    return text;
}

QString CliRouteSettingsPanel::setChosen(bool on) {
    shown_.reset();
    if (!on) {
        if (auto s = route_->choose(false); !s) return show(QString::fromStdString(s.error().code + ": " + s.error().message));
        return show(tr("Claude Code turned off. Nothing is sent through it."));
    }
    // MG-1303: the program, its folder and its command line are read before the route is on; the box stays empty until then.
    if (auto s = route_->load(); !s) return show(QString::fromStdString(s.error().code + ": " + s.error().message));
    if (!route_->program()) {
        const QPointer<CliRouteSettingsPanel> self(this);
        const QString found = findProgram();
        if (!self) return {};  // MG-4116: closed while it searched
        if (!route_->program()) return show(found);
    }
    shown_ = route_->setupSummary();
    return show(tr("Claude Code is not on yet. Read below the box what will be started, then press Turn on Claude Code."));
}

QString CliRouteSettingsPanel::turnOnAsShown() {
    if (!shown_) return status_->text();
    if (auto s = route_->turnOn(shown_->sha256); !s) {
        shown_ = route_->setupSummary();
        if (shown_->sha256.empty()) shown_.reset();  // no program any more
        return show(QString::fromStdString(s.error().code + ": " + s.error().message));
    }
    return show(tr("Claude Code (subscription) chosen. Every send is previewed and needs your Send."));
}

QString CliRouteSettingsPanel::findProgram() {
    // MG-4104: finding Claude Code starts it (--version, --help); while Offline nothing is started and the program found
    // before is kept.
    if (auto off = qt::offlineRefusal(route_->offlineCheck())) return show(QString::fromStdString(off->code + ": " + off->message));
    // MG-4116: the program is asked for its version and its help, and a slow one may take up to 80 s. That wait runs beside the
    // window, which goes on working; this panel is off meanwhile, so nothing here changes under the search.
    if (finding_) return status_->text();
    finding_ = true;
    status_->setText(tr("Looking for Claude Code..."));
    const QPointer<CliRouteSettingsPanel> self(this);
    const QPointer<QWidget> focused(focusWidget());
    setEnabled(false);
    struct Found { std::optional<qt::CliProgram> program; std::string whyNone; };  // MG-4816: with the reason
    QFuture<Found> search = QtConcurrent::run([finder = finder_, given = program_->text()]() -> Found {
        if (finder) return {finder(given), {}};
        auto r = qt::CliStudioRoute::lookForProgram(given);
        return r.ok() ? Found{r.value(), {}} : Found{std::nullopt, r.error().message};
    });
    {
        // Not a dialog, so not exec() (the inventory's source scan counts that as one): Find Claude Code in Settings > AI > Claude Code
        // waits here for the search. It cannot reopen anything: this panel is off meanwhile and finding_ refuses a second
        // search, and it opens no window; the rest of the studio keeps working (MG-4116).
        QEventLoop wait;
        QFutureWatcher<Found> watcher;
        connect(&watcher, &QFutureWatcherBase::finished, &wait, &QEventLoop::quit);
        watcher.setFuture(search);
        if (!search.isFinished()) wait.exec(QEventLoop::AllEvents);  // AllEvents is exec()'s default
    }
    if (!self) return {};  // the panel was closed while it waited
    finding_ = false;
    setEnabled(true);
    if (focused) focused->setFocus();
    if (!search.isFinished()) return status_->text();  // the program is ending
    const Found found = search.result();
    const auto& prog = found.program;
    // The person may have chosen Offline or turned Claude Code off while it searched; the found program is only kept, not used.
    route_->setProgram(prog, found.whyNone);
    if (!prog) return show(found.whyNone.empty() ? QString::fromUtf8(qt::kCliNotConnectedText) : QString::fromStdString(found.whyNone));
    return show(tr("Found Claude Code %1.").arg(QString::fromStdString(prog->cliVersion)));
}

QString CliRouteSettingsPanel::applySettings() {
    mg::ai::CliRouteSettings s = route_->state().settings;
    s.model = model_->text().trimmed().toStdString();
    s.effort = effort_->currentData().toString().toStdString();
    s.pauseLimitPercent = pause_->value();
    s.personalCallCap = cap_->value() > 0 ? std::optional<int>(cap_->value()) : std::nullopt;
    s.sizeLimitBytes = size_->value();
    s.proofRun = mg::ai::parseProofRun(proof_->currentData().toString().toStdString()).value_or(mg::ai::ProofRun::None);
    if (auto r = route_->setSettings(s); !r) return show(QString::fromStdString(r.error().code + ": " + r.error().message));
    return show(tr("Claude Code settings saved."));
}

QString CliRouteSettingsPanel::startNewSettings() {
    if (route_->settingsProblem() && !askedNew_)
        return show(tr("Your call cap and the consents are then gone and the call count starts again. Another MidiGenesis window that is still "
                       "open can bring its higher count back. A file that can't be read is kept under another name. Press the button again to do it."),
                    true);
    if (auto r = route_->startNewSettings(); !r) return show(QString::fromStdString(r.error().code + ": " + r.error().message));
    return show(tr("New Claude Code settings saved. Claude Code is off; turn it on above to use it."));
}

QString CliRouteSettingsPanel::withdrawConsent() {
    const SongBatches batches = songBatchesHere();
    const auto r = route_->withdrawConsents();
    WithdrawalSaid s;
    s.button = tr("Withdraw consent");
    s.taken = tr("Claude Code consent withdrawn for every project. The next send asks again.");
    s.hadConsent = r.hadConsent || batches.approved;
    s.stopped = r.stopped;
    s.songBatchRuns = batches.running;
    if (!r.stored.ok()) s.notStored = QString::fromStdString(r.stored.error().message);
    if (!r.cleared.ok()) s.leftovers << QFileInfo(route_->settingsFile()).fileName();
    const QString text = withdrawalText(s);
    (void)show(text);
    sayOn(status_, text);
    return text;
}

QString CliRouteSettingsPanel::statusText() const { return status_->text(); }
QString CliRouteSettingsPanel::announcementText() const { return announcement_->text(); }

}  // namespace mg::gui
