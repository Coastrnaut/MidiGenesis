// MG-3661 Run page of the Song factory panel. See factory_run_page.h.
#include "factory_run_page.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <utility>

#include "factory_panel.h"
#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_cells.h"
#include "network_mode_link.h"

namespace mg::gui {

namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }

QPushButton* makeButton(QWidget* parent, const QString& text, const QString& objectName, const QString& accessible) {
    auto* b = new QPushButton(text, parent);
    b->setObjectName(objectName);
    b->setAccessibleName(accessible);
    return b;
}

template <class W>
W* named(W* w, const QString& objectName, const QString& accessible) {
    w->setObjectName(objectName);
    w->setAccessibleName(accessible);
    return w;
}

QTableWidget* makeTable(QWidget* parent, const QString& objectName, const QString& accessible, const QStringList& headers) {
    auto* t = new QTableWidget(0, int(headers.size()), parent);
    t->setObjectName(objectName);
    t->setAccessibleName(accessible);
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setTabKeyNavigation(false);
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    return t;
}

void setRow(QTableWidget* t, int row, const QStringList& cells) {
    for (int c = 0; c < cells.size(); ++c) {
        auto* item = t->item(row, c);
        if (!item) t->setItem(row, c, new QTableWidgetItem(cells[c]));
        else if (item->text() != cells[c]) item->setText(cells[c]);
    }
}

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{16} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

int selectedRow(const QTableWidget* t) {
    const auto rows = t->selectionModel() ? t->selectionModel()->selectedRows() : QModelIndexList{};
    return rows.isEmpty() ? -1 : rows.front().row();
}

}  // namespace

FactoryRunPage::FactoryRunPage(fac::RouteResolver routes, FactoryPanel* panel, QWidget* parent)
    : QWidget(parent), routes_(std::move(routes)), panel_(panel) {
    setObjectName(QStringLiteral("factoryRunPage"));
    setAccessibleName(tr("Run a factory arm"));
    auto* v = new QVBoxLayout(this);
    auto* note = new QLabel(tr("The same runner and run folder as `midigenesis_ws factory`. Make the plan, read it, approve that exact plan "
                               "once, then start. Nothing is resent by itself; a held or failed cell is rerun only when you ask."),
                            this);
    note->setWordWrap(true);
    note->setTextFormat(Qt::PlainText);
    v->addWidget(note);

    auto* files = new QFormLayout();
    auto* armRow = new QHBoxLayout();
    arm_ = named(new QLineEdit(this), QStringLiteral("factoryArmFile"), tr("Arm file"));
    auto* chooseArm = makeButton(this, tr("Choose &arm file..."), QStringLiteral("factoryChooseArm"), tr("Choose the arm file"));
    armRow->addWidget(arm_, 1);
    armRow->addWidget(chooseArm);
    files->addRow(tr("Arm file:"), armRow);
    auto* poolRow = new QHBoxLayout();
    pool_ = named(new QLineEdit(this), QStringLiteral("factoryPoolFile"), tr("Pool file"));
    pool_->setPlaceholderText(tr("mg.factory.cells/1, or a brief pool saved on the Briefs page"));
    auto* choosePool = makeButton(this, tr("Choose &pool file..."), QStringLiteral("factoryChoosePool"), tr("Choose the pool file"));
    poolRow->addWidget(pool_, 1);
    poolRow->addWidget(choosePool);
    files->addRow(tr("Pool file:"), poolRow);
    armFacts_ = named(new QLabel(tr("No arm read yet."), this), QStringLiteral("factoryArmFacts"), tr("Arm"));
    armFacts_->setTextFormat(Qt::PlainText);
    armFacts_->setWordWrap(true);
    files->addRow(tr("Arm:"), armFacts_);
    v->addLayout(files);

    auto* opts = new QHBoxLayout();
    jobs_ = named(new QSpinBox(this), QStringLiteral("factoryJobs"), tr("Jobs"));
    jobs_->setRange(1, fac::kMaxJobs);
    jobs_->setValue(fac::kDefaultJobs);
    cap_ = named(new QSpinBox(this), QStringLiteral("factoryCap"), tr("Cell cap (0 = no cap)"));
    cap_->setRange(0, 9999);
    pilot_ = named(new QSpinBox(this), QStringLiteral("factoryPilot"), tr("Pilot cells (0 = no pilot)"));
    pilot_->setRange(0, 9999);
    auto addOpt = [&](const QString& text, QWidget* w) {
        auto* l = new QLabel(text, this);
        l->setBuddy(w);
        opts->addWidget(l);
        opts->addWidget(w);
    };
    addOpt(tr("&Jobs:"), jobs_);
    addOpt(tr("Ma&x cells:"), cap_);
    addOpt(tr("Pi&lot:"), pilot_);
    opts->addStretch(1);
    v->addLayout(opts);

    plan_ = makeButton(this, tr("&Make the plan (sends nothing)"), QStringLiteral("factoryPlan"), tr("Plan"));
    v->addWidget(plan_);
    planTable_ = makeTable(this, QStringLiteral("factoryPlanTable"), tr("Plan"), {tr("Cell"), tr("Title"), tr("Brief"), tr("Request sha256"), tr("Pilot")});
    v->addWidget(planTable_, 2);
    request_ = named(new QPlainTextEdit(this), QStringLiteral("factoryCellRequest"), tr("Cell request text (read only)"));
    request_->setReadOnly(true);
    request_->setTabChangesFocus(true);
    request_->setMaximumHeight(120);
    v->addWidget(request_);
    sha_ = named(new QLabel(this), QStringLiteral("factoryPlanSha"), tr("Plan sha256"));
    sha_->setTextFormat(Qt::PlainText);
    sha_->setWordWrap(true);  // MG-4397: the text about a restart is a long line
    sha_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    v->addWidget(sha_);
    auto* privateNote = named(new QLabel(tr("A song batch sends no part of the open song."), this), QStringLiteral("factoryPrivateNote"), tr("Private parts"));  // MG-4341
    privateNote->setWordWrap(true);
    v->addWidget(privateNote);
    approve_ = makeButton(this, tr("Approve this plan (&W)"), QStringLiteral("factoryApprove"), tr("Approve this plan"));
    approve_->setEnabled(false);
    v->addWidget(approve_);

    auto* usage = new QHBoxLayout();
    five_ = named(new QDoubleSpinBox(this), QStringLiteral("factoryFive"), tr("Five-hour usage percent"));
    weekly_ = named(new QDoubleSpinBox(this), QStringLiteral("factoryWeekly"), tr("Weekly usage percent"));
    for (auto* s : {five_, weekly_}) {
        s->setRange(0, 100);
        s->setDecimals(1);
        s->setSuffix(QStringLiteral(" %"));
    }
    auto* fiveLabel = new QLabel(tr("Five-hour usage:"), this);
    fiveLabel->setBuddy(five_);
    auto* weeklyLabel = new QLabel(tr("Wee&kly usage:"), this);
    weeklyLabel->setBuddy(weekly_);
    useReadings_ = makeButton(this, tr("&Use these readings"), QStringLiteral("factoryUseReadings"), tr("Use these readings"));
    usage->addWidget(fiveLabel);
    usage->addWidget(five_);
    usage->addWidget(weeklyLabel);
    usage->addWidget(weekly_);
    usage->addWidget(useReadings_);
    usage->addStretch(1);
    v->addLayout(usage);
    reading_ = named(new QLabel(this), QStringLiteral("factoryReading"), tr("Usage reading"));
    reading_->setTextFormat(Qt::PlainText);
    reading_->setWordWrap(true);
    v->addWidget(reading_);

    auto* controls = new QHBoxLayout();
    start_ = makeButton(this, tr("Start the &batch"), QStringLiteral("factoryStart"), tr("Start"));
    pause_ = makeButton(this, tr("Pau&se"), QStringLiteral("factoryPause"), tr("Pause"));
    resume_ = makeButton(this, tr("&Continue"), QStringLiteral("factoryResume"), tr("Resume"));
    stop_ = makeButton(this, tr("St&op"), QStringLiteral("factoryStop"), tr("Stop"));
    for (auto* b : {start_, pause_, resume_, stop_}) controls->addWidget(b);
    controls->addStretch(1);
    v->addLayout(controls);
    state_ = named(new QLabel(tr("Not planned."), this), QStringLiteral("factoryRunState"), tr("Run state"));
    state_->setTextFormat(Qt::PlainText);
    state_->setWordWrap(true);
    v->addWidget(state_);
    openNetworkMode_ = new NetworkModeButton(this);
    openNetworkMode_->setObjectName(QStringLiteral("factoryRunOpenNetworkMode"));
    v->addWidget(openNetworkMode_, 0, Qt::AlignLeft);
    cells_ = makeTable(this, QStringLiteral("factoryCells"), tr("Cells"),
                       {tr("Cell"), tr("Title"), tr("Attempt"), tr("State"), tr("Code"), tr("Next action"), tr("Tokens"), tr("Cost")});
    v->addWidget(cells_, 3);
    rerun_ = makeButton(this, tr("Rerun th&is cell"), QStringLiteral("factoryRerun"), tr("Rerun this cell"));
    v->addWidget(rerun_);

    timer_ = new QTimer(this);
    timer_->setInterval(1000);  // FR-016: at least once a second while a run goes
    connect(timer_, &QTimer::timeout, this, &FactoryRunPage::refresh);
    connect(chooseArm, &QPushButton::clicked, this, [this] {
        const QString f = pickFile(tr("Arm file"), tr("Factory arm (*.json)"));
        if (!f.isEmpty()) arm_->setText(f);
    });
    connect(choosePool, &QPushButton::clicked, this, [this] {
        const QString f = pickFile(tr("Pool file"), tr("Pool (*.json)"));
        if (!f.isEmpty()) pool_->setText(f);
    });
    connect(plan_, &QPushButton::clicked, this, [this] { (void)plan(); });
    connect(approve_, &QPushButton::clicked, this, [this] { (void)approve(); });
    connect(useReadings_, &QPushButton::clicked, this, [this] { (void)useReadings(); });
    connect(start_, &QPushButton::clicked, this, [this] { (void)start(); });
    connect(pause_, &QPushButton::clicked, this, [this] { (void)pause(); });
    connect(resume_, &QPushButton::clicked, this, [this] { (void)resume(); });
    connect(stop_, &QPushButton::clicked, this, [this] { (void)stop(); });
    connect(rerun_, &QPushButton::clicked, this, [this] { (void)rerunSelected(); });
    connect(planTable_, &QTableWidget::itemSelectionChanged, this, &FactoryRunPage::planRowSelected);
    connect(cells_, &QTableWidget::itemSelectionChanged, this, [this] { setRunning(running_); });
    if (panel_) connect(panel_, &FactoryPanel::runDirChanged, this, [this](const QString&) {
            planSha_.clear();
            planTable_->setRowCount(0);
            request_->clear();
            useBatchFiles();
            refresh();
        });
    setRunning(false);
    refresh();
}

FactoryRunPage::~FactoryRunPage() {
    if (worker_.joinable()) {
        // MG-4852: the request in memory holds whatever the folder does; the wait is for the songs already started only.
        if (running_ && !hold_.pauseAsked()) (void)hold_.askStop();  // MG-4850 (ruling 325): a Pause stays a Pause
        worker_.join();
    }
    if (watchedWindow_) watchedWindow_->removeEventFilter(this);
}

namespace {
bool batchWindowFolder(const fs::path& run) {
    std::error_code ec;
    return !run.empty() && fs::exists(run / "ask.json", ec) && fs::exists(run / "arm.json", ec) && fs::exists(run / "cells.json", ec);
}
}  // namespace

// MG-4850: a folder of the batch window describes its own AI and songs; nothing else fits its plan. The person's own two files are back
// with the next other folder.
void FactoryRunPage::useBatchFiles() {
    const fs::path run = pathFromUtf8(panel_->runDir().toStdString());
    if (!batchWindowFolder(run)) {
        if (const auto own = std::exchange(ownFiles_, std::nullopt)) {
            arm_->setText(own->first);
            pool_->setText(own->second);
        }
        return;
    }
    if (!ownFiles_) ownFiles_.emplace(arm_->text(), pool_->text());
    arm_->setText(qs(pathToUtf8(run / "arm.json")));
    pool_->setText(qs(pathToUtf8(run / "cells.json")));
}

std::int64_t FactoryRunPage::now() const { return clock_ ? clock_() : static_cast<std::int64_t>(std::time(nullptr)); }

QString FactoryRunPage::pickFile(const QString& title, const QString& filter) {
    return QFileDialog::getOpenFileName(this, title, QString(), filter);
}

void FactoryRunPage::post(const QString& text, bool assertive) {
    if (panel_) emit panel_->statusPosted(text, assertive);
}

void FactoryRunPage::setState(const QString& text) {
    state_->setText(text);
    openNetworkMode_->follow(text);
}

bool FactoryRunPage::refuse(const std::string& code, const std::string& message) {
    lastCode_ = qs(code);
    setState(qs(code) + QStringLiteral(": ") + qs(message));
    post(state_->text(), true);
    return false;
}

std::optional<FactoryRunPage::Inputs> FactoryRunPage::readInputs() {
    if (!panel_ || panel_->runDir().isEmpty()) {
        refuse("cli.usage", "choose a run folder first");
        return std::nullopt;
    }
    auto arm = fac::readArm(pathFromUtf8(arm_->text().trimmed().toStdString()));
    if (!arm.ok()) {
        refuse(arm.error().code, arm.error().message);
        return std::nullopt;
    }
    Inputs in;
    in.arm = arm.value();
    // MG-3654 amendment 006: a sheet arm's cells carry its pinned sheet's assembled texts
    auto cells = mg::factory::readArmCells(in.arm, pathFromUtf8(arm_->text().trimmed().toStdString()),
                                           pathFromUtf8(pool_->text().trimmed().toStdString()), in.poolSha, in.poolSchema, in.dialect);
    if (!cells.ok()) {
        refuse(cells.error().code, cells.error().message);
        return std::nullopt;
    }
    in.planVersion = mg::factory::poolPlanVersion(pathFromUtf8(pool_->text().trimmed().toStdString()));  // MG-4574
    in.cells = cells.value();
    armFacts_->setText(tr("label %1; route %2; model %3; effort %4; maximum tokens %5%6")
                           .arg(qs(in.arm.label), qs(in.arm.route), qs(in.arm.model), qs(in.arm.effort.empty() ? "default" : in.arm.effort))
                           .arg(in.arm.maxTokens)
                           .arg(in.arm.cliVersion.empty() ? QString() : tr("; Claude Code %1").arg(qs(in.arm.cliVersion))));
    return in;
}

fac::RunOptions FactoryRunPage::options() {
    fac::RunOptions ro;
    ro.runDir = pathFromUtf8(panel_->runDir().toStdString());
    ro.jobs = jobs_->value();
    if (cap_->value() > 0) ro.capCells = cap_->value();
    ro.pilot = pilot_->value();
    if (clock_) ro.clock = clock_;
    ro.usageFromReply = usageFromReply_;  // MG-3929 amendment 001
    ro.usageHold = usageHold_;
    if (batchUsage_ && batchWindowFolder(ro.runDir)) {
        const auto kept = [run = ro.runDir](std::optional<ai::UsageReading> r) {
            if (r) (void)fac::writeUsage(run, r->fiveHourPercent, r->weeklyPercent, r->readAt, r->fiveHourReported, r->weeklyReported);
            return r;
        };
        ro.usage = [read = batchUsage_, kept] { return kept(read()); };
        if (batchUsageFull_) ro.usageFull = [full = batchUsageFull_, kept](std::int64_t notBefore) { return kept(full(notBefore)); };  // MG-4573
    }
    if (consentStore_) ro.consentStore = consentStore_();  // MG-4365
    // MG-3679: the run envelope names the program that ran the batch, as the CLI names its own executable.
    ro.programSha256 = mg::envelope::programSha256(pathFromUtf8(QCoreApplication::applicationFilePath().toStdString()));
    return ro;
}

bool FactoryRunPage::plan() {
    if (running_) return refuse("factory.running", "a run is going; stop it first");
    auto in = readInputs();
    if (!in) return false;
    auto ro = options();
    ro.dryRun = true;  // as `factory plan`: plan (or check the pin) and send nothing
    ro.poolSchema = in->poolSchema;
    ro.planVersion = in->planVersion;  // MG-4574
    ro.dialect = in->dialect;
    auto r = fac::runFactory(in->arm, in->cells, in->poolSha, routes_, ro);
    if (!r.ok()) return refuse(r.error().code, r.error().message);
    planSha_ = qs(r.value().planSha256);
    planned_ = in->cells;
    planTable_->setRowCount(0);
    for (std::size_t i = 0; i < planned_.size(); ++i) {
        const auto& c = planned_[i];
        auto text = fac::cellRequestText(c);
        planTable_->insertRow(int(i));
        setRow(planTable_, int(i),
               {QString::number(c.number), qs(c.title), qs(c.brief), text.ok() ? qs(sha256Hex(text.value())) : qs(text.error().code),
                int(i) < ro.pilot ? tr("pilot") : QString()});
    }
    if (!planned_.empty()) planTable_->selectRow(0);
    const std::string warning = fac::continuationWarning(in->arm);  // MG-3912 FR-027: the words of `factory plan`
    // FR-004: the caps are part of what the person reads before approving.
    const QString caps = tr("caps: %1 at a time, cell cap %2, pilot %3, pause at %4% of the five-hour window")
                             .arg(ro.jobs)
                             .arg(ro.capCells ? QString::number(*ro.capCells) : tr("none"))
                             .arg(ro.pilot ? QString::number(ro.pilot) : tr("none"))
                             .arg(in->arm.pauseLimit);
    sha_->setText(tr("Plan sha256 %1 (arm %2, %n cell(s); %3). Approving names exactly this plan; any other bytes are refused.", nullptr,
                     int(planned_.size()))
                      .arg(planSha_, qs(in->arm.label), caps) +
                  QStringLiteral("\n") + tr(fac::kRestartCostText) +  // MG-4397
                  (warning.empty() ? QString() : QStringLiteral("\n") + tr("Warning: %1").arg(qs(warning))));
    lastCode_.clear();
    setState(tr("Planned; nothing was sent. Read the plan, then approve it."));
    post(tr("Plan made: %n cell(s), plan sha256 %1; nothing was sent.", nullptr, int(planned_.size())).arg(planSha_));
    setRunning(false);
    refresh();
    return true;
}

void FactoryRunPage::planRowSelected() {
    const int r = selectedRow(planTable_);
    request_->clear();
    if (r < 0 || r >= int(planned_.size())) return;
    auto text = fac::cellRequestText(planned_[std::size_t(r)]);
    request_->setPlainText(text.ok() ? qs(text.value()) : qs(text.error().code + ": " + text.error().message));
}

QString FactoryRunPage::cellRequestText() const { return request_->toPlainText(); }

bool FactoryRunPage::approve() {
    if (planSha_.isEmpty()) return refuse("consent.required", "make the plan first; only a plan you have read can be approved");
    // The approval names this program, as start() checks it (options().programSha256); "unknown" made every guarded
    // start from this page stop with consent.stale (binary).
    const fac::RunOptions ro = options();
    auto s = fac::writeConsent(ro.runDir, planSha_.toStdString(), now(), ro.programSha256, ro.consentStore);
    if (!s.ok()) return refuse(s.error().code, s.error().message);
    lastCode_.clear();
    setState(tr("Approved: plan sha256 %1. Any send whose bytes differ from this plan is refused.").arg(planSha_));
    post(state_->text());
    return true;
}

bool FactoryRunPage::useReadings() {
    if (!panel_ || panel_->runDir().isEmpty()) return refuse("cli.usage", "choose a run folder first");
    auto s = fac::writeUsage(pathFromUtf8(panel_->runDir().toStdString()), five_->value(), weekly_->value(), now());
    if (!s.ok()) return refuse(s.error().code, s.error().message);
    showReading();
    post(tr("Usage reading recorded (valid for 10 minutes and until the next send)."));
    return true;
}

void FactoryRunPage::showReading() {
    if (!panel_ || panel_->runDir().isEmpty()) {
        reading_->clear();
        return;
    }
    auto u = loadJson(pathFromUtf8(panel_->runDir().toStdString()) / "usage.json");
    if (!u) {
        reading_->setText(tr("No usage reading in this run folder. A subscription (cli) run pauses until a fresh reading exists."));
        return;
    }
    const std::int64_t age = now() - (*u)["read_at"].asInt();
    const auto percent = [](const Json& v) {  // MG-3910: a figure that is not there is never shown as 0 %
        return v.isNumber() ? QStringLiteral("%1 %").arg(v.asDouble(), 0, 'f', 1) : tr("unknown");
    };
    reading_->setText(tr("Reading: five-hour %1, weekly %2; source %3; read %4 s ago.")
                          .arg(percent((*u)["five_hour_percent"]), percent((*u)["weekly_percent"]))
                          .arg(qs((*u)["source"].asString()))
                          .arg(age));
}

bool FactoryRunPage::start() { return launch(std::nullopt); }

std::unique_ptr<QMessageBox> FactoryRunPage::makeRerunQuestion(QWidget* parent, int cell, bool stored) {
    auto box = std::make_unique<QMessageBox>(QMessageBox::Question, tr("Rerun an uncertain cell?"),
                                             tr("Cell %1 started a send and has no outcome. The first try may already have been sent "
                                                "and used allowance; check the account before you rerun. Rerun cell %1 now?")
                                                 .arg(cell),
                                             QMessageBox::Yes | QMessageBox::No, parent);
    if (stored) {  // MG-1373: the answer came before the run was cut off
        box->setWindowTitle(tr("Rerun a cell with a stored answer?"));
        box->setText(tr("Cell %1 already has a stored answer. It came before the run was cut off, and it was checked and kept. "
                        "A rerun sends the song again and uses allowance again. Rerun cell %1 now?").arg(cell));
    }
    box->setDefaultButton(QMessageBox::No);
    return box;
}

std::unique_ptr<QMessageBox> FactoryRunPage::makeLimitRerunQuestion(QWidget* parent, int cell, bool paidPart) {
    auto box = std::make_unique<QMessageBox>(
        QMessageBox::Question, tr("Send this song again?"),
        (paidPart ? tr("Part of cell %1 was already paid before the usage limit. Send it again and use allowance again?")
                  : tr("A usage limit stopped cell %1; whether a part was already paid can't be read. Send it again and use allowance again?"))
            .arg(cell),
        QMessageBox::Yes | QMessageBox::No, parent);
    box->setDefaultButton(QMessageBox::No);
    return box;
}

bool FactoryRunPage::rerunSelected() {
    const int r = selectedRow(cells_);
    if (r < 0 || !cells_->item(r, 0)) return refuse("factory.rerun", "choose a held, failed, refused or uncertain cell first");
    const QString st = cells_->item(r, 3)->text();
    if (st != QLatin1String("held") && st != QLatin1String("failed") && st != QLatin1String("refused") && st != QLatin1String("uncertain"))
        return refuse("factory.rerun", "only a held, failed, refused or uncertain cell is rerun");
    const int cell = cells_->item(r, 0)->text().toInt();
    std::optional<fac::UsageLimit> limit;  // MG-4745: read now, not from the table
    bool uncertain = st == QLatin1String("uncertain");
    if (auto states = fac::cellStates(pathFromUtf8(panel_->runDir().toStdString())); states.ok())
        for (const auto& c : states.value()) {
            if (c.number != cell) continue;
            if (fac::limitNeedsYes(c)) limit = c.usageLimit;  // MG-5423: the runner's rule
            if (c.state == "failed" && fac::endNotKnown(c)) uncertain = true;  // MG-4409 amendment 001: failed, yet it may be paid for
        }
    if (limit) {
        const bool yes = rerunAsk_ ? rerunAsk_(cell) : makeLimitRerunQuestion(this, cell, limit->answers > 0)->exec() == QMessageBox::Yes;
        if (!yes) return refuse("factory.rerun_cancelled", "the cell was not sent again; nothing was sent");
    } else if (uncertain) {  // MG-3914: the first try may already have been sent; ask, nothing sent before
        const bool yes = rerunAsk_ ? rerunAsk_(cell) : makeRerunQuestion(this, cell)->exec() == QMessageBox::Yes;
        if (!yes) return refuse("factory.rerun_cancelled", "the uncertain cell was not rerun; nothing was sent");
    }
    // MG-1373: a held song whose paid answer was kept after a crash. An uncertain one is checked by the run itself, which then says so.
    const bool stored = st == QLatin1String("held") && cells_->item(r, 4)->text() == QLatin1String("factory.recovered_from_disk");
    if (stored) {
        const bool yes = rerunAsk_ ? rerunAsk_(cell) : makeRerunQuestion(this, cell, true)->exec() == QMessageBox::Yes;
        if (!yes) return refuse("factory.rerun_cancelled", "the cell keeps its stored answer; nothing was sent");
    }
    return launch(cell, stored, uncertain || limit);  // MG-4409, MG-5423: only a yes to one of these questions; when the folder has gone on since, the runner refuses
}

bool FactoryRunPage::launch(std::optional<int> rerunCell, bool payAgain, bool acceptUncertain) {
    if (running_) return refuse("factory.running", "a run is going already");
    auto in = readInputs();
    if (!in) return false;
    auto ro = options();
    ro.poolSchema = in->poolSchema;
    ro.planVersion = in->planVersion;  // MG-4574
    ro.dialect = in->dialect;
    ro.rerunCell = rerunCell;
    ro.payAgain = payAgain;
    ro.acceptUncertain = acceptUncertain;
    ro.attended = true;  // a person is at the studio (owner decision 207)
    QPointer<FactoryRunPage> self(this);
    ro.print = [self](const std::string&) {  // after each finished attempt's record: re-read the folder
        QMetaObject::invokeMethod(qApp, [self] {
            if (!self) return;
            self->refresh();
            if (self->running_ && (self->hold_.stopAsked() || self->hold_.pauseAsked())) self->sayAsked(false);  // MG-4852: the count goes down
        }, Qt::QueuedConnection);
    };
    const QString running = rerunCell ? tr("Rerunning cell %1 (a new attempt of that cell only)...").arg(*rerunCell) : tr("Running...");
    ro.onWaiting = [self, running](const std::string& line) {  // MG-5245 FR-019
        QMetaObject::invokeMethod(qApp, [self, text = line.empty() ? running : qs(line)] {
            if (!self || !self->running_ || self->hold_.stopAsked() || self->hold_.pauseAsked()) return;
            self->setState(text);
            self->post(text);
        }, Qt::QueuedConnection);
    };
    runningDir_ = ro.runDir;  // MG-4852
    hold_.useFolder(runningDir_);
    ro.control = hold_.control();
    rerunCell_ = rerunCell;
    capSends_ = ro.capCells.value_or(0);
    rerunAttempts_ = triedBefore_ = 0;
    if (const auto before = fac::cellStates(runningDir_, true); before.ok())
        for (const auto& c : before.value()) {
            if (c.attempt > 0) ++triedBefore_;
            if (rerunCell && c.number == *rerunCell) rerunAttempts_ = c.attempt;
        }
    lastCode_.clear();
    setRunning(true);
    emit batchChanged();
    setState(running);
    post(state_->text());
    auto routes = routes_;
    if (synchronous_) {
        const auto r = fac::runFactory(in->arm, in->cells, in->poolSha, routes, ro);
        done(r);
        return r.ok();
    }
    if (worker_.joinable()) worker_.join();
    worker_ = std::thread([self, in = std::move(*in), routes, ro]() {
        auto r = fac::runFactory(in.arm, in.cells, in.poolSha, routes, ro);
        QMetaObject::invokeMethod(qApp, [self, r] {
            if (self) self->done(r);
        }, Qt::QueuedConnection);
    });
    return true;
}

void FactoryRunPage::done(const Result<fac::RunResult>& r) {
    if (worker_.joinable() && worker_.get_id() != std::this_thread::get_id()) worker_.join();
    setRunning(false);
    if (r.ok()) {
        const auto& v = r.value();
        lastCode_ = qs(v.code);
        result_ = tr("run %1%2%3 (sends %4)").arg(qs(v.state), v.code.empty() ? QString() : QStringLiteral(" ") + qs(v.code),
                                                    v.message.empty() ? QString() : QStringLiteral(": ") + qs(v.message))
                      .arg(v.sends);
        if (auto c = fac::completion(runningDir_); c.ok()) result_ += QStringLiteral("; ") + qs(fac::completionLine(c.value()));
        if (v.state == "paused" && hold_.pausedBySessionEnd()) result_ = FactoryRunHold::sessionEndText(tr("Continue")) + QLatin1Char('\n') + result_;
        if ((v.state == "stopped" || v.state == "paused") && !hold_.note().isEmpty()) result_ += QLatin1Char('\n') + hold_.note();  // MG-4852
        post(result_, !v.code.empty());
    }
    refresh();
    // MG-4852: last, so that a folder chosen meanwhile doesn't replace what became of this run
    if (r.ok()) {
        setState(result_);
    } else {
        refuse(r.error().code, r.error().message);
    }
    emit finished();
}

QString FactoryRunPage::runStateText() const { return state_->text(); }

BatchLeft FactoryRunPage::left() const {
    BatchLeft l = batchLeft(runningDir_, hold_.control()->going);
    l.held = hold_.pauseAsked();
    l.startsLater = true;
    if (!l.known) return l;
    if (rerunCell_) {  // one new attempt of one song, and nothing else
        l.waiting = l.later = 0;
        if (const auto now = fac::cellStates(runningDir_, true); now.ok())
            for (const auto& c : now.value())
                if (c.number == *rerunCell_ && c.attempt <= rerunAttempts_) l.waiting = 1;
    } else if (capSends_ > 0) {
        l.waiting = std::min(l.waiting, std::max(0, capSends_ - (l.ended + l.going - triedBefore_)));
    }
    return l;
}

void FactoryRunPage::bringForward() {
    for (QWidget *child = this, *p = parentWidget(); p; child = p, p = p->parentWidget())
        if (auto* stack = qobject_cast<QStackedWidget*>(p))
            if (auto* tabs = qobject_cast<QTabWidget*>(stack->parentWidget())) tabs->setCurrentWidget(child);
}

QString FactoryRunPage::runFolder() const { return QString::fromStdString(pathToUtf8(controlledFolder())); }

fs::path FactoryRunPage::controlledFolder() const {
    if (running_) return runningDir_;  // another folder may be chosen meanwhile; the buttons belong to the run that goes
    return panel_ ? pathFromUtf8(panel_->runDir().toStdString()) : fs::path();
}

// MG-4852: on the page at once, with the reason when the file could not be written. The run's own end replaces it.
void FactoryRunPage::sayAsked(bool assertive) {
    const QString why = hold_.note();
    QString text = hold_.stopAsked()              ? tr("Stop asked: no further song is sent.")
                   : hold_.pausedBySessionEnd() ? FactoryRunHold::sessionEndText(tr("Continue"))
                                                : tr("Pause asked: no further song is sent until you continue.");
    if (running_) text += QLatin1Char(' ') + hold_.waitsFor();
    if (running_ || !why.isEmpty()) setState(why.isEmpty() ? text : text + QLatin1Char('\n') + why);
    post(why.isEmpty() ? text : text + QLatin1Char(' ') + why, assertive);
}

bool FactoryRunPage::pause() {
    const fs::path run = controlledFolder();
    if (run.empty()) return refuse("cli.usage", "choose a run folder first");
    hold_.useFolder(run);
    auto s = hold_.askPause([this] {
        if (!running_) return;
        sayAsked(false);
        state_->repaint();  // before the file, which can take long on a slow folder
    });
    if (!s.ok() && !running_) {  // a run of another program doesn't see it; every later start in this studio is held
        QString why = hold_.note();
        return refuse(s.error().code, why.toStdString());
    }
    sayAsked(false);
    return true;
}

bool FactoryRunPage::resume() {
    const fs::path run = controlledFolder();
    if (run.empty()) return refuse("cli.usage", "choose a run folder first");
    hold_.useFolder(run);
    auto s = hold_.clear(true);  // as `factory resume`: both flags cleared; Start runs on
    if (!s.ok()) return refuse(s.error().code, s.error().message + "; the batch stays held. Close the program that uses the file, then press Continue again");
    // MG-4852: a run that has already ended its round still ends; nobody can tell from here whether it has.
    const QString said = running_ ? tr("Pause and stop cleared. If this run still ends, press Start to go on with the cells that have no outcome.")
                                  : tr("Pause and stop cleared; press Start to go on with the cells that have no outcome.");
    if (running_) setState(said);
    post(said);
    emit batchChanged();  // a studio that waits to close stays open: the batch goes on
    return true;
}

bool FactoryRunPage::stop() {
    const fs::path run = controlledFolder();
    if (run.empty()) return refuse("cli.usage", "choose a run folder first");
    hold_.useFolder(run);
    auto s = hold_.askStop([this] {
        if (!running_) return;
        sayAsked(true);
        state_->repaint();  // before the file, which can take long on a slow folder
    });
    if (!s.ok() && !running_) {  // a run of another program doesn't see it; every later start in this studio is held
        QString why = hold_.note();
        return refuse(s.error().code, why.toStdString());
    }
    sayAsked(true);
    emit batchChanged();
    return true;
}

void FactoryRunPage::setRunning(bool on) {
    running_ = on;
    plan_->setEnabled(!on);
    approve_->setEnabled(!on && !planSha_.isEmpty());
    start_->setEnabled(!on);
    useReadings_->setEnabled(true);
    pause_->setEnabled(true);
    resume_->setEnabled(true);
    stop_->setEnabled(true);
    const int r = selectedRow(cells_);
    const QString st = r >= 0 && cells_->item(r, 3) ? cells_->item(r, 3)->text() : QString();
    rerun_->setEnabled(!on && (st == QLatin1String("held") || st == QLatin1String("failed") || st == QLatin1String("refused") ||
                               st == QLatin1String("uncertain")));
    if (on) timer_->start();
    else timer_->stop();
}

namespace {
// MG-4563: the cost that the runner wrote for the attempt. Empty while a runner is at the song; "unknown" when none was reported, when
// it doesn't read, and when the song was sent and no answer came; never 0. An amount too small for four places never looks like 0 either.
QString costText(const std::optional<Json>& read, const std::string& state) {
    if (!read || !read->contains("cost_usd_eq")) return state == "sending" ? QString() : FactoryRunPage::tr("unknown");
    const Json& record = *read;
    const Json& c = record["cost_usd_eq"];
    if (!c.isNumber() || !std::isfinite(c.asDouble()) || c.asDouble() < 0) return FactoryRunPage::tr("unknown");
    const double usd = c.asDouble();
    return usd > 0 && usd < 0.00005 ? QStringLiteral("< 0.0001") : QString::number(usd, 'f', 4);
}
}  // namespace

void FactoryRunPage::refresh() {
    showReading();
    if (!panel_ || panel_->runDir().isEmpty()) {
        cells_->setRowCount(0);
        return;
    }
    const fs::path run = pathFromUtf8(panel_->runDir().toStdString());
    // MG-3914: the MG-3772 liveness rule: a cell a live runner is sending reads sending (class live), not uncertain.
    auto states = fac::cellStates(run, fac::runnerAlive(run, now()).value_or(false));
    if (!states.ok()) {
        cells_->setRowCount(0);
        if (!running_ && planSha_.isEmpty()) setState(tr("Not planned in this folder."));
        return;
    }
    const int keep = selectedRow(cells_);
    std::vector<QString> before;
    for (int i = 0; i < cells_->rowCount(); ++i) before.push_back(cells_->item(i, 3) ? cells_->item(i, 3)->text() : QString());
    cells_->setRowCount(int(states.value().size()));
    int row = 0;
    for (const auto& c : states.value()) {
        QString next = qs(c.nextAction);
        if (c.usageLimit && !c.usageLimit->recordedAs.empty()) next = qs(c.nextAction + "  (" + fac::usageLimitNote(*c.usageLimit, c.number) + ")");  // MG-4745
        // MG-4369: a repeat by Claude Code in spite of the 0 is said in plain words beside the next action
        if (!c.repeatsNote.empty()) next += qs((next.isEmpty() ? "" : "  ") + c.repeatsNote);
        QString tokens, cost;
        if (c.attempt > 0) {
            const auto rec = loadJson(fac::attemptFolder(run, c.number, c.attempt) / "record.json");
            if (rec) {
                const Json& u = std::as_const(*rec)["usage"];
                if (u.isObject() && u["reported"].asBool())  // MG-4563: the cached input counts too (records from before it don't name it)
                    tokens = QString::number(u["input_tokens"].asInt() + u["cache_creation_input_tokens"].asInt() + u["cache_read_input_tokens"].asInt() +
                                             u["output_tokens"].asInt());
            }
            cost = costText(rec, c.state);
        }
        setRow(cells_, row,
               {QString::number(c.number), qs(c.title), QString::number(c.attempt), qs(c.state), qs(c.code),
                next, tokens, cost});
        if (row < int(before.size()) && before[std::size_t(row)] != qs(c.state) && !before[std::size_t(row)].isEmpty())
            post(tr("Cell %1 is %2.").arg(c.number).arg(qs(c.state)));
        ++row;
    }
    if (keep >= 0 && keep < cells_->rowCount()) cells_->selectRow(keep);
    setRunning(running_);
    if (running_) emit batchChanged();
}

void FactoryRunPage::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (QWidget* w = window(); w && w != this && watchedWindow_ != w) {
        if (watchedWindow_) watchedWindow_->removeEventFilter(this);
        w->installEventFilter(this);
        watchedWindow_ = w;
    }
    for (QWidget* p = parentWidget(); p; p = p->parentWidget())  // a dock behind another dock of its group is not hidden, only out of sight
        if (auto* dock = qobject_cast<QDockWidget*>(p))
            connect(dock, &QDockWidget::visibilityChanged, this, &FactoryRunPage::batchChanged,
                    static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::UniqueConnection));
    emit batchChanged();
}

void FactoryRunPage::hideEvent(QHideEvent* e) {
    QWidget::hideEvent(e);
    emit batchChanged();
}

bool FactoryRunPage::eventFilter(QObject* watched, QEvent* event) {
    if (watched == watchedWindow_ && event->type() == QEvent::Close && running_) {
        // MG-4850 (ruling 319): the same question as the batch window. The main window asks for itself (MainWindow::mayStopBatch).
        if (qobject_cast<QMainWindow*>(watched)) return false;
        if (!stopAsked()) {
            const BatchCloseAnswer answer = askBatchClose(window(), {left()}, false);
            if (answer == BatchCloseAnswer::StopAfterCurrent && running_) (void)stop();
            if (answer == BatchCloseAnswer::Back || (answer == BatchCloseAnswer::StopAfterCurrent && !askedNote().isEmpty())) {
                event->ignore();  // MG-4852: with a note it holds in this studio only; the reason stays readable
                return true;
            }
        }
        return false;
    }
    return QWidget::eventFilter(watched, event);
}

}  // namespace mg::gui
