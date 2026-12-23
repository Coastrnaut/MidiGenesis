// MG-256 studio Generators panel. See generator_browser.h.
#include "generator_browser.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>
#include <QSpinBox>
#include <QSplitter>
#include <QTableView>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <algorithm>
#include <climits>
#include <cmath>
#include <memory>
#include <utility>

#include "editors.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/preview_apply.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

namespace mg::gui {

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
QString rolesText(const gen::StrategyInfo& s) {
    QStringList r;
    for (auto role : s.roles) r << qs(roleName(role));
    return r.join(", ");
}
QTableView* makeTable(QAbstractItemModel* m, const QString& objectName, const QString& name, QWidget* parent) {
    auto* t = new QTableView(parent);
    t->setObjectName(objectName);
    t->setModel(m);
    t->setAccessibleName(name);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setAccessibleName(name + QObject::tr(" column headers"));
    t->verticalHeader()->setAccessibleName(name + QObject::tr(" row headers"));
    t->verticalHeader()->setVisible(false);
    nameTableCornerButton(t);
    return t;
}
const char* kPinsKey = "generators/pins";
std::unique_ptr<QSettings> openSettings(const QString& file) {
    return file.isEmpty() ? std::make_unique<QSettings>() : std::make_unique<QSettings>(file, QSettings::IniFormat);
}
}  // namespace

// ---------------- model ----------------
void StrategyTableModel::setStrategies(std::vector<gen::StrategyInfo> s) { beginResetModel(); s_ = std::move(s); endResetModel(); }
const gen::StrategyInfo* StrategyTableModel::at(int row) const { return row >= 0 && row < static_cast<int>(s_.size()) ? &s_[static_cast<std::size_t>(row)] : nullptr; }
int StrategyTableModel::rowOf(const QString& id) const {
    for (std::size_t i = 0; i < s_.size(); ++i) if (qs(s_[i].id) == id) return static_cast<int>(i);
    return -1;
}
int StrategyTableModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : static_cast<int>(s_.size()); }
int StrategyTableModel::columnCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : 5; }
QVariant StrategyTableModel::data(const QModelIndex& index, int role) const {
    const gen::StrategyInfo* s = at(index.row());
    if (!s || (role != Qt::DisplayRole && role != Qt::ToolTipRole && role != Qt::AccessibleTextRole)) return {};
    if (role == Qt::ToolTipRole) return qs(s->description);
    switch (index.column()) {
        case 0: return qs(s->id);
        case 1: return qs(s->name);
        case 2: return qs(s->category);
        case 3: return rolesText(*s);
        case 4: return qs(gen::seedPolicyName(s->seedPolicy));
        default: return {};
    }
}
QVariant StrategyTableModel::headerData(int section, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole || o != Qt::Horizontal) return QAbstractTableModel::headerData(section, o, role);
    static const char* names[] = {"Id", "Name", "Category", "Roles", "Seed policy"};
    return section >= 0 && section < 5 ? tr(names[section]) : QVariant();
}

// ---------------- panel ----------------
GeneratorBrowserPanel::GeneratorBrowserPanel(StudioDocument* doc, const QString& settingsFile, QWidget* parent)
    : QWidget(parent), doc_(doc), settingsFile_(settingsFile) {
    setObjectName("generatorBrowser");
    setAccessibleName(tr("Generator browser"));
    previewWorker_.setMaxThreadCount(1);  // MG-1544: previews are computed one after another
    const auto& reg = gen::GeneratorRegistry::builtin();

    // Filters.
    search_ = new QLineEdit(this);
    search_->setObjectName("generatorSearch");
    search_->setAccessibleName(tr("Search strategies"));
    search_->setPlaceholderText(tr("Search id, name, category, description (Ctrl+F)"));
    search_->setClearButtonEnabled(true);
    for (QAbstractButton* b : search_->findChildren<QAbstractButton*>()) b->setAccessibleName(tr("Clear search"));
    category_ = new QComboBox(this);
    category_->setObjectName("generatorCategory");
    category_->setAccessibleName(tr("Filter by category"));
    category_->addItem(tr("All categories"), QString());
    for (const auto& c : gen::strategyCategories(reg)) category_->addItem(qs(c), qs(c));
    role_ = new QComboBox(this);
    role_->setObjectName("generatorRole");
    role_->setAccessibleName(tr("Filter by role"));
    role_->addItem(tr("All roles"), QString());
    for (int r = 0; r <= static_cast<int>(TrackRole::Other); ++r) role_->addItem(qs(roleName(static_cast<TrackRole>(r))), qs(roleName(static_cast<TrackRole>(r))));
    policy_ = new QComboBox(this);
    policy_->setObjectName("generatorSeedPolicy");
    policy_->setAccessibleName(tr("Filter by seed policy"));
    policy_->addItem(tr("Any seed policy"), QString());
    for (const char* p : {"open", "limited", "independent"}) policy_->addItem(p, QString(p));
    includeDisabled_ = new QCheckBox(tr("Include &disabled"), this);
    includeDisabled_->setObjectName("generatorIncludeDisabled");
    includeDisabled_->setAccessibleName(tr("Include disabled strategies"));
    auto* filters = new QHBoxLayout;
    filters->addWidget(search_, 3);
    filters->addWidget(category_, 1);
    filters->addWidget(role_, 1);
    filters->addWidget(policy_, 1);
    filters->addWidget(includeDisabled_);

    // Strategy table and details.
    model_ = new StrategyTableModel(this);
    table_ = makeTable(model_, "generatorTable", tr("Strategies"), this);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setTabKeyNavigation(false);
    table_->installEventFilter(this);
    details_ = new QTextBrowser(this);
    details_->setObjectName("generatorDetails");
    details_->setAccessibleName(tr("Strategy details"));
    details_->setOpenLinks(false);

    // Parameters and run controls.
    params_ = new QWidget(this);
    params_->setObjectName("generatorParams");
    params_->setAccessibleName(tr("Strategy parameters"));
    paramForm_ = new QFormLayout(params_);
    seed_ = new QSpinBox(this);
    seed_->setObjectName("generatorSeed");
    seed_->setAccessibleName(tr("Seed"));
    seed_->setRange(0, INT_MAX);
    seed_->setValue(1);
    pin_ = new QCheckBox(tr("Pi&n seed"), this);
    pin_->setObjectName("generatorPinSeed");
    pin_->setAccessibleName(tr("Pin seed for this strategy"));
    previewRole_ = new QComboBox(this);
    previewRole_->setObjectName("generatorPreviewRole");
    previewRole_->setAccessibleName(tr("Role to generate for"));
    target_ = new QComboBox(this);
    target_->setObjectName("generatorTarget");
    target_->setAccessibleName(tr("Target track for apply"));
    startBar_ = new QSpinBox(this);
    startBar_->setObjectName("generatorStartBar");
    startBar_->setAccessibleName(tr("Start bar"));
    startBar_->setRange(0, gen::kPipelineMaxStartBar);
    bars_ = new QSpinBox(this);
    bars_->setObjectName("generatorBars");
    bars_->setAccessibleName(tr("Number of bars"));
    bars_->setRange(1, gen::kPipelineMaxBars);
    bars_->setValue(8);
    auto* run = new QFormLayout;
    auto* seedRow = new QHBoxLayout;
    seedRow->addWidget(seed_, 1);
    seedRow->addWidget(pin_);
    run->addRow(tr("Seed"), seedRow);
    run->addRow(tr("Role"), previewRole_);
    run->addRow(tr("Target"), target_);
    auto* region = new QHBoxLayout;
    region->addWidget(startBar_);
    region->addWidget(bars_);
    run->addRow(tr("Start bar / bars"), region);

    auto button = [this](const QString& text, const char* name, const QString& access) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(name);
        b->setAccessibleName(access);
        b->setFocusPolicy(Qt::StrongFocus);
        return b;
    };
    previewBtn_ = button(tr("Preview (Alt+P)"), "generatorPreview", tr("Preview strategy without changing the document"));
    auditionBtn_ = button(tr("Audition"), "generatorAudition", tr("Audition preview"));  // MG-1549
    auditionBtn_->setToolTip(tr("Prepare the preview and play it through the studio transport; the song is unchanged"));
    stopBtn_ = button(tr("Stop"), "generatorStop", tr("Stop the running preview; its result is discarded"));
    keepA_ = button(tr("Keep as A (Alt+K)"), "generatorKeepA", tr("Keep preview as candidate A"));
    keepB_ = button(tr("Keep as B (Alt+B)"), "generatorKeepB", tr("Keep preview as candidate B"));
    applyBtn_ = button(tr("Apply (Alt+A)"), "generatorApply", tr("Apply preview to the target track (undoable)"));
    exportBtn_ = button(tr("Export MIDI... (Alt+X)"), "generatorExport", tr("Export preview as MIDI"));  // MG-527: was Alt+E (hid the Edit menu)
    resetBtn_ = button(tr("Reset parameters (Alt+R)"), "generatorResetParams", tr("Reset parameters to defaults"));
    // Explicit panel shortcuts (not mnemonics): they work on every platform plugin and never clash with a mnemonic.
    // MG-527: each shortcut carries a stable id for the keyboard action map (editable bindings) and the button it
    // presses, so a rebinding also updates the button text; Alt+X replaces Alt+E, which hid the Edit menu's access key.
    struct PanelKey {
        QPushButton* button;
        QKeySequence key;
        const char* id;
        QString label;
    };
    const PanelKey keys[] = {{previewBtn_, QKeySequence(Qt::ALT | Qt::Key_P), "generators.preview", tr("Preview")},
                             {keepA_, QKeySequence(Qt::ALT | Qt::Key_K), "generators.keepA", tr("Keep as A")},
                             {keepB_, QKeySequence(Qt::ALT | Qt::Key_B), "generators.keepB", tr("Keep as B")},
                             {applyBtn_, QKeySequence(Qt::ALT | Qt::Key_A), "generators.apply", tr("Apply")},
                             {exportBtn_, QKeySequence(Qt::ALT | Qt::Key_X), "generators.export", tr("Export MIDI...")},
                             {resetBtn_, QKeySequence(Qt::ALT | Qt::Key_R), "generators.reset", tr("Reset parameters")}};
    for (const auto& [b, k, id, label] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        sc->setProperty("mgKeyId", QString::fromLatin1(id));
        sc->setProperty("mgKeyLabel", label);
        sc->setProperty("mgKeyButton", QVariant::fromValue<QObject*>(b));
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    auto* actions = new QHBoxLayout;
    for (auto* b : {previewBtn_, auditionBtn_, stopBtn_, keepA_, keepB_, applyBtn_, exportBtn_, resetBtn_}) actions->addWidget(b);

    diff_ = new CandidateDiffModel(this);
    compare_ = makeTable(diff_, "generatorCompare", tr("Candidate A/B metric comparison"), this);
    status_ = new QLabel(this);
    status_->setObjectName("generatorStatus");
    status_->setAccessibleName(tr("Generator status"));
    status_->setWordWrap(true);
    guardNote_ = new QLabel(this);
    guardNote_->setObjectName("generatorGuardNote");
    guardNote_->setWordWrap(true);
    guardNote_->setTextFormat(Qt::PlainText);
    guardNote_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    guardNote_->hide();

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(params_);
    scroll->setAccessibleName(tr("Strategy parameters"));
    auto* right = new QWidget(this);
    auto* rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 0, 0, 0);
    rl->addWidget(details_, 2);
    rl->addWidget(scroll, 1);
    rl->addLayout(run);
    rl->addLayout(actions);
    rl->addWidget(compare_, 2);
    auto* split = new QSplitter(Qt::Horizontal, this);
    split->addWidget(table_);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 2);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(filters);
    layout->addWidget(split, 1);
    layout->addWidget(status_);
    layout->addWidget(guardNote_);

    // Keyboard order: filters, table, parameters, run controls, actions, comparison.
    setTabOrder(search_, category_);
    setTabOrder(category_, role_);
    setTabOrder(role_, policy_);
    setTabOrder(policy_, includeDisabled_);
    setTabOrder(includeDisabled_, table_);
    setTabOrder(table_, details_);
    auto* find = new QShortcut(QKeySequence::Find, this);
    find->setContext(Qt::WidgetWithChildrenShortcut);
    find->setProperty("mgKeyId", QStringLiteral("generators.find"));
    find->setProperty("mgKeyLabel", tr("Find strategy"));
    connect(find, &QShortcut::activated, this, [this] { search_->setFocus(Qt::ShortcutFocusReason); search_->selectAll(); });

    connect(search_, &QLineEdit::textChanged, this, &GeneratorBrowserPanel::refreshList);
    for (auto* c : {category_, role_, policy_}) connect(c, &QComboBox::currentIndexChanged, this, &GeneratorBrowserPanel::refreshList);
    connect(includeDisabled_, &QCheckBox::toggled, this, &GeneratorBrowserPanel::refreshList);
    connect(table_->selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this](const QModelIndex& cur) {
        const gen::StrategyInfo* s = model_->at(cur.row());
        showStrategy(s ? qs(s->id) : QString());
    });
    connect(pin_, &QCheckBox::toggled, this, &GeneratorBrowserPanel::setPinned);
    connect(seed_, &QSpinBox::valueChanged, this, [this](int v) {
        if (!selected_.isEmpty() && pin_->isChecked()) { pins_[selected_.toStdString()] = static_cast<std::uint64_t>(v); savePins(); }
    });
    connect(previewBtn_, &QPushButton::clicked, this, [this] { clickPreview(false); });
    connect(auditionBtn_, &QPushButton::clicked, this, [this] { clickPreview(true); });
    connect(stopBtn_, &QPushButton::clicked, this, &GeneratorBrowserPanel::stopPreview);
    connect(keepA_, &QPushButton::clicked, this, [this] { keepCandidate(0); });
    connect(keepB_, &QPushButton::clicked, this, [this] { keepCandidate(1); });
    connect(applyBtn_, &QPushButton::clicked, this, [this] { applyNow(); });
    connect(exportBtn_, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tr("Export preview as MIDI"), QString(), tr("MIDI files (*.mid)"));
        if (!path.isEmpty()) exportPreview(path);
    });
    connect(resetBtn_, &QPushButton::clicked, this, &GeneratorBrowserPanel::resetParams);
    connect(doc_, &StudioDocument::changed, this, &GeneratorBrowserPanel::refreshTargets);
    refreshTargets();
    refreshList();
    // Pins from settings (invalid content is ignored with a status message).
    {
        const QString text = openSettings(settingsFile_)->value(kPinsKey).toString();
        if (!text.isEmpty()) {
            auto p = gen::parsePinsText(text.toStdString());
            if (p) pins_ = p.value();
            else setStatus(tr("Pinned seeds ignored: [%1] %2").arg(qs(p.error().code), qs(p.error().message)));
        }
    }

    updateActions();
}

GeneratorBrowserPanel::~GeneratorBrowserPanel() {
    ++previewNumber_;
    previewWorker_.clear();
    previewWorker_.waitForDone();  // the worker uses this panel until it has handed over its result
}

QString GeneratorBrowserPanel::statusText() const { return status_->text(); }
void GeneratorBrowserPanel::setStatus(const QString& s) { status_->setText(s); }

void GeneratorBrowserPanel::refreshList() {
    QElapsedTimer t;
    t.start();
    gen::StrategyQuery q;
    q.text = search_->text().toStdString();
    q.category = category_->currentData().toString().toStdString();
    if (const QString r = role_->currentData().toString(); !r.isEmpty()) q.role = roleFromName(r.toStdString()).value();
    if (const QString p = policy_->currentData().toString(); !p.isEmpty()) q.seedPolicy = gen::parseSeedPolicy(p.toStdString()).value();
    q.includeDisabled = includeDisabled_->isChecked();
    const QString keep = selected_;
    model_->setStrategies(gen::findStrategies(gen::GeneratorRegistry::builtin(), q));
    if (const int row = model_->rowOf(keep); row >= 0) table_->selectRow(row);
    lastFilterMs_ = static_cast<double>(t.nsecsElapsed()) / 1e6;
    if (model_->rowCount() == 0) setStatus(tr("No strategy matches the search and filters."));
    else setStatus(tr("%n strategies listed.", nullptr, model_->rowCount()));
}

bool GeneratorBrowserPanel::selectStrategy(const QString& id) {
    int row = model_->rowOf(id);
    if (row < 0) {  // clear filters so the strategy becomes visible
        search_->clear();
        category_->setCurrentIndex(0);
        role_->setCurrentIndex(0);
        policy_->setCurrentIndex(0);
        includeDisabled_->setChecked(true);
        row = model_->rowOf(id);
    }
    if (row < 0) return false;
    table_->setCurrentIndex(model_->index(row, 0));
    table_->selectRow(row);
    if (selected_ != id) showStrategy(id);
    return selected_ == id;
}

void GeneratorBrowserPanel::showStrategy(const QString& id) {
    if (selected_ != id) guardNote_->hide();  // MG-1544: the note was about the preview of another strategy
    selected_ = id;
    preview_.reset();
    if (giveUpPreview()) setStatus(tr("Preview discarded."));
    auto info = gen::GeneratorRegistry::builtin().info(id.toStdString());
    if (id.isEmpty() || !info) {
        details_->clear();
        rebuildParams(gen::StrategyInfo{});
        previewRole_->clear();
        updateActions();
        return;
    }
    const auto& s = info.value();
    QStringList lines;
    lines << QString("%1 (%2), version %3").arg(qs(s.name), qs(s.id)).arg(s.version);
    lines << tr("Category: %1").arg(qs(s.category));
    lines << tr("Roles: %1").arg(rolesText(s));
    lines << tr("Seed policy: %1").arg(qs(gen::seedPolicyName(s.seedPolicy)));
    if (s.seedPolicy != gen::SeedPolicy::Open) lines << tr("Seed policy reason: %1").arg(qs(s.seedPolicyReason));
    lines << tr("Enabled: %1").arg(gen::GeneratorRegistry::builtin().enabled(s.id) ? tr("yes") : tr("no"));
    lines << QString() << qs(s.description) << QString() << tr("Provenance: %1").arg(qs(s.provenance));
    if (!s.params.empty()) {
        lines << QString() << tr("Parameters:");
        for (const auto& p : s.params) lines << QString("  %1: %2 .. %3 (default %4) - %5").arg(qs(p.name)).arg(p.min).arg(p.max).arg(p.def).arg(qs(p.description));
    }
    details_->setPlainText(lines.join('\n'));
    rebuildParams(s);
    previewRole_->clear();
    for (auto r : s.roles) previewRole_->addItem(qs(roleName(r)), qs(roleName(r)));
    {
        const QSignalBlocker b1(pin_), b2(seed_);
        auto it = pins_.find(s.id);
        pin_->setChecked(it != pins_.end());
        if (it != pins_.end()) seed_->setValue(static_cast<int>(std::min<std::uint64_t>(it->second, INT_MAX)));
    }
    updateActions();
}

void GeneratorBrowserPanel::rebuildParams(const gen::StrategyInfo& s) {
    while (paramForm_->rowCount() > 0) paramForm_->removeRow(0);
    paramBoxes_.clear();
    for (const auto& p : s.params) {
        auto* box = new QDoubleSpinBox(params_);
        box->setObjectName(qs("generatorParam_" + p.name));
        box->setAccessibleName(tr("Parameter %1").arg(qs(p.name)));
        box->setToolTip(qs(p.description));
        // An opt-in parameter states whether it is whole-numbered (MG-621); the others are judged by their bounds (MG-1263).
        const bool integral = p.optIn ? p.integer : p.min == std::floor(p.min) && p.max == std::floor(p.max) && p.def == std::floor(p.def);
        box->setDecimals(integral ? 0 : 3);
        box->setSingleStep(integral ? 1.0 : (p.max - p.min) / 20.0);
        box->setRange(p.min, p.max);
        box->setValue(p.def);
        paramForm_->addRow(qs(p.name), box);
        paramBoxes_[p.name] = box;
    }
}

void GeneratorBrowserPanel::resetParams() {
    auto info = gen::GeneratorRegistry::builtin().info(selected_.toStdString());
    if (!info) return;
    for (const auto& p : info.value().params)
        if (auto it = paramBoxes_.find(p.name); it != paramBoxes_.end()) it->second->setValue(p.def);
    setStatus(tr("Parameters reset to their declared defaults."));
}

void GeneratorBrowserPanel::refreshTargets() {
    const QVariant keep = target_->currentData();
    const QSignalBlocker b(target_);
    target_->clear();
    target_->addItem(tr("New track (or first track of the role)"), QVariant::fromValue<qulonglong>(0));
    for (const auto& t : doc_->comp().tracks)
        target_->addItem(QString("%1 (%2)%3").arg(qs(t.name), qs(roleName(t.role)), t.locked ? tr(" - locked") : QString()), QVariant::fromValue<qulonglong>(t.id));
    const int idx = keep.isValid() ? target_->findData(keep) : 0;
    target_->setCurrentIndex(idx >= 0 ? idx : 0);
}

void GeneratorBrowserPanel::setTargetTrack(StableId id) {
    refreshTargets();
    const int idx = target_->findData(QVariant::fromValue<qulonglong>(id));
    target_->setCurrentIndex(idx >= 0 ? idx : 0);
}

gen::PreviewRequest GeneratorBrowserPanel::currentRequest() const {
    gen::PreviewRequest r;
    r.strategy = selected_.toStdString();
    for (const auto& [name, box] : paramBoxes_) r.params[name] = box->value();
    r.seed = static_cast<std::uint64_t>(seed_->value());
    if (const QString role = previewRole_->currentData().toString(); !role.isEmpty()) {
        auto parsed = roleFromName(role.toStdString());
        if (parsed) r.role = parsed.value();
    }
    r.startBar = startBar_->value();
    r.bars = bars_->value();
    return r;
}

bool GeneratorBrowserPanel::giveUpPreview() {
    ++previewNumber_;
    previewWorker_.clear();  // what has not begun is never computed
    runningRequest_.reset();
    auditionPending_ = false;
    return std::exchange(previewRunning_, false);
}

namespace {
bool sameRequest(const gen::PreviewRequest& a, const gen::PreviewRequest& b) {
    return a.strategy == b.strategy && a.params == b.params && a.seed == b.seed && a.role == b.role && a.startBar == b.startBar && a.bars == b.bars;
}
}  // namespace

bool GeneratorBrowserPanel::clickPreview(bool audition) {
    if (previewRunning_ && runningRequest_ && sameRequest(*runningRequest_, currentRequest())) {
        giveUpPreview();  // MG-1549: a repeat click cancels; the late result is never shown or played
        setStatus(tr("Preview cancelled."));
        updateActions();
        return false;
    }
    return audition ? startAudition() : startPreview();
}

bool GeneratorBrowserPanel::startAudition() {
    auditionClock_.start();
    if (!startPreview()) return false;
    auditionPending_ = true;
    setStatus(tr("Preparing the audition of %1...").arg(selected_));
    return true;
}

bool GeneratorBrowserPanel::auditionPlaying() const {
    return transport_ && transport_->isOwner(transport::TransportOwner::InstrumentPreview) && transport_->player()->isPlaying();
}

void GeneratorBrowserPanel::playAudition() {
    auditionPending_ = false;
    if (!preview_) return;
    if (!transport_) {
        setStatus(statusText() + tr(" Audio is unavailable here: the preview is shown, not played."));
        return;
    }
    const Composition c = gen::previewComposition(*preview_, doc_->comp());  // a copy: the song is never touched
    const QString key = qs(preview_->fingerprint);
    if (transport_->isOwner(transport::TransportOwner::InstrumentPreview)) transport_->stop();  // a new audition replaces the last
    auto st = transport_->claimAndLoad(transport::TransportOwner::InstrumentPreview, tr("generator audition"), key, c);
    if (!st.ok()) {
        setStatus(tr("Audition refused: [%1] %2").arg(qs(st.error().code), qs(st.error().message)));
        return;
    }
    transport_->seek(c.timeMap.tickToSeconds(c.timeMap.barToTick(preview_->request.startBar)));
    auto played = transport_->play();
    if (!played.ok()) {
        setStatus(tr("Audition refused: [%1] %2").arg(qs(played.error().code), qs(played.error().message)));
        return;
    }
    lastAuditionMs_ = static_cast<double>(auditionClock_.nsecsElapsed()) / 1e6;
    setStatus(tr("Auditioning %1 (seed %2) through the transport, started %3 ms after the click - the document is unchanged.")
                  .arg(selected_)
                  .arg(static_cast<qulonglong>(preview_->request.seed))
                  .arg(lastAuditionMs_, 0, 'f', 0));
}

bool GeneratorBrowserPanel::startPreview() {
    giveUpPreview();
    preview_.reset();
    guardNote_->hide();
    if (selected_.isEmpty()) { setStatus(tr("Select a strategy first.")); updateActions(); return false; }
    const std::uint64_t number = previewNumber_;
    previewRunning_ = true;
    setStatus(tr("Previewing %1...").arg(selected_));
    updateActions();
    const gen::PreviewRequest wanted = currentRequest();
    runningRequest_ = wanted;
    previewWorker_.start([this, number, run = previewFunction_, request = wanted, context = gen::contextFromComposition(doc_->comp(), wanted.startBar)] {
        if (number != previewNumber_) return;
        auto result = run ? run(request, context) : gen::previewStrategy(request, context);
        QString note = result ? guardNote(result.value(), context) : QString();
        QMetaObject::invokeMethod(this, [this, number, result = std::move(result), note = std::move(note)] { showPreviewResult(number, result, note); }, Qt::QueuedConnection);
    });
    return true;
}

void GeneratorBrowserPanel::stopPreview() {
    if (giveUpPreview()) setStatus(tr("Preview discarded."));
    updateActions();
}

bool GeneratorBrowserPanel::previewNow() {
    if (!startPreview()) return false;
    previewWorker_.waitForDone();
    QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);  // the result that the worker handed over
    return preview_.has_value();
}

QString GeneratorBrowserPanel::guardNoteText() const { return guardNote_->isHidden() ? QString() : guardNote_->text(); }

QString GeneratorBrowserPanel::guardNote(const gen::StrategyPreview& p, const gen::Context& context) {
    // The same lines the guard looks at in a generated song: pad and bass, unless the engine holds its note on purpose.
    const std::string& id = p.request.strategy;
    if ((p.role != TrackRole::Pad && p.role != TrackRole::Bass) || id.find("pedal") != std::string::npos || id.find("drone") != std::string::npos) return {};
    const auto findings = gen::padBassFindings(p.notes, context.timeMap, p.request.startBar, p.request.bars);
    if (findings.empty()) return {};
    QStringList why;
    for (const auto& f : findings) {
        const QString pitch = qs(theory::midiPitchName(f.pitch));
        why << (f.code == "pad_bass.long_run" ? tr("from bar %1 it stays on %2 for more than 4 bars") : tr("the 8 bars from bar %1 have only %2")).arg(f.bar + 1).arg(pitch);
    }
    const gen::RoleLane lane = gen::roleLane(gen::RoleSpec{p.role, id});
    const std::vector<Note> repaired = gen::guardPadBassLine(p.notes, context, p.request.startBar, p.request.bars, lane.low, lane.high);
    QStringList changes;
    for (const Note& n : repaired) {
        const auto from = std::find_if(p.notes.begin(), p.notes.end(), [&](const Note& o) { return o.start <= n.start && o.end() > n.start && o.pitch == n.pitch; });
        if (from != p.notes.end()) continue;
        const auto was = std::find_if(p.notes.begin(), p.notes.end(), [&](const Note& o) { return o.start <= n.start && o.end() > n.start; });
        if (was == p.notes.end()) continue;
        changes << tr("bar %1: %2 becomes %3").arg(context.timeMap.tickToBar(n.start).bar + 1).arg(qs(theory::midiPitchName(was->pitch)), qs(theory::midiPitchName(n.pitch)));
    }
    const auto shortened = [](QStringList list) {
        constexpr int kShown = 4;
        const int more = static_cast<int>(list.size()) - kShown;
        if (more > 0) list = list.mid(0, kShown) << tr("and %1 more").arg(more);
        return list.join(QStringLiteral("; "));
    };
    QString what = changes.isEmpty() ? tr("no pitch") : shortened(changes);
    if (repaired.size() > p.notes.size()) what += tr("; long notes split, %1 more notes").arg(repaired.size() - p.notes.size());
    return tr("Pad and bass guard (off, nothing was changed). Why it would act: %1. What it would change: %2. A held or repeated note can be intended.")
        .arg(shortened(why), what);
}

void GeneratorBrowserPanel::showPreviewResult(std::uint64_t number, const Result<gen::StrategyPreview>& p, const QString& guardNote) {
    if (number != previewNumber_) return;  // given up: never shown
    previewRunning_ = false;
    runningRequest_.reset();
    const bool audition = std::exchange(auditionPending_, false);
    if (!p) {
        setStatus(tr("Preview refused: [%1] %2").arg(qs(p.error().code), qs(p.error().message)));
        updateActions();
        return;
    }
    preview_ = p.value();
    setStatus(tr("Preview of %1 (seed %2): %3 notes, sha256 %4 - the document is unchanged.")
                  .arg(selected_)
                  .arg(static_cast<qulonglong>(preview_->request.seed))
                  .arg(static_cast<qulonglong>(preview_->notes.size()))
                  .arg(qs(preview_->fingerprint)));
    guardNote_->setText(guardNote);
    guardNote_->setVisible(!guardNote.isEmpty());
    updateActions();
    if (audition) {
        auditionPending_ = true;
        playAudition();
    }
}

bool GeneratorBrowserPanel::keepCandidate(int slot) {
    if (!preview_ || slot < 0 || slot > 1) { setStatus(tr("Preview first, then keep it as a candidate.")); return false; }
    candidates_[static_cast<std::size_t>(slot)] = Candidate{*preview_, analysis::computeSymbolicMetrics(gen::previewComposition(*preview_, doc_->comp()))};
    if (candidates_[0] && candidates_[1]) {
        diff_->setDifferences(analysis::candidateDifferences(candidates_[0]->metrics, candidates_[1]->metrics));
        setStatus(tr("Comparing A (%1, seed %2) with B (%3, seed %4): measured metric values and differences, largest first.")
                      .arg(qs(candidates_[0]->preview.request.strategy))
                      .arg(static_cast<qulonglong>(candidates_[0]->preview.request.seed))
                      .arg(qs(candidates_[1]->preview.request.strategy))
                      .arg(static_cast<qulonglong>(candidates_[1]->preview.request.seed)));
    } else {
        setStatus(tr("Kept as candidate %1.").arg(slot == 0 ? "A" : "B"));
    }
    return true;
}

bool GeneratorBrowserPanel::applyNow(QString* error) {
    if (!preview_) {
        const QString e = tr("Preview first, then apply.");
        setStatus(e);
        if (error) *error = e;
        return false;
    }
    StableId target = static_cast<StableId>(target_->currentData().toULongLong());
    if (target != 0) {
        bool found = false;
        for (const auto& trk : doc_->comp().tracks) if (trk.id == target) found = true;
        if (!found) target = 0;
    }
    const gen::StrategyPreview previewed = *preview_;
    QString err;
    const bool ok = doc_->apply(tr("Apply %1").arg(selected_), [&](Composition& c) -> Status {
        // MG-1608: exactly the previewed notes, or a refusal (preview.differs) with the song unchanged.
        auto r = gen::applyPreviewExact(c, previewed, target);
        if (!r) return Status::fail(r.error().code, "[" + r.error().code + "] " + r.error().message);
        return okStatus();
    }, &err);
    if (!ok) {
        setStatus(tr("Apply refused: %1 (the document is unchanged)").arg(err));
        if (error) *error = err;
        return false;
    }
    setStatus(tr("Applied %1 (seed %2) to bars %3-%4 as one undoable step.")
                  .arg(selected_)
                  .arg(static_cast<qulonglong>(preview_->request.seed))
                  .arg(preview_->request.startBar)
                  .arg(preview_->request.startBar + preview_->request.bars - 1));
    return true;
}

bool GeneratorBrowserPanel::exportPreview(const QString& path, QString* error) {
    if (!preview_) { if (error) *error = tr("Preview first, then export."); setStatus(tr("Preview first, then export.")); return false; }
    midi::SmfExportReport midiReport;
    const auto bytes = midi::writeSmf(midi::compositionToSmf(gen::previewComposition(*preview_, doc_->comp()), midi::SmfExportVersion::V3, &midiReport));
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size())) != static_cast<qint64>(bytes.size()) || !f.commit()) {
        if (error) *error = f.errorString();
        setStatus(tr("Export failed: %1").arg(f.errorString()));
        return false;
    }
    // MG-4193: what the file could not keep, in the lines the command line prints for the same preview.
    QString message = tr("Exported the preview to %1.").arg(path);
    for (const auto& line : exporter::midiExportReportText(QFileInfo(path).fileName().toStdString(), midiReport)) message += QLatin1Char('\n') + qs(line);
    if (const std::string note = privateFileNote(doc_->presentPrivateMarks()); !note.empty()) message += QLatin1Char('\n') + qs(note);  // MG-4340
    setStatus(message);
    return true;
}

void GeneratorBrowserPanel::setPinned(bool on) {
    if (selected_.isEmpty()) return;
    if (on) pins_[selected_.toStdString()] = static_cast<std::uint64_t>(seed_->value());
    else pins_.erase(selected_.toStdString());
    savePins();
    setStatus(on ? tr("Seed %1 pinned for %2.").arg(seed_->value()).arg(selected_) : tr("Seed unpinned for %1.").arg(selected_));
}

void GeneratorBrowserPanel::savePins() {
    auto st = openSettings(settingsFile_);
    st->setValue(kPinsKey, qs(gen::pinsJson(pins_).dump()));
    st->sync();
}

void GeneratorBrowserPanel::updateActions() {
    const bool has = !selected_.isEmpty();
    previewBtn_->setEnabled(has);
    auditionBtn_->setEnabled(has);
    stopBtn_->setEnabled(previewRunning_);
    resetBtn_->setEnabled(has);
    pin_->setEnabled(has);
    const bool pv = preview_.has_value();
    keepA_->setEnabled(pv);
    keepB_->setEnabled(pv);
    applyBtn_->setEnabled(pv);
    exportBtn_->setEnabled(pv);
}

bool GeneratorBrowserPanel::eventFilter(QObject* watched, QEvent* event) {
    if (watched == table_ && event->type() == QEvent::KeyPress) {
        const auto* k = static_cast<QKeyEvent*>(event);
        if (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter) { startPreview(); return true; }
    }
    return QWidget::eventFilter(watched, event);
}

}  // namespace mg::gui
