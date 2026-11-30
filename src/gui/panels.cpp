#include "panels.h"
#include "editors.h"
#include <memory>
#include <QSignalBlocker>
#include <QSettings>

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrent>

#include "midigenesis/ai/ai.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/worker.h"

namespace mg::gui {

// ---------------- MG-108 ----------------
CompositionWizard::CompositionWizard(QWidget* parent) : QDialog(parent) {
    setObjectName("compositionWizard");
    setWindowTitle(tr("New composition"));
    setAccessibleName(tr("Composition wizard"));
    auto* form = new QFormLayout;
    prompt_ = new QPlainTextEdit(this);
    prompt_->setAccessibleName(tr("Prompt"));
    prompt_->setPlaceholderText(tr("Describe the music, e.g. 'dark progressive trance at 128 BPM in D minor, 5 minutes'"));
    genre_ = new QComboBox(this);
    genre_->setAccessibleName(tr("Genre"));
    for (const auto& p : gen::genrePresets()) genre_->addItem(QString::fromStdString(p.name), QString::fromStdString(p.id));
    key_ = new QComboBox(this);
    key_->setAccessibleName(tr("Key"));
    for (int k = 0; k < 12; ++k) key_->addItem(QString::fromStdString(theory::spellPitchClass(k, k == 1 || k == 3 || k == 6 || k == 8 || k == 10)), k);
    scale_ = new QComboBox(this);
    scale_->setAccessibleName(tr("Scale"));
    for (const char* s : {"major", "minor", "dorian", "phrygian", "lydian", "mixolydian", "harmonic_minor"}) scale_->addItem(s, s);
    tempo_ = new QSpinBox(this);
    tempo_->setAccessibleName(tr("Tempo (BPM)"));
    tempo_->setRange(20, 300);  // wider than allowed so validation can report out-of-range input
    tempo_->setValue(120);
    duration_ = new QSpinBox(this);
    duration_->setAccessibleName(tr("Duration (seconds)"));
    duration_->setRange(0, 7200);
    duration_->setValue(180);
    seed_ = new QSpinBox(this);
    seed_->setAccessibleName(tr("Seed"));
    seed_->setRange(0, 2'000'000'000);
    seed_->setValue(1);
    complexity_ = new QSlider(Qt::Horizontal, this);
    complexity_->setAccessibleName(tr("Complexity"));
    complexity_->setRange(0, 100);
    complexity_->setValue(50);
    creativity_ = new QSlider(Qt::Horizontal, this);
    creativity_->setAccessibleName(tr("Creativity"));
    creativity_->setRange(0, 100);
    creativity_->setValue(50);
    instruments_ = new QListWidget(this);
    instruments_->setAccessibleName(tr("Instruments"));
    for (int r = 0; r <= static_cast<int>(TrackRole::Brass); ++r) {
        auto* it = new QListWidgetItem(QString::fromStdString(roleName(static_cast<TrackRole>(r))), instruments_);
        it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
        it->setCheckState(Qt::Unchecked);
    }
    estimate_ = new QLabel(this);
    estimate_->setObjectName("barEstimate");
    estimate_->setAccessibleName(tr("Bar estimate"));
    llm_ = new QCheckBox(tr("Plan with local LLM"), this);
    llm_->setObjectName("planWithLocalLlm");
    llm_->setAccessibleName(tr("Plan with local LLM"));
    setLocalLlmAvailable(false, tr("No approved loopback LLM endpoint is configured in the Model manager."));
    auto* compile = new QPushButton(tr("Apply prompt"), this);
    compile->setAccessibleName(tr("Apply prompt to fields"));
    connect(compile, &QPushButton::clicked, this, &CompositionWizard::applyPrompt);
    form->addRow(tr("Prompt"), prompt_);
    form->addRow(QString(), compile);
    form->addRow(tr("Genre"), genre_);
    form->addRow(tr("Key"), key_);
    form->addRow(tr("Scale"), scale_);
    form->addRow(tr("Tempo"), tempo_);
    form->addRow(tr("Duration (s)"), duration_);
    form->addRow(tr("Seed"), seed_);
    form->addRow(tr("Complexity"), complexity_);
    form->addRow(tr("Creativity"), creativity_);
    form->addRow(tr("Instruments"), instruments_);
    form->addRow(QString(), estimate_);
    form->addRow(QString(), llm_);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (validate().isEmpty()) accept(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(buttons);
    for (auto* w : std::initializer_list<QObject*>{tempo_, duration_}) connect(qobject_cast<QSpinBox*>(w), &QSpinBox::valueChanged, this, &CompositionWizard::updateEstimate);
    updateEstimate();
}

void CompositionWizard::updateEstimate() { estimate_->setText(barEstimateText()); }

QString CompositionWizard::promptText() const { return prompt_->toPlainText(); }
std::uint64_t CompositionWizard::seed() const { return static_cast<std::uint64_t>(seed_->value()); }
void CompositionWizard::setLocalLlmAvailable(bool available, const QString& note) {
    if (!available) llm_->setChecked(false);
    llm_->setEnabled(available);
    llm_->setToolTip(available ? tr("Sends the prompt to %1; falls back to the offline planner on any failure. The result is labelled with its provenance.").arg(note) : note);
}
bool CompositionWizard::planWithLlm() const { return llm_->isEnabled() && llm_->isChecked(); }

QString CompositionWizard::barEstimateText() const {
    double bars = duration_->value() * tempo_->value() / 60.0 / 4.0;
    return tr("≈ %1 bars (approximate, assuming 4/4)").arg(static_cast<int>(std::lround(bars)));
}

QStringList CompositionWizard::validate() const {
    QStringList e;
    if (tempo_->value() < 40 || tempo_->value() > 200) e << tr("Tempo must be between 40 and 200 BPM.");
    if (duration_->value() < 60 || duration_->value() > 1200) e << tr("Duration must be between 1 and 20 minutes.");
    if (prompt_->toPlainText().size() > 4000) e << tr("Prompt is too long (max 4000 characters).");
    return e;
}

void CompositionWizard::applyPrompt() {
    auto c = ai::compilePrompt(prompt_->toPlainText().toStdString());
    conflicts_.clear();
    for (auto& s : c.conflicts) conflicts_ << QString::fromStdString(s);
    if (c.genre) { int i = genre_->findData(QString::fromStdString(*c.genre)); if (i >= 0) genre_->setCurrentIndex(i); }
    if (c.tempo) tempo_->setValue(static_cast<int>(std::lround(*c.tempo)));
    if (c.key) { key_->setCurrentIndex(c.key->tonic); int s = scale_->findData(QString::fromStdString(c.key->scale)); if (s >= 0) scale_->setCurrentIndex(s); }
    if (c.durationSeconds) duration_->setValue(static_cast<int>(std::lround(*c.durationSeconds)));
    complexity_->setValue(static_cast<int>(c.complexity * 100));
    creativity_->setValue(static_cast<int>(c.creativity * 100));
    for (TrackRole r : c.instruments)
        for (int i = 0; i < instruments_->count(); ++i)
            if (instruments_->item(i)->text().toStdString() == roleName(r)) instruments_->item(i)->setCheckState(Qt::Checked);
    updateEstimate();
}

gen::ComposeRequest CompositionWizard::request() const {
    ai::ConstraintSet c;
    c.genre = genre_->currentData().toString().toStdString();
    c.tempo = tempo_->value();
    c.key = KeySignature{key_->currentData().toInt(), scale_->currentData().toString().toStdString()};
    c.durationSeconds = duration_->value();
    for (int i = 0; i < instruments_->count(); ++i)
        if (instruments_->item(i)->checkState() == Qt::Checked) { auto r = roleFromName(instruments_->item(i)->text().toStdString()); if (r) c.instruments.push_back(r.value()); }
    auto plan = ai::planFromConstraints(c, static_cast<std::uint64_t>(seed_->value()));
    gen::ComposeRequest req = plan ? ai::requestFromPlan(plan.value(), static_cast<std::uint64_t>(seed_->value())) : gen::ComposeRequest{};
    req.title = prompt_->toPlainText().left(60).toStdString();
    if (req.title.empty()) req.title = "Untitled";
    return req;
}

// ---------------- MG-114 ----------------
VariationBrowser::VariationBrowser(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("variationBrowser");
    setAccessibleName(tr("Variation browser"));
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Candidates"));
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({tr("Candidate"), tr("Score"), tr("Seed"), tr("Lineage")});
    auto* use = new QPushButton(tr("Use selected"), this);
    use->setAccessibleName(tr("Use selected candidate"));
    connect(use, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) useCandidate(static_cast<std::size_t>(table_->currentRow())); });
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(table_);
    lay->addWidget(use);
}
void VariationBrowser::setCandidates(std::vector<evo::Candidate> c) {
    cands_ = std::move(c);
    table_->setRowCount(static_cast<int>(cands_.size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& k = cands_[static_cast<std::size_t>(i)];
        table_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(k.id)));
        table_->setItem(i, 1, new QTableWidgetItem(QString::number(k.score, 'f', 3)));
        table_->setItem(i, 2, new QTableWidgetItem(QString::number(k.seed)));
        QStringList lin; for (auto& l : k.lineage) lin << QString::fromStdString(l);
        table_->setItem(i, 3, new QTableWidgetItem(lin.join(" | ")));
    }
}
std::vector<std::pair<std::string, double>> VariationBrowser::compare(std::size_t a, std::size_t b) const {
    std::vector<std::pair<std::string, double>> out;
    if (a >= cands_.size() || b >= cands_.size()) return out;
    auto ma = analysis::computeMetrics(cands_[a].comp), mb = analysis::computeMetrics(cands_[b].comp);
    for (std::size_t i = 0; i < ma.size(); ++i)
        if (!ma[i].unknown && !mb[i].unknown) out.push_back({ma[i].id, mb[i].value - ma[i].value});
    return out;
}
void VariationBrowser::useCandidate(std::size_t i) {
    if (i >= cands_.size()) return;
    doc_->setComposition(cands_[i].comp, tr("Use variant %1").arg(QString::fromStdString(cands_[i].id)));
}

// ---------------- MG-115 ----------------
QualityDashboard::QualityDashboard(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("qualityDashboard");
    setAccessibleName(tr("Quality dashboard"));
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Metrics"));
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({tr("Metric"), tr("Value"), tr("Weight"), tr("Explanation")});
    table_->horizontalHeader()->setStretchLastSection(true);
    auto* lay = new QVBoxLayout(this);
    auto* note = new QLabel(tr("Metrics are explained estimates, not aesthetic judgements."), this);
    note->setWordWrap(true);
    lay->addWidget(note);
    lay->addWidget(table_);
    profile_ = analysis::weightProfileFor("progressive_trance").value();
    connect(doc_, &StudioDocument::changed, this, &QualityDashboard::refresh, Qt::QueuedConnection);
    refresh();
}
void QualityDashboard::refresh() {
    auto p = doc_->comp().metadata.find("preset");
    if (p != doc_->comp().metadata.end()) { auto w = analysis::weightProfileFor(p->second); if (w) profile_ = w.value(); }
    auto m = analysis::computeMetrics(doc_->comp());
    table_->setRowCount(static_cast<int>(m.size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& r = m[static_cast<std::size_t>(i)];
        table_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(r.id)));
        auto* v = new QTableWidgetItem(r.unknown ? tr("unknown") : QString::number(r.value, 'f', 3));
        if (r.unknown) v->setToolTip(tr("Not enough data: excluded from the composite score, not counted as zero."));
        table_->setItem(i, 1, v);
        auto it = profile_.weights.find(r.id);
        table_->setItem(i, 2, new QTableWidgetItem(QString::number(it == profile_.weights.end() ? 0.0 : it->second, 'f', 3)));
        table_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(r.explanation)));
    }
    rank();
}
int QualityDashboard::metricRows() const { return table_->rowCount(); }
int QualityDashboard::unknownWarnings() const {
    int n = 0;
    for (int i = 0; i < table_->rowCount(); ++i) if (table_->item(i, 1) && table_->item(i, 1)->text() == tr("unknown")) ++n;
    return n;
}
void QualityDashboard::setWeight(const std::string& metric, double w) {
    profile_.weights[metric] = std::max(0.0, w);
    rank();
}
void QualityDashboard::rank() {
    ranking_.clear();
    if (!cands_) return;
    std::vector<std::pair<double, std::size_t>> s;
    for (std::size_t i = 0; i < cands_->size(); ++i) s.push_back({analysis::compositeScore(analysis::computeMetrics((*cands_)[i].comp), profile_).score, i});
    std::stable_sort(s.begin(), s.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (auto& [sc, i] : s) ranking_.push_back(i);
}

// ---------------- MG-116 ----------------
JobManager::JobManager(QWidget* parent) : QWidget(parent) {
    setObjectName("jobManager");
    setAccessibleName(tr("Job manager"));
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Jobs"));
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({tr("Job"), tr("State"), tr("Progress")});
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(table_);
}
JobManager::~JobManager() {
    for (auto& [id, j] : jobs_) { j.cancel->store(true); if (j.watcher) j.watcher->waitForFinished(); }
}
int JobManager::start(const QString& name, JobFn fn, int timeoutMs, int retries) {
    int id = next_++;
    jobs_[id] = {name, std::move(fn), std::make_shared<std::atomic<bool>>(false), std::make_shared<std::atomic<int>>(0), "queued", retries, timeoutMs, nullptr};
    table_->insertRow(table_->rowCount());
    launch(id);
    return id;
}
void JobManager::launch(int id) {
    Job& j = jobs_[id];
    j.state = "running";
    j.cancel->store(false);
    auto* w = new QFutureWatcher<QString>(this);
    j.watcher = w;
    auto cancel = j.cancel;
    auto progress = j.progress;
    JobFn fn = j.fn;
    connect(w, &QFutureWatcher<QString>::finished, this, [this, id, w] {
        Job& jj = jobs_[id];
        QString err = w->result();
        if (jj.state == "timeout" || jj.cancel->load()) { if (jj.state != "timeout") jj.state = "cancelled"; }
        else if (err.isEmpty()) { jj.state = "done"; jj.progress->store(100); }
        else if (jj.retries > 0) { --jj.retries; refreshRow(id); launch(id); return; }
        else jj.state = "failed";
        refreshRow(id);
        emit jobFinished(id, jj.state);
    });
    w->setFuture(QtConcurrent::run([fn, cancel, progress] { return fn(JobContext{cancel.get(), progress.get()}); }));
    if (j.timeoutMs > 0)
        QTimer::singleShot(j.timeoutMs, this, [this, id] { Job& jj = jobs_[id]; if (jj.state == "running") { jj.state = "timeout"; jj.cancel->store(true); } });
    refreshRow(id);
}
void JobManager::cancel(int id) { auto it = jobs_.find(id); if (it != jobs_.end()) it->second.cancel->store(true); }
QString JobManager::state(int id) const { auto it = jobs_.find(id); return it == jobs_.end() ? QString() : it->second.state; }
int JobManager::progress(int id) const { auto it = jobs_.find(id); return it == jobs_.end() ? 0 : it->second.progress->load(); }
bool JobManager::waitFor(int id, int ms) {
    QElapsedTimer t; t.start();
    while (t.elapsed() < ms) {
        QString s = state(id);
        if (s != "running" && s != "queued") return true;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return false;
}
void JobManager::refreshRow(int id) {
    int row = id - 1;
    if (row >= table_->rowCount()) return;
    const Job& j = jobs_[id];
    table_->setItem(row, 0, new QTableWidgetItem(j.name));
    table_->setItem(row, 1, new QTableWidgetItem(j.state));
    table_->setItem(row, 2, new QTableWidgetItem(QString::number(j.progress->load()) + "%"));
}

// ---------------- MG-117 ----------------
ModelManager::ModelManager(const QString& manifestDir, const QString& settingsFile, QWidget* parent)
    : QWidget(parent), manifestDir_(manifestDir), settingsFile_(settingsFile) {
    setObjectName("modelManager");
    setAccessibleName(tr("Model manager"));
    auto* lay = new QVBoxLayout(this);
    auto* info = new QLabel(tr("Algorithmic engines: %1 catalog strategies (always available offline). Optional models are never downloaded "
                               "automatically; an adapter can only connect after its license is approved in models/manifests.")
                                .arg(gen::GeneratorRegistry::builtin().size()), this);
    info->setWordWrap(true);
    lay->addWidget(info);
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Model manifest entries"));
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({tr("Entry"), tr("Kind"), tr("Supported"), tr("License status")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    const auto entries = qt::listManifestEntries(manifestDir_);  // read-only license records (MG-138: no neural adapters)
    table_->setRowCount(static_cast<int>(entries.size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& e = entries[static_cast<std::size_t>(i)];
        table_->setItem(i, 0, new QTableWidgetItem(e.name));
        table_->setItem(i, 1, new QTableWidgetItem(e.kind));
        table_->setItem(i, 2, new QTableWidgetItem(e.supported ? tr("yes") : tr("no (removed)")));
        auto* st = new QTableWidgetItem(e.approved ? tr("approved") : tr("blocked: ") + e.reason);
        st->setToolTip(e.reason);
        table_->setItem(i, 3, st);
    }
    lay->addWidget(table_);
    endpoint_ = new QLineEdit(this);
    endpoint_->setAccessibleName(tr("Local LLM endpoint"));
    endpoint_->setPlaceholderText("http://127.0.0.1:1234/v1  (optional local LLM on this machine)");
    status_ = new QLabel(tr("No endpoint configured; planning runs offline."), this);
    status_->setAccessibleName(tr("Endpoint status"));
    connect(endpoint_, &QLineEdit::editingFinished, this, [this] { setEndpoint(endpoint_->text()); });
    model_ = new QLineEdit(this);
    model_->setObjectName("localLlmModel");
    model_->setAccessibleName(tr("Local LLM model identifier"));
    model_->setPlaceholderText(tr("model id as reported by the local server (optional)"));
    test_ = new QPushButton(tr("Test connection"), this);
    test_->setObjectName("testLlmConnection");
    test_->setAccessibleName(tr("Test local LLM connection"));
    testResult_ = new QLabel(this);
    testResult_->setObjectName("llmTestResult");
    testResult_->setAccessibleName(tr("Local LLM connection test result"));
    testResult_->setWordWrap(true);
    connect(test_, &QPushButton::clicked, this, [this] { testConnection(); });
    // MG-139: networking mode and explicit provider allowlist (offline by default; persisted per user).
    {
        std::unique_ptr<QSettings> st(settingsFile_.isEmpty() ? new QSettings() : new QSettings(settingsFile_, QSettings::IniFormat));
        net_ = qt::loadNetworkSettings(*st);
    }
    mode_ = new QComboBox(this);
    mode_->setObjectName("networkMode");
    mode_->setAccessibleName(tr("Network mode"));
    mode_->addItem(tr("Offline (no network)"), int(qt::NetworkMode::Offline));
    mode_->addItem(tr("Local only (this machine)"), int(qt::NetworkMode::LocalOnly));
    mode_->addItem(tr("Approved remote providers (HTTPS allowlist)"), int(qt::NetworkMode::ApprovedRemote));
    mode_->setCurrentIndex(mode_->findData(int(net_.mode)));
    connect(mode_, &QComboBox::currentIndexChanged, this, [this](int i) { setNetworkMode(qt::NetworkMode(mode_->itemData(i).toInt())); });
    allowlist_ = new QListWidget(this);
    allowlist_->setObjectName("providerAllowlist");
    allowlist_->setAccessibleName(tr("Provider allowlist"));
    auto* addKnown = new QPushButton(tr("Add Anthropic API (official)"), this);
    addKnown->setObjectName("addAnthropicProvider");
    addKnown->setAccessibleName(tr("Add the official Anthropic API host to the allowlist"));
    connect(addKnown, &QPushButton::clicked, this, [this] { addKnownProvider("api.anthropic.com"); });
    auto* remove = new QPushButton(tr("Remove selected host"), this);
    remove->setObjectName("removeProvider");
    remove->setAccessibleName(tr("Remove the selected allowlist host"));
    connect(remove, &QPushButton::clicked, this, [this] { if (allowlist_->currentRow() >= 0) removeAllowlistEntry(allowlist_->currentRow()); });
    auto* netNote = new QLabel(tr("Networking is off unless you choose a mode. Remote providers must be HTTPS hosts you add here; "
                                  "nothing is contacted until you start a request."), this);
    netNote->setWordWrap(true);
    lay->addWidget(netNote);
    lay->addWidget(mode_);
    lay->addWidget(allowlist_);
    auto* hostRow = new QHBoxLayout();
    auto* customHost = new QLineEdit(this);
    customHost->setObjectName("customProviderHost");
    customHost->setAccessibleName(tr("Custom HTTPS provider host"));
    customHost->setPlaceholderText(tr("host name, e.g. llm.example.org (HTTPS only)"));
    auto* customPort = new QSpinBox(this);
    customPort->setObjectName("customProviderPort");
    customPort->setAccessibleName(tr("Custom HTTPS provider port"));
    customPort->setRange(1, 65535);
    customPort->setValue(443);
    auto* addHost = new QPushButton(tr("Add host"), this);
    addHost->setObjectName("addCustomProvider");
    addHost->setAccessibleName(tr("Add the custom HTTPS host to the allowlist"));
    connect(addHost, &QPushButton::clicked, this, [this, customHost, customPort] {
        if (addCustomHost(customHost->text(), customPort->value())) customHost->clear();
        else status_->setText(tr("Rejected host: use a public HTTPS host name without scheme, path or credentials."));
    });
    hostRow->addWidget(customHost);
    hostRow->addWidget(customPort);
    hostRow->addWidget(addHost);
    lay->addWidget(addKnown);
    lay->addLayout(hostRow);
    lay->addWidget(remove);
    refreshAllowlist();
    lay->addWidget(endpoint_);
    lay->addWidget(model_);
    lay->addWidget(status_);
    lay->addWidget(test_);
    lay->addWidget(testResult_);
    refreshLlmGate();
    auto* limits = new QLabel(tr("Resource limits for optional workers: 30 s per request, 8 MiB output, sandboxed experiments: 256 MiB / 5 s CPU."), this);
    limits->setWordWrap(true);
    lay->addWidget(limits);
}
int ModelManager::engineCount() const { return static_cast<int>(gen::GeneratorRegistry::builtin().size()); }
int ModelManager::manifestEntryCount() const { return table_->rowCount(); }
void ModelManager::persistNetwork() {
    std::unique_ptr<QSettings> st(settingsFile_.isEmpty() ? new QSettings() : new QSettings(settingsFile_, QSettings::IniFormat));
    qt::saveNetworkSettings(*st, net_);
    st->sync();
}
void ModelManager::refreshAllowlist() {
    allowlist_->clear();
    for (const auto& e : net_.allowlist) allowlist_->addItem(QString("%1:%2  %3").arg(e.host).arg(e.port).arg(e.label));
}
void ModelManager::setNetworkMode(qt::NetworkMode m) {
    net_.mode = m;
    const int idx = mode_->findData(int(m));
    if (mode_->currentIndex() != idx) {
        QSignalBlocker b(mode_);
        mode_->setCurrentIndex(idx);
    }
    persistNetwork();
    if (!endpoint_->text().isEmpty()) setEndpoint(endpoint_->text());
    refreshLlmGate();
}
void ModelManager::addKnownProvider(const QString& host) {
    for (const auto& k : qt::knownProviderEntries()) {
        if (k.host != host) continue;
        for (const auto& e : net_.allowlist) if (e.host == k.host && e.port == k.port) return;
        net_.allowlist.push_back(k);
        persistNetwork();
        refreshAllowlist();
        return;
    }
}
bool ModelManager::addCustomHost(const QString& host, int port) {
    // Bare host names only: a scheme, path, user-info or IP literal outside public space is refused (HTTPS is implied).
    QString h = host.trimmed().toLower();
    if (h.endsWith('.')) h.chop(1);
    if (h.isEmpty() || h.contains("://") || h.contains('/') || h.contains('@') || h.contains(':') || port < 1 || port > 65535) return false;
    qt::NetworkSettings probe;
    probe.mode = qt::NetworkMode::ApprovedRemote;
    probe.allowlist.push_back({h, port, tr("user-approved host"), false});
    if (!qt::evaluateEndpoint(QString("https://%1:%2/").arg(h).arg(port), probe).allowed) return false;
    for (const auto& e : net_.allowlist) if (e.host == h && e.port == port) return true;
    net_.allowlist.push_back(probe.allowlist.front());
    persistNetwork();
    refreshAllowlist();
    return true;
}
void ModelManager::removeAllowlistEntry(int index) {
    if (index < 0 || index >= int(net_.allowlist.size())) return;
    net_.allowlist.erase(net_.allowlist.begin() + index);
    persistNetwork();
    refreshAllowlist();
}
QString ModelManager::endpointStatus() const { return status_->text(); }
void ModelManager::setEndpoint(const QString& url) {
    endpoint_->setText(url);
    if (url.isEmpty()) status_->setText(tr("No endpoint configured; planning runs offline."));
    else {
        auto v = qt::validateLoopbackUrl(url);
        if (!v) status_->setText(tr("Rejected: %1").arg(QString::fromStdString(v.error().message)));
        else if (net_.mode == qt::NetworkMode::Offline)
            status_->setText(tr("Endpoint accepted (loopback). Not contacted: networking is off until you choose a network mode."));
        else status_->setText(tr("Endpoint accepted (loopback). Not contacted until you request a plan."));
    }
    refreshLlmGate();
}
void ModelManager::setModelName(const QString& model) { model_->setText(model); }
QString ModelManager::llmGateReason() const {
    const QString url = endpoint_->text().trimmed();
    if (url.isEmpty()) return tr("no local LLM endpoint configured");
    auto v = qt::validateLoopbackUrl(url);
    if (!v) return QString::fromStdString(v.error().message);
    if (net_.mode == qt::NetworkMode::Offline) return tr("networking is off (offline mode); choose Local only in the Models panel");
    auto d = qt::checkManifest(manifestDir_, kLocalLlmManifestEntry);
    if (!d.approved) return tr("local LLM use is not approved in the model manifest (%1)").arg(d.reason);
    return QString();
}
std::optional<qt::LlmEndpointConfig> ModelManager::approvedLlm() const {
    if (!llmGateReason().isEmpty()) return std::nullopt;
    qt::LlmEndpointConfig cfg;
    cfg.baseUrl = endpoint_->text().trimmed();
    cfg.model = model_->text().trimmed();
    cfg.timeoutMs = 30000;  // documented worker limit
    cfg.network = net_;      // MG-139: the user's explicit network mode and allowlist
    return cfg;
}
void ModelManager::refreshLlmGate() {
    QString why = llmGateReason();
    test_->setEnabled(why.isEmpty());
    test_->setToolTip(why.isEmpty() ? tr("Sends one short request to the configured loopback endpoint.") : tr("Disabled: %1").arg(why));
    emit llmAvailabilityChanged();
}
QString ModelManager::testConnection() {
    auto cfg = approvedLlm();
    if (!cfg) { testResult_->setText(tr("Not contacted: %1.").arg(llmGateReason())); return testResult_->text(); }
    cfg->timeoutMs = 10000;
    cfg->maxTokens = 8;
    qt::OpenAiCompatibleProvider p(*cfg);
    auto r = p.complete("You are a connectivity check for a local music tool.", "Reply with the single word OK.");
    if (r.ok) testResult_->setText(tr("Connected to %1 (model '%2', %3 ms). Reply is shown only as a connectivity check.")
                                       .arg(QString::fromStdString(p.name()), QString::fromStdString(r.model)).arg(p.last().elapsedMs));
    else testResult_->setText(tr("Connection failed: %1").arg(QString::fromStdString(r.error)));
    return testResult_->text();
}

// ---------------- MG-118 ----------------
LibraryPanel::LibraryPanel(qt::LibraryDb* db, QWidget* parent) : QWidget(parent), db_(db) {
    setObjectName("libraryPanel");
    setAccessibleName(tr("Project library"));
    query_ = new QLineEdit(this);
    query_->setAccessibleName(tr("Search library"));
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Library results"));
    table_->setColumnCount(5);
    table_->setHorizontalHeaderLabels({tr("Id"), tr("Title"), tr("Preset"), tr("Score"), tr("Favorite")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(query_, &QLineEdit::textChanged, this, &LibraryPanel::search);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { openRow(row); });
    auto* open = new QPushButton(tr("Open selected"), this);
    open->setObjectName("libraryOpen");
    open->setAccessibleName(tr("Open selected library entry"));
    connect(open, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) openRow(table_->currentRow()); });
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(query_);
    lay->addWidget(table_);
    lay->addWidget(open);
    confirm_ = [this](const QString& id) {
        return QMessageBox::question(this, tr("Delete composition"), tr("Permanently remove '%1' from the library index?").arg(id)) == QMessageBox::Yes;
    };
    search(QString());
}
void LibraryPanel::search(const QString& text) {
    qt::LibraryQuery q;
    q.text = text;
    auto r = db_->search(q);
    table_->setRowCount(0);
    if (!r) return;
    table_->setRowCount(static_cast<int>(r.value().size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const auto& e = r.value()[static_cast<std::size_t>(i)];
        auto* idItem = new QTableWidgetItem(e.id);
        idItem->setData(Qt::UserRole, e.path);
        idItem->setToolTip(e.path);
        table_->setItem(i, 0, idItem);
        table_->setItem(i, 1, new QTableWidgetItem(e.title));
        table_->setItem(i, 2, new QTableWidgetItem(e.preset));
        table_->setItem(i, 3, new QTableWidgetItem(QString::number(e.score, 'f', 3)));
        table_->setItem(i, 4, new QTableWidgetItem(e.favorite ? "★" : ""));
    }
}
int LibraryPanel::rows() const { return table_->rowCount(); }
QString LibraryPanel::idAt(int row) const { return table_->item(row, 0) ? table_->item(row, 0)->text() : QString(); }
QString LibraryPanel::pathAt(int row) const { return table_->item(row, 0) ? table_->item(row, 0)->data(Qt::UserRole).toString() : QString(); }
void LibraryPanel::refresh() { search(query_->text()); }
void LibraryPanel::openRow(int row) {
    QString p = pathAt(row);
    if (!p.isEmpty()) emit openRequested(p);
}
bool LibraryPanel::deleteSelected(int row) {
    QString id = idAt(row);
    if (id.isEmpty() || !confirm_ || !confirm_(id)) return false;
    bool ok = db_->remove(id, true).ok();
    search(query_->text());
    return ok;
}
void LibraryPanel::toggleFavorite(int row) {
    QString id = idAt(row);
    if (id.isEmpty()) return;
    bool fav = table_->item(row, 4) && !table_->item(row, 4)->text().isEmpty();
    db_->setFavorite(id, !fav);
    search(query_->text());
}

// ---------------- MG-120 ----------------
ExtensionsDialog::ExtensionsDialog(qt::ExtensionHost* host, QString dir, QWidget* parent) : QDialog(parent), host_(host), dir_(std::move(dir)) {
    setObjectName("extensionsDialog");
    setWindowTitle(tr("Extensions"));
    setAccessibleName(tr("Extensions"));
    auto* info = new QLabel(tr("Extensions found in %1. Discovery only reads manifests; an extension runs as a separate, isolated process "
                               "and only after you enable it here. Nothing is enabled automatically.").arg(QDir::toNativeSeparators(dir_)), this);
    info->setWordWrap(true);
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setObjectName("extensionsTable");
    table_->setAccessibleName(tr("Discovered extensions"));
    table_->setColumnCount(5);
    table_->setHorizontalHeaderLabels({tr("Id"), tr("Name"), tr("Version"), tr("License"), tr("Status")});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto* enable = new QPushButton(tr("Enable"), this);
    enable->setObjectName("extensionEnable");
    enable->setAccessibleName(tr("Enable selected extension"));
    auto* disable = new QPushButton(tr("Disable"), this);
    disable->setObjectName("extensionDisable");
    disable->setAccessibleName(tr("Disable selected extension"));
    auto* rescanBtn = new QPushButton(tr("Rescan"), this);
    rescanBtn->setObjectName("extensionRescan");
    rescanBtn->setAccessibleName(tr("Rescan extensions folder"));
    message_ = new QLabel(this);
    message_->setObjectName("extensionMessage");
    message_->setAccessibleName(tr("Extension status message"));
    message_->setWordWrap(true);
    connect(enable, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) enableRow(table_->currentRow()); });
    connect(disable, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) disableRow(table_->currentRow()); });
    connect(rescanBtn, &QPushButton::clicked, this, &ExtensionsDialog::rescan);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* row = new QHBoxLayout;
    row->addWidget(enable);
    row->addWidget(disable);
    row->addWidget(rescanBtn);
    row->addStretch();
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(info);
    lay->addWidget(table_);
    lay->addLayout(row);
    lay->addWidget(message_);
    lay->addWidget(buttons);
    resize(720, 360);
    rescan();
}
void ExtensionsDialog::rescan() {
    found_ = qt::discoverExtensions(dir_);
    table_->setRowCount(static_cast<int>(found_.size()));
    for (int i = 0; i < table_->rowCount(); ++i) refreshRow(i);
    if (found_.empty()) message_->setText(tr("No extensions found."));
}
void ExtensionsDialog::refreshRow(int i) {
    const auto& m = found_[static_cast<std::size_t>(i)];
    table_->setItem(i, 0, new QTableWidgetItem(m.id.isEmpty() ? QFileInfo(m.directory).fileName() : m.id));
    table_->setItem(i, 1, new QTableWidgetItem(m.name));
    table_->setItem(i, 2, new QTableWidgetItem(m.version));
    table_->setItem(i, 3, new QTableWidgetItem(m.license));
    QString st = !m.valid ? tr("refused: %1").arg(m.problem) : host_->enabled(m.id) ? tr("enabled (isolated process)") : tr("disabled");
    auto* item = new QTableWidgetItem(st);
    item->setToolTip(st);
    table_->setItem(i, 4, item);
}
int ExtensionsDialog::rows() const { return table_->rowCount(); }
QString ExtensionsDialog::idAt(int row) const { return row >= 0 && row < rows() ? found_[static_cast<std::size_t>(row)].id : QString(); }
QString ExtensionsDialog::problemAt(int row) const { return row >= 0 && row < rows() ? found_[static_cast<std::size_t>(row)].problem : QString(); }
Status ExtensionsDialog::enableRow(int row) {
    if (row < 0 || row >= rows()) return Status::fail("extension.no_row", "no extension selected");
    auto st = host_->enable(found_[static_cast<std::size_t>(row)]);
    message_->setText(st ? tr("Enabled %1.").arg(idAt(row)) : QString::fromStdString(st.error().message));
    refreshRow(row);
    return st;
}
void ExtensionsDialog::disableRow(int row) {
    if (row < 0 || row >= rows()) return;
    host_->disable(idAt(row));
    message_->setText(tr("Disabled %1.").arg(idAt(row)));
    refreshRow(row);
}
QString ExtensionsDialog::lastMessage() const { return message_->text(); }

}  // namespace mg::gui
