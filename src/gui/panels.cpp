#include "panels.h"
#include "text_scale.h"

#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/qt/provider_profiles.h"
#include "editors.h"
#include "accessible_naming.h"
#include "focus_traversal.h"
#include "off_ui_thread.h"
#include "typed_again.h"
#include "typed_limit.h"
#include "private_line.h"
#include "promotion_notice.h"
#include <algorithm>
#include <memory>
#include <QSignalBlocker>
#include <QSettings>

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/studioprefs.h"  // RP-179 C12-R1
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::gui {

// ---------------- MG-108 ----------------
CompositionWizard::CompositionWizard(QWidget* parent) : QDialog(parent) {
    setObjectName("compositionWizard");
    setWindowTitle(tr("New composition"));
    setAccessibleName(tr("Composition wizard"));
    auto* form = new QFormLayout;
    prompt_ = new QPlainTextEdit(this);
    prompt_->setAccessibleName(tr("Prompt"));
    prompt_->setObjectName(QStringLiteral("wizardPrompt"));
    keepMinimumLines(prompt_, 3);  // MG-535: at least 3 lines at every text size
    prompt_->setPlaceholderText(tr("Describe the music, e.g. 'dark progressive trance at 128 BPM in D minor, 5 minutes'"));
    genre_ = new QComboBox(this);
    genre_->setAccessibleName(tr("Genre"));
    // MG-634: every catalogued profile, so a prompt that resolves to a newer preset selects it (never a silent keep).
    for (const auto& g : gen::genreProfiles()) genre_->addItem(QString::fromStdString(g.preset.name), QString::fromStdString(g.preset.id));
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
    complexity_->setToolTip(tr("How busy the sections are: higher brings in more parts and denser figures. 50 changes nothing."));
    complexity_->setAccessibleDescription(complexity_->toolTip());  // MG-2791
    creativity_ = new QSlider(Qt::Horizontal, this);
    creativity_->setAccessibleName(tr("Creativity"));
    creativity_->setRange(ai::WizardDialSteps::creativityStops.front(), ai::WizardDialSteps::creativityStops.back());
    creativity_->setValue(50);
    creativity_->setToolTip(tr("30 or less: later sections of the same kind restate earlier material. 70 or more: the lead may leave the chord tones."));
    creativity_->setAccessibleDescription(creativity_->toolTip());  // MG-2791
    // MG-2989
    const auto dialRow = [this](QSlider* slider, int step, QLabel*& text) {
        slider->setSingleStep(step);
        slider->setPageStep(step);
        slider->setTickInterval(step);
        slider->setTickPosition(QSlider::TicksBelow);
        text = new QLabel(this);
        text->setTextFormat(Qt::PlainText);
        text->setWordWrap(true);
        auto* row = new QVBoxLayout;
        row->addWidget(slider);
        row->addWidget(text);
        connect(slider, &QSlider::valueChanged, this, &CompositionWizard::snapDials);
        return row;
    };
    auto* complexityRow = dialRow(complexity_, ai::WizardDialSteps::complexityStep, complexityText_);
    auto* creativityRow = dialRow(creativity_, 20, creativityText_);
    // Literal names, so the GUI inventory (mg_repo_check ux-gui-inventory) sees them.
    complexity_->setObjectName(QStringLiteral("wizardComplexity"));
    complexityText_->setObjectName(QStringLiteral("wizardComplexityRange"));
    creativity_->setObjectName(QStringLiteral("wizardCreativity"));
    creativityText_->setObjectName(QStringLiteral("wizardCreativityStop"));
    instruments_ = new QListWidget(this);
    instruments_->setAccessibleName(tr("Instruments"));
    for (int r = 0; r <= static_cast<int>(TrackRole::Brass); ++r) {
        auto* it = new QListWidgetItem(QString::fromStdString(roleName(static_cast<TrackRole>(r))), instruments_);
        it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
        it->setCheckState(Qt::Unchecked);
    }
    estimate_ = new QLabel(this);
    estimate_->setObjectName("barEstimate");
    estimate_->setWordWrap(true);  // MG-535
    estimate_->setAccessibleName(tr("Bar estimate"));
    llm_ = new QCheckBox(this);
    llm_->setObjectName("planWithLocalLlm");
    setPlannerName(tr("Plan with local LLM"));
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
    form->addRow(tr("Complexity"), complexityRow);
    form->addRow(tr("Creativity"), creativityRow);
    form->addRow(tr("Instruments"), instruments_);
    drumsFollowParts_ = new QCheckBox(tr("Drums follow the other parts"), this);  // MG-3830
    drumsFollowParts_->setObjectName(QStringLiteral("wizardDrumsFollowParts"));
    drumsFollowParts_->setAccessibleName(tr("Drums follow the other parts"));
    drumsFollowParts_->setToolTip(tr("Kicks land with the bass, and the fill at the end of a section fits the other parts."));
    form->addRow(QString(), drumsFollowParts_);
    form->addRow(QString(), estimate_);
    presetNote_ = new QLabel(this);
    presetNote_->setWordWrap(true);
    presetNote_->setAccessibleName(tr("Genre from the prompt"));
    form->addRow(QString(), presetNote_);
    form->addRow(QString(), llm_);
    form_ = form;
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    ok_ = buttons->button(QDialogButtonBox::Ok);
    connect(llm_, &QCheckBox::toggled, this, [this](bool asksAi) {
        ok_->setAutoDefault(!asksAi);
        ok_->setDefault(!asksAi);
        const QString keys = asksAi ? tr("Press Space to start it. Enter doesn't start it.") : QString();
        ok_->setToolTip(keys);
        ok_->setAccessibleDescription(keys);
    });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (validate().isEmpty()) accept(); });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(buttons);
    for (auto* w : std::initializer_list<QObject*>{tempo_, duration_}) connect(qobject_cast<QSpinBox*>(w), &QSpinBox::valueChanged, this, &CompositionWizard::updateEstimate);
    updateEstimate();
    connect(genre_, &QComboBox::currentIndexChanged, this, &CompositionWizard::refreshDialRange);  // MG-2989
    for (auto* box : {tempo_, duration_, seed_}) connect(box, &QSpinBox::valueChanged, this, &CompositionWizard::refreshDialRange);
    connect(instruments_, &QListWidget::itemChanged, this, &CompositionWizard::refreshDialRange);
    refreshDialRange();
    FocusNavigator::normalizeTabKeys(this);  // MG-528: Tab leaves the prompt (no keyboard trap)
    exposeLabelTextTree(this);              // MG-529: status labels speak their live text
}

void CompositionWizard::keyPressEvent(QKeyEvent* event) {
    if (planWithLlm() && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)) return;
    QDialog::keyPressEvent(event);
}

void CompositionWizard::showPrivateLine(std::function<PrivateMarks()> marks) { form_->addRow(QString(), new PrivateLine(std::move(marks), this)); }

void CompositionWizard::refreshDialRange() {
    dialSteps_ = ai::wizardDialSteps(requestBeforeDials());
    const int before = complexity_->value();
    {
        const QSignalBlocker quiet(complexity_);
        complexity_->setRange(dialSteps_.complexityLow, dialSteps_.complexityHigh);
        complexity_->setValue(ai::snapComplexity(before, dialSteps_));
    }
    complexity_->setEnabled(dialSteps_.hasSections);
    sayDials(complexity_->value() == before ? QString() : tr("moved to %1").arg(complexity_->value()));
}

void CompositionWizard::snapDials() {
    {
        const QSignalBlocker quietA(complexity_), quietB(creativity_);
        complexity_->setValue(ai::snapComplexity(complexity_->value(), dialSteps_));
        creativity_->setValue(ai::snapCreativity(creativity_->value()));
    }
    sayDials();
}

void CompositionWizard::sayDials(const QString& complexityNote, const QString& creativityNote) {
    QString range = tr("No sections to change");
    if (dialSteps_.hasSections) {
        const int low = dialSteps_.complexityLow, high = dialSteps_.complexityHigh;
        range = tr("Changes the song from %1 to %2").arg(low).arg(high);
        if (high < 100) range += tr("; beyond %1 every section is already at full energy").arg(high);
        if (low > 0) range += tr("; below %1 every section is already at its lowest energy").arg(low);
        // How many sections are at a limit already: between the other ones the contrast gets smaller.
        int full = 0, lowest = 0;
        const auto sections = request().sections;
        for (const auto& s : sections) {
            full += s.energy >= 1.0;
            lowest += s.energy <= 0.0;
        }
        const int all = static_cast<int>(sections.size());
        if (full > 0 && full < all) range += tr(". %1 of %2 sections are at full energy").arg(full).arg(all);
        if (lowest > 0 && lowest < all) range += tr(". %1 of %2 sections are at their lowest energy").arg(lowest).arg(all);
    }
    QString stop;
    for (std::size_t i = 0; i < ai::WizardDialSteps::creativityStops.size(); ++i)
        if (ai::WizardDialSteps::creativityStops[i] == creativity_->value()) stop = tr(ai::WizardDialSteps::creativityNames[i]);
    const auto say = [this](QSlider* slider, QLabel* label, const QString& text, const QString& note) {
        label->setText(note.isEmpty() ? text : tr("%1 (%2)").arg(text, note));
        slider->setAccessibleDescription(slider->toolTip() + QLatin1Char(' ') + label->text());
    };
    say(complexity_, complexityText_, range, complexityNote);
    say(creativity_, creativityText_, stop, creativityNote);
}

void CompositionWizard::updateEstimate() { estimate_->setText(barEstimateText()); }

QString CompositionWizard::promptText() const { return prompt_->toPlainText(); }
std::uint64_t CompositionWizard::seed() const { return static_cast<std::uint64_t>(seed_->value()); }
void CompositionWizard::setLocalLlmAvailable(bool available, const QString& note) {
    if (!available) llm_->setChecked(false);
    llm_->setEnabled(available);
    llm_->setToolTip(available ? tr("Sends the prompt to %1; falls back to the offline planner on any failure. The result is labelled with its provenance.").arg(note) : note);
}
void CompositionWizard::setPlannerName(const QString& name) {
    llm_->setText(name);
    llm_->setAccessibleName(name);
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
    auto c = ai::compileNewPrompt(prompt_->toPlainText().toStdString());  // MG-3948: the wizard reads a new request
    conflicts_.clear();
    for (auto& s : c.conflicts) conflicts_ << QString::fromStdString(s);
    if (c.genre) { int i = genre_->findData(QString::fromStdString(*c.genre)); if (i >= 0) genre_->setCurrentIndex(i); }
    // MG-634: say which words chose the genre, or that none matched and the genre field was left as it is.
    presetNote_->setText(c.presetResolution.fallback
                             ? tr("No genre word in the prompt matched a preset; the genre stays %1.").arg(genre_->currentText())
                             : tr("Genre from the prompt: %1.").arg(QString::fromStdString(c.presetResolution.announcement)));
    if (c.tempo) tempo_->setValue(static_cast<int>(std::lround(*c.tempo)));
    if (c.key) { key_->setCurrentIndex(c.key->tonic); int s = scale_->findData(QString::fromStdString(c.key->scale)); if (s >= 0) scale_->setCurrentIndex(s); }
    if (c.durationSeconds) duration_->setValue(static_cast<int>(std::lround(*c.durationSeconds)));
    for (TrackRole r : c.instruments)
        for (int i = 0; i < instruments_->count(); ++i)
            if (instruments_->item(i)->text().toStdString() == roleName(r)) instruments_->item(i)->setCheckState(Qt::Checked);
    // MG-2989: the sliders last, when the sections are known. A value between two stops is told.
    const int complexity = static_cast<int>(std::lround(c.complexity * 100)), creativity = static_cast<int>(std::lround(c.creativity * 100));
    complexity_->setValue(ai::snapComplexity(complexity, dialSteps_));
    creativity_->setValue(ai::snapCreativity(creativity));
    const auto note = [this](int asked, const QSlider* slider) {
        return asked == slider->value() ? QString() : tr("set from the prompt: %1, nearest stop %2").arg(asked).arg(slider->value());
    };
    sayDials(note(complexity, complexity_), note(creativity, creativity_));
    updateEstimate();
}

gen::ComposeRequest CompositionWizard::requestBeforeDials() const {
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
    req.drumsFollowParts = drumsFollowParts_->isChecked();
    return req;
}

gen::ComposeRequest CompositionWizard::request() const {
    gen::ComposeRequest req = requestBeforeDials();
    ai::applyWizardDials(req, complexity_->value() / 100.0, creativity_->value() / 100.0);  // MG-2791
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
    connect(use, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) (void)useCandidate(static_cast<std::size_t>(table_->currentRow())); });
    status_ = new QLabel(this);  // MG-3576: why a variant was not used
    status_->setObjectName("variationStatus");
    status_->setAccessibleName(tr("Variation status"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(table_);
    lay->addWidget(use);
    lay->addWidget(status_);
}
void VariationBrowser::setCandidates(std::vector<evo::Candidate> c) {
    cands_ = std::move(c);
    baseToken_ = doc_->revisionToken();  // MG-3576: the song version these variations belong to
    status_->clear();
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
QString VariationBrowser::statusText() const { return status_->text(); }

// MG-3576: only the notes of the parts the variant changed, as one approved change on the version the variations were
// made from; a song edited since is never overwritten.
Status VariationBrowser::useCandidate(std::size_t i) {
    const auto refuse = [this](Status st) {
        status_->setText(QString::fromStdString(st.error().message));
        return st;
    };
    if (i >= cands_.size()) return refuse(Status::fail("variant.unknown", "there is no such variant; nothing was changed"));
    bool saved = false;  // MG-4931: waiting edits became a version just now
    const auto stale = [&saved] {
        return Status::fail("variant.stale", "the song changed after these variations were made" +
                                                 (saved ? ". " + savedEditsKept().toStdString() : std::string("; nothing was changed.")) +
                                                 " Make variations again.");
    };
    const QString was = doc_->committedRevisionToken();
    // MG-4132: an edit that can't be saved is never written along with the variant.
    if (const QString why = doc_->storePendingEdits(); !why.isEmpty())
        return refuse(Status::fail("variant.unsaved_edits", why.toStdString() + " Nothing was changed."));
    saved = doc_->committedRevisionToken() != was;
    if (doc_->revisionToken() != baseToken_) return refuse(stale());
    auto p = edit::adoptVariant(doc_->comp(), baseToken_.toStdString(), cands_[i].comp);
    if (!p) return refuse(p.error());
    const QString label = tr("Use variant %1").arg(QString::fromStdString(cands_[i].id));
    // MG-3590 FR-006: with a song workspace the adoption is kept as a candidate (tool variant.use) and applied through
    // the candidate flow (reserve, one commit with the person's approval, confirm). Without one (legacy mode) there is
    // no candidate store and the adoption stays one approved step as before.
    if (ws::WorkspaceService* svc = doc_->workspaceService()) {
        auto flow = orch::CandidateFlow::open(*svc, doc_->activeBranch().toStdString());
        if (!flow) return refuse(Status::fail(flow.error().code, flow.error().message + "; nothing was changed"));
        edit::CandidateDetails d;
        d.tool = "variant.use";
        d.toolVersion = 1;
        d.parameters["variant"] = cands_[i].id;
        d.seed = cands_[i].seed;
        auto kept = flow.value().keep(p.value(), d, orch::CandidateSource::Variant, label.toStdString());
        std::string id;
        if (kept) {
            id = kept.value();
        } else if (kept.error().code == "candidate.duplicate") {  // the same adoption was kept before (Undo, then Use again)
            for (const auto& c : flow.value().list())
                if (c.record.details.tool == d.tool && c.record.details.parameters == d.parameters &&
                    c.state == orch::CandidateState::Open && c.record.baseToken == p.value().baseToken)
                    id = c.record.id;
            if (id.empty()) return refuse(Status::fail(kept.error().code, kept.error().message + "; nothing was changed"));
        } else {
            return refuse(Status::fail(kept.error().code, kept.error().message + "; nothing was changed"));
        }
        auto applied = flow.value().apply(id, ws::Actor::user(), label.toStdString());
        if (!applied) {
            const std::string code = applied.error().code;
            if (code == "candidate.stale" || code == "ws.service.stale") return refuse(stale());
            return refuse(Status::fail(code.empty() ? "variant.refused" : code, applied.error().message + "; nothing was changed"));
        }
        QString err;
        (void)doc_->followCommittedHead(&err);  // the flow committed on the active branch: the document re-reads it
        status_->setText(tr("Used variant %1 (candidate %2): only the notes of the parts it changed were taken.")
                             .arg(QString::fromStdString(cands_[i].id), QString::fromStdString(id.substr(0, 12))));
        return okStatus();
    }
    QString err;
    if (!doc_->approve(p.value().result, baseToken_, label, &err)) {
        if (doc_->lastErrorCode() == QStringLiteral("ws.service.stale")) return refuse(stale());
        return refuse(Status::fail(doc_->lastErrorCode().isEmpty() ? "variant.refused" : doc_->lastErrorCode().toStdString(),
                                   err.toStdString() + "; nothing was changed"));
    }
    status_->setText(tr("Used variant %1: only the notes of the parts it changed were taken.").arg(QString::fromStdString(cands_[i].id)));
    return okStatus();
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
    playing_ = new QLabel(this);
    playing_->setObjectName("qualityPlaying");
    playing_->setAccessibleName(tr("How the parts are played"));
    playing_->setTextFormat(Qt::PlainText);
    playing_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    playing_->setWordWrap(true);
    lay->addWidget(playing_);
    profile_ = analysis::weightProfileFor("progressive_trance").value();
    connect(doc_, &StudioDocument::changed, this, &QualityDashboard::refresh, Qt::QueuedConnection);
    refresh();
}
void QualityDashboard::refresh() {
    auto p = doc_->comp().metadata.find("preset");
    if (p != doc_->comp().metadata.end()) { auto w = analysis::weightProfileFor(p->second); if (w) profile_ = w.value(); }
    playing_->setText(QString::fromStdString(analysis::playingReportText(analysis::playingReport(doc_->comp()))));
    capLabelName(playing_, tr("How the parts are played"));  // MG-2787: a long report keeps a short spoken name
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
QString QualityDashboard::playingText() const { return playing_->text(); }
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
JobManager::JobManager(QWidget* parent, mg::jobs::SchedulerOptions options) : QWidget(parent) {
    setObjectName("jobManager");
    setAccessibleName(tr("Job manager"));
    table_ = new QTableWidget(this); nameTableCornerButton(table_);
    table_->setAccessibleName(tr("Jobs"));
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({tr("Job"), tr("State"), tr("Progress")});
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(table_);
    if (auto s = mg::jobs::JobScheduler::start(options); s.ok()) scheduler_ = std::move(s).take();  // MG-547
}
// MG-547: running jobs are asked to stop, waiting jobs are cancelled without running, workers are joined. Answers they
// post to this object are discarded with it.
JobManager::~JobManager() {
    for (auto& [id, j] : jobs_) j.cancel->store(true);
    scheduler_.reset();
}
std::size_t JobManager::workerCount() const { return scheduler_ ? scheduler_->stats().workers : 0; }
mg::jobs::SchedulerStats JobManager::schedulerStats() const { return scheduler_ ? scheduler_->stats() : mg::jobs::SchedulerStats{}; }
int JobManager::start(const QString& name, JobFn fn, int timeoutMs, int retries) {
    int id = next_++;
    Job job;
    job.name = name;
    job.fn = std::move(fn);
    job.cancel = std::make_shared<std::atomic<bool>>(false);
    job.progress = std::make_shared<std::atomic<int>>(0);
    job.state = "queued";
    job.retries = retries;
    job.timeoutMs = timeoutMs;
    jobs_[id] = std::move(job);
    table_->insertRow(table_->rowCount());
    launch(id);
    emit jobStarted(id);
    return id;
}
void JobManager::launch(int id) {
    Job& j = jobs_[id];
    j.state = "queued";  // MG-547: until a worker actually starts it
    j.cancel->store(false);
    const int attempt = ++j.attempt;
    auto cancel = j.cancel;
    auto progress = j.progress;
    JobFn fn = j.fn;
    auto result = std::make_shared<QString>();
    Result<std::uint64_t> sub = scheduler_ ? scheduler_->submit(
        j.name.toStdString(), mg::jobs::Priority::Normal,
        [this, id, attempt, fn, cancel, progress, result](const mg::jobs::CancelToken&) {
            QMetaObject::invokeMethod(this, [this, id, attempt] { onStarted(id, attempt); }, Qt::QueuedConnection);
            *result = fn(JobContext{cancel.get(), progress.get()});
        },
        [this, id, attempt, result](std::uint64_t, mg::jobs::JobState final, const std::string& error) {
            const QString text = final == mg::jobs::JobState::Failed ? QString::fromStdString(error) : *result;
            QMetaObject::invokeMethod(this, [this, id, attempt, final, text] { onDone(id, attempt, final, text); }, Qt::QueuedConnection);
        }) : Result<std::uint64_t>::fail("jobs.stopped", "the job list is closed");
    if (!sub.ok()) {  // refused at once: shown as failed with the reason (reported after start() returned)
        const QString why = sub.error().code == "jobs.queue.full" ? tr("Too many jobs are waiting; try again when one has finished.")
                                                                  : tr("The job list is closed.");
        QMetaObject::invokeMethod(this, [this, id, attempt, why] { onDone(id, attempt, mg::jobs::JobState::Failed, why); },
                                  Qt::QueuedConnection);
        refreshRow(id);
        return;
    }
    j.task = sub.value();
    if (j.timeoutMs > 0)
        QTimer::singleShot(j.timeoutMs, this, [this, id, attempt] {
            Job& jj = jobs_[id];
            if (jj.attempt == attempt && (jj.state == "running" || jj.state == "queued")) {
                jj.state = "timeout";
                jj.cancel->store(true);
                if (scheduler_) scheduler_->cancel(jj.task);
                refreshRow(id);
            }
        });
    refreshRow(id);
}
void JobManager::onStarted(int id, int attempt) {
    auto it = jobs_.find(id);
    if (it == jobs_.end() || it->second.attempt != attempt || it->second.state != "queued") return;
    it->second.state = "running";
    refreshRow(id);
    emit jobStateChanged(id, it->second.state);
}
void JobManager::onDone(int id, int attempt, mg::jobs::JobState final, const QString& result) {
    auto it = jobs_.find(id);
    if (it == jobs_.end() || it->second.attempt != attempt) return;  // an earlier attempt (retried)
    Job& jj = it->second;
    if (jj.state == "timeout" || jj.cancel->load() || final == mg::jobs::JobState::Cancelled) {
        if (jj.state != "timeout") jj.state = "cancelled";  // a late result of a cancelled job is discarded
    } else if (final == mg::jobs::JobState::Done && result.isEmpty()) {
        jj.state = "done";
        jj.progress->store(100);
    } else if (jj.retries > 0 && scheduler_) {
        --jj.retries;
        refreshRow(id);
        launch(id);
        return;
    } else {
        jj.state = "failed";
        jj.error = result.isEmpty() ? tr("The job failed.") : result;
    }
    refreshRow(id);
    emit jobFinished(id, jj.state);
}
void JobManager::cancel(int id) {
    auto it = jobs_.find(id);
    if (it == jobs_.end()) return;
    it->second.cancel->store(true);
    if (scheduler_ && it->second.task) scheduler_->cancel(it->second.task);  // a waiting job never runs
}
QString JobManager::state(int id) const { auto it = jobs_.find(id); return it == jobs_.end() ? QString() : it->second.state; }
QString JobManager::name(int id) const { auto it = jobs_.find(id); return it == jobs_.end() ? QString() : it->second.name; }
QString JobManager::errorText(int id) const { auto it = jobs_.find(id); return it == jobs_.end() ? QString() : it->second.error; }
QStringList JobManager::states() const {
    QStringList out;
    for (const auto& [id, j] : jobs_) out << j.state;
    return out;
}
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
ModelManager::ModelManager(const QString& settingsFile, QWidget* parent,
                           std::shared_ptr<qt::CredentialStore> store, const QString& credentialTarget)
    : QWidget(parent), settingsFile_(settingsFile),
      store_(store ? std::move(store) : qt::makePlatformCredentialStore()),
      credentialTarget_(credentialTarget.isEmpty() ? QString(qt::kClaudeCredentialTarget) : credentialTarget) {
    setObjectName("modelManager");
    setAccessibleName(tr("Model manager"));
    auto* lay = new QVBoxLayout(this);
    auto* info = new QLabel(tr("Algorithmic engines: %1 catalog strategies (always available offline). Nothing is downloaded "
                               "automatically; an optional language model connects only to the endpoint you configure here.")
                                .arg(gen::GeneratorRegistry::builtin().size()), this);
    info->setWordWrap(true);
    lay->addWidget(info);
    endpoint_ = new QLineEdit(this);
    endpoint_->setAccessibleName(tr("Local LLM endpoint"));
    endpoint_->setPlaceholderText("http://127.0.0.1:1234/v1  (optional local LLM on this machine)");
    status_ = new QLabel(tr("No endpoint configured; planning runs offline."), this);
    status_->setAccessibleName(tr("Endpoint status"));
    connect(endpoint_, &QLineEdit::editingFinished, this, [this] { setEndpoint(endpoint_->text()); });
    model_ = new QLineEdit(this);
    model_->setObjectName("localLlmModel");
    model_->setAccessibleName(tr("Local LLM model identifier"));
    // MG-178: there is no built-in default model; requests without a selected model are refused before sending.
    model_->setPlaceholderText(tr("model id as reported by the local server (required)"));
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
        std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
        net_ = qt::loadNetworkSettings(*st);
        modeStored_ = qt::networkModeStored(*st);  // MG-4110
    }
    mode_ = new QComboBox(this);
    mode_->setObjectName("networkMode");
    mode_->setAccessibleName(tr("Network mode"));
    mode_->addItem(tr("Offline (no network)"), int(qt::NetworkMode::Offline));
    // MG-4227: what Offline means, also for work that is already running. MG-4438: and what neither mode stops.
    const QString goesOn = QLatin1Char(' ') + tr("A song batch that was started from the command line goes on sending to Anthropic; to stop "
                                                 "it, run factory stop with its run folder.");
    mode_->setItemData(0, tr("The studio sends nothing, and work that is already running in it is stopped. Only Connect AI "
                             "and Compose with AI can still look for a model on this computer, and they ask you first.") + goesOn, Qt::ToolTipRole);
    mode_->addItem(tr("Local only (this machine)"), int(qt::NetworkMode::LocalOnly));
    // MG-4279: Claude Code runs on this computer but sends to Anthropic, so it is stopped too.
    mode_->setItemData(1, tr("Only a model on this computer or on an approved local server is used. Claude Code is refused, and stopped "
                             "when it is running, because it sends to Anthropic.") + goesOn, Qt::ToolTipRole);
    mode_->addItem(tr("Approved remote providers (HTTPS allowlist)"), int(qt::NetworkMode::ApprovedRemote));
    mode_->setPlaceholderText(tr("Not chosen yet"));  // MG-4436: shown while no entry is selected; nobody can pick it
    showMode();
    const auto pick = [this](int i) {
        if (i >= 0) setNetworkMode(qt::NetworkMode(mode_->itemData(i).toInt()));
    };
    connect(mode_, &QComboBox::currentIndexChanged, this, pick);
    connect(mode_, &QComboBox::activated, this, pick);  // MG-4104: picking the entry that is already shown stores it too
    // MG-4110: while no mode is stored, Claude Code still goes online.
    modeUnchosen_ = new QLabel(this);  // the text: refreshModeNote
    modeUnchosen_->setObjectName("networkModeUnchosen");
    modeUnchosen_->setWordWrap(true);
    refreshModeNote();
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
    auto* netNote = new QLabel(tr("Until you choose a mode, no AI provider except Claude Code is contacted. Remote providers must be "
                                  "HTTPS hosts you add here; nothing is contacted until you start a request."), this);
    netNote->setWordWrap(true);
    lay->addWidget(netNote);
    lay->addWidget(mode_);
    lay->addWidget(modeUnchosen_);  // MG-4110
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
    // MG-172: provider selection, model id, endpoint, limits, capabilities, API key, workspace id, local profiles.
    {
        std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
        migration_ = qt::migrateProviderSettings(*st, store_.get(), credentialTarget_);  // secrets never stay in settings
        prov_ = qt::loadProviderSettings(*st);
    }
    auto* provBox = new QLabel(tr("Model provider (offline unless you choose one; you type the model id yourself):"), this);
    provBox->setWordWrap(true);
    lay->addWidget(provBox);
    providerKind_ = new QComboBox(this);
    providerKind_->setObjectName("providerKind");
    providerKind_->setAccessibleName(tr("Model provider"));
    providerKind_->addItem(tr("Offline (algorithmic planning only)"), int(qt::ProviderChoice::Offline));
    providerKind_->addItem(tr("Local OpenAI-compatible server"), int(qt::ProviderChoice::LocalCompatible));
    providerKind_->addItem(tr("Claude (official Anthropic API)"), int(qt::ProviderChoice::Claude));
    connect(providerKind_, &QComboBox::currentIndexChanged, this,
            [this](int i) { setProvider(qt::ProviderChoice(providerKind_->itemData(i).toInt())); });
    // MG-4318: choosing the entry that is already shown stores it too; another program may have chosen a different provider.
    connect(providerKind_, &QComboBox::activated, this,
            [this](int i) { setProvider(qt::ProviderChoice(providerKind_->itemData(i).toInt())); });
    providerModel_ = new QLineEdit(this);
    providerModel_->setObjectName("providerModel");
    providerModel_->setAccessibleName(tr("Provider model id"));
    providerModel_->setPlaceholderText(tr("model id exactly as the provider names it (no default)"));
    // MG-4318: leaving a field that still holds the text shown stores nothing, unless the person typed it again (isModified).
    connect(providerModel_, &QLineEdit::editingFinished, this, [this] {
        const bool claude = prov_.provider == qt::ProviderChoice::Claude;
        if (providerModel_->isModified() || providerModel_->text().trimmed() != (claude ? prov_.claudeModel : prov_.localModel))
            setProviderModel(providerModel_->text());
        else {
            if (prov_.provider == qt::ProviderChoice::LocalCompatible) model_->setText(prov_.localModel);
            refreshProvider();
        }
    });
    providerEndpoint_ = new QLineEdit(this);
    providerEndpoint_->setObjectName("providerEndpoint");
    providerEndpoint_->setAccessibleName(tr("Provider endpoint"));
    connect(providerEndpoint_, &QLineEdit::editingFinished, this, [this] {
        const bool claude = prov_.provider == qt::ProviderChoice::Claude;
        if (providerEndpoint_->isModified() || providerEndpoint_->text().trimmed() != (claude ? prov_.claudeEndpoint : prov_.localEndpoint))
            setProviderEndpoint(providerEndpoint_->text());
        else {
            if (prov_.provider == qt::ProviderChoice::LocalCompatible) setEndpoint(prov_.localEndpoint);
            refreshProvider();
        }
    });
    auto* limitRow = new QHBoxLayout();
    auto spin = [this, limitRow](const char* name, const QString& acc, const QString& label, int lo, int hi) {
        auto* sb = new QSpinBox(this);
        sb->setObjectName(name);
        sb->setAccessibleName(acc);
        sb->setRange(lo, hi);
        limitRow->addWidget(new QLabel(label, this));
        limitRow->addWidget(sb);
        return sb;
    };
    maxTokens_ = spin("providerMaxTokens", tr("Maximum output tokens per request"), tr("Max tokens"), 1, 64000);
    timeout_ = spin("providerTimeout", tr("Request timeout in seconds"), tr("Timeout (s)"), 1, 600);
    maxRequests_ = spin("providerMaxRequests", tr("Maximum requests, this window and the open song (0 = no limit)"), tr("Max requests"), 0, 10000);
    for (auto* sb : {maxTokens_, timeout_}) storeWhenTyped(sb);  // MG-4396 (their minimum is 1: no "no limit")
    // MG-4692: 0 means no limit here, so only a finished number is taken; N1 under the row otherwise.
    limitsRefused_ = new QLabel(this);
    limitsRefused_->setObjectName("providerLimitsRefused");
    limitsRefused_->setAccessibleName(tr("Typed limits that were not taken"));
    limitsRefused_->setWordWrap(true);
    limitsRefused_->setTextFormat(Qt::PlainText);
    limitsRefused_->setVisible(false);
    storeWhenTypedNoLimit(maxRequests_, tr("Max requests"), [this](QAbstractSpinBox*, const QString& text) {
        limitsRefused_->setText(text);
        limitsRefused_->setAccessibleDescription(text);
        limitsRefused_->setVisible(!text.isEmpty());
    });
    const auto storeAgain = [this](QSpinBox* box, int qt::ProviderLimits::*limit) {  // MG-4318: the limit shown, typed once more
        onTypedAgain(box, [this, limit](int typed) { editProvider([limit, typed](qt::ProviderSettings& p) { p.limits.*limit = typed; }); });
    };
    storeAgain(maxTokens_, &qt::ProviderLimits::maxOutputTokens);
    storeAgain(timeout_, &qt::ProviderLimits::timeoutSeconds);
    storeAgain(maxRequests_, &qt::ProviderLimits::maxRequestsPerSession);
    for (auto* sb : {maxTokens_, timeout_, maxRequests_})
        connect(sb, &QSpinBox::valueChanged, this, [this] { setLimits({maxTokens_->value(), timeout_->value(), maxRequests_->value()}); });
    capabilities_ = new QLabel(this);
    capabilities_->setObjectName("providerCapabilities");
    capabilities_->setAccessibleName(tr("Declared provider capabilities (not probed)"));
    capabilities_->setWordWrap(true);
    providerStatus_ = new QLabel(this);
    providerStatus_->setObjectName("providerStatus");
    providerStatus_->setAccessibleName(tr("Provider status"));
    providerStatus_->setWordWrap(true);
    workspace_ = new QLineEdit(this);
    workspace_->setObjectName("claudeWorkspaceId");
    workspace_->setAccessibleName(tr("Claude workspace id (optional)"));
    workspace_->setPlaceholderText(tr("optional: wrkspc_... (only for API keys not scoped to a workspace)"));
    connect(workspace_, &QLineEdit::editingFinished, this, [this] {
        if (workspace_->isModified() || workspace_->text().trimmed() != prov_.workspaceId) setWorkspaceId(workspace_->text());
        else refreshProvider();
    });
    streaming_ = new QCheckBox(tr("Stream Claude answers (cancellable; partial answers are never applied)"), this);
    streaming_->setObjectName("providerStreaming");
    streaming_->setAccessibleName(tr("Stream Claude answers"));
    connect(streaming_, &QCheckBox::toggled, this, [this](bool on) { setStreaming(on); });
    cachePrompts_ = new QCheckBox(tr("Cache the repeated part of Claude requests"), this);  // MG-1330
    cachePrompts_->setObjectName("providerCachePrompts");
    cachePrompts_->setAccessibleName(tr("Cache the repeated part of Claude requests"));
    cachePrompts_->setToolTip(tr("Asks the provider to keep the instructions and tools of a request for a short time. "
                                 "With a cost limit, also enter the two cache prices in the Provider studio."));
    connect(cachePrompts_, &QCheckBox::toggled, this, [this](bool on) { setCachePrompts(on); });
    // MG-486: by default servers on this computer need no consent (MG-171); a local server may forward requests
    // elsewhere, so the musician can require consent for them too. Applies to composing, checks and model lists.
    loopbackConsent_ = new QCheckBox(tr("Ask before contacting model servers on this computer"), this);
    loopbackConsent_->setObjectName("loopbackConsentRequired");
    loopbackConsent_->setAccessibleName(tr("Ask before contacting model servers on this computer"));
    loopbackConsent_->setToolTip(tr("A local server may forward requests to other computers. When on, local servers are treated like remote "
                                    "ones: nothing is sent until you allow it for that address and model."));
    connect(loopbackConsent_, &QCheckBox::toggled, this, [this](bool on) { setLoopbackConsentRequired(on); });
    apiKey_ = new QLineEdit(this);
    apiKey_->setObjectName("apiKeyField");
    apiKey_->setAccessibleName(tr("Claude API key"));
    apiKey_->setEchoMode(QLineEdit::Password);
    apiKey_->setPlaceholderText(qt::keyStoreWords(tr("paste your API key; it is stored only in Windows Credential Manager")));
    auto* saveKey = new QPushButton(tr("Save key"), this);
    saveKey->setObjectName("saveApiKey");
    saveKey->setAccessibleName(qt::keyStoreWords(tr("Save the API key to Windows Credential Manager")));
    connect(saveKey, &QPushButton::clicked, this, [this] { saveApiKey(apiKey_->text()); });
    auto* removeKey = new QPushButton(tr("Remove key"), this);
    removeKey->setObjectName("removeApiKey");
    removeKey->setAccessibleName(tr("Remove the stored API key"));
    connect(removeKey, &QPushButton::clicked, this, [this] { removeApiKey(); });
    apiKeyStatus_ = new QLabel(this);
    apiKeyStatus_->setObjectName("apiKeyStatus");
    apiKeyStatus_->setAccessibleName(tr("API key status"));
    auto* keyRow = new QHBoxLayout();
    keyRow->addWidget(apiKey_);
    keyRow->addWidget(saveKey);
    keyRow->addWidget(removeKey);
    // MG-169/MG-172 amendment: optional git-ignored key file, accounts by e-mail (masked keys), manual switching.
    auto* keyFileNote = new QLabel(tr("Optional key file (plain text, keep it git-ignored): one account per block, an e-mail line followed by "
                                      "its key line. The first account is used automatically; a rejected key (401/403) moves to the next "
                                      "account, a usage limit (429, spend limit, 529) never does."), this);
    keyFileNote->setWordWrap(true);
    keyFilePath_ = new QLineEdit(this);
    keyFilePath_->setObjectName("keyFilePath");
    keyFilePath_->setAccessibleName(tr("Claude key file path"));
    keyFilePath_->setPlaceholderText(tr("not used (choose Load key file...)"));
    connect(keyFilePath_, &QLineEdit::editingFinished, this, [this] {
        if (keyFilePath_->text().trimmed() != prov_.keyFilePath) {
            if (keyFilePath_->text().trimmed().isEmpty()) stopUsingKeyFile();
            else loadKeyFile(keyFilePath_->text());
        }
    });
    auto* loadFile = new QPushButton(tr("Load key file..."), this);
    loadFile->setObjectName("loadKeyFile");
    loadFile->setAccessibleName(tr("Load a Claude key file"));
    connect(loadFile, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, tr("Load key file"), prov_.keyFilePath, tr("Text files (*.txt);;All files (*)"));
        if (!f.isEmpty()) loadKeyFile(f);
    });
    auto* stopFile = new QPushButton(tr("Stop using key file"), this);
    stopFile->setObjectName("stopUsingKeyFile");
    stopFile->setAccessibleName(tr("Stop using the Claude key file"));
    connect(stopFile, &QPushButton::clicked, this, [this] { stopUsingKeyFile(); });
    auto* fileRow = new QHBoxLayout();
    fileRow->addWidget(keyFilePath_);
    fileRow->addWidget(loadFile);
    fileRow->addWidget(stopFile);
    keyFileStatus_ = new QLabel(this);
    keyFileStatus_->setObjectName("keyFileStatus");
    keyFileStatus_->setAccessibleName(tr("Key file status"));
    keyFileStatus_->setWordWrap(true);
    accounts_ = new QComboBox(this);
    accounts_->setObjectName("claudeAccounts");
    accounts_->setAccessibleName(tr("Claude accounts (e-mail and masked key)"));
    auto* switchBtn = new QPushButton(tr("Switch account"), this);
    switchBtn->setObjectName("switchAccount");
    switchBtn->setAccessibleName(tr("Switch to the selected Claude account"));
    connect(switchBtn, &QPushButton::clicked, this, [this] { switchAccount(accounts_->currentData().toString()); });
    auto* accountRow = new QHBoxLayout();
    accountRow->addWidget(accounts_, 1);
    accountRow->addWidget(switchBtn);
    activeAccount_ = new QLabel(this);
    activeAccount_->setObjectName("activeAccount");
    activeAccount_->setAccessibleName(tr("Active Claude account"));
    activeAccount_->setWordWrap(true);
    accountNotice_ = new QLabel(this);
    accountNotice_->setObjectName("accountNotice");
    accountNotice_->setAccessibleName(tr("Account notices"));
    accountNotice_->setWordWrap(true);
    accountEmail_ = new QLineEdit(this);
    accountEmail_->setObjectName("accountEmail");
    accountEmail_->setAccessibleName(tr("Account e-mail"));
    accountEmail_->setPlaceholderText(tr("account e-mail, e.g. name@example.com"));
    accountKey_ = new QLineEdit(this);
    accountKey_->setObjectName("accountKey");
    accountKey_->setAccessibleName(tr("Account API key"));
    accountKey_->setEchoMode(QLineEdit::Password);
    accountKey_->setPlaceholderText(tr("API key for this account (hidden)"));
    auto* saveToFile = new QPushButton(tr("Save to key file"), this);
    saveToFile->setObjectName("saveAccountToKeyFile");
    saveToFile->setAccessibleName(tr("Save the account to the key file"));
    connect(saveToFile, &QPushButton::clicked, this, [this] { saveAccountToKeyFile(accountEmail_->text(), accountKey_->text()); });
    auto* saveToCm = new QPushButton(qt::keyStoreWords(tr("Save to Credential Manager")), this);
    saveToCm->setObjectName("saveAccountToCredentialManager");
    saveToCm->setAccessibleName(qt::keyStoreWords(tr("Save the account key to Windows Credential Manager")));
    connect(saveToCm, &QPushButton::clicked, this, [this] { saveAccountToCredentialManager(accountKey_->text()); });
    auto* editRow = new QHBoxLayout();
    editRow->addWidget(accountEmail_);
    editRow->addWidget(accountKey_);
    editRow->addWidget(saveToFile);
    editRow->addWidget(saveToCm);
    connect(accounts_, &QComboBox::currentIndexChanged, this, [this](int) {
        const QString sel = accounts_->currentData().toString();
        if (sel != QLatin1String(mg::ai::kCredentialManagerAccount)) accountEmail_->setText(sel);
    });
    localProfiles_ = new QListWidget(this);
    localProfiles_->setObjectName("localProfiles");
    localProfiles_->setAccessibleName(tr("Approved local-network servers"));
    auto* lpHost = new QLineEdit(this);
    lpHost->setObjectName("localProfileHost");
    lpHost->setAccessibleName(tr("Local-network server IP address"));
    lpHost->setPlaceholderText(tr("private IP of a studio computer, e.g. 192.168.1.20"));
    auto* lpPort = new QSpinBox(this);
    lpPort->setObjectName("localProfilePort");
    lpPort->setAccessibleName(tr("Local-network server port"));
    lpPort->setRange(1, 65535);
    lpPort->setValue(1234);
    auto* lpAdd = new QPushButton(tr("Approve server"), this);
    lpAdd->setObjectName("addLocalProfile");
    lpAdd->setAccessibleName(tr("Approve the local-network server"));
    connect(lpAdd, &QPushButton::clicked, this, [this, lpHost, lpPort] {
        if (addLocalProfile(lpHost->text(), lpPort->value(), tr("studio computer"))) lpHost->clear();
        else providerStatus_->setText(tr("Rejected: use the canonical private IP address (10.x, 172.16-31.x, 192.168.x or fc00::/7) and a port."));
    });
    auto* lpRemove = new QPushButton(tr("Remove server"), this);
    lpRemove->setObjectName("removeLocalProfile");
    lpRemove->setAccessibleName(tr("Remove the selected local-network server"));
    connect(lpRemove, &QPushButton::clicked, this, [this] { if (localProfiles_->currentRow() >= 0) removeLocalProfile(localProfiles_->currentRow()); });
    auto* lpRow = new QHBoxLayout();
    lpRow->addWidget(lpHost);
    lpRow->addWidget(lpPort);
    lpRow->addWidget(lpAdd);
    lpRow->addWidget(lpRemove);
    lay->addWidget(providerKind_);
    lay->addWidget(providerModel_);
    lay->addWidget(providerEndpoint_);
    lay->addLayout(limitRow);
    lay->addWidget(limitsRefused_);  // MG-4692
    lay->addWidget(capabilities_);
    lay->addWidget(workspace_);
    lay->addWidget(streaming_);
    lay->addWidget(cachePrompts_);
    lay->addWidget(loopbackConsent_);
    lay->addLayout(keyRow);
    lay->addWidget(apiKeyStatus_);
    lay->addWidget(keyFileNote);
    lay->addLayout(fileRow);
    lay->addWidget(keyFileStatus_);
    lay->addLayout(accountRow);
    lay->addWidget(activeAccount_);
    lay->addWidget(accountNotice_);
    lay->addLayout(editRow);
    lay->addWidget(providerStatus_);
    lay->addWidget(localProfiles_);
    lay->addLayout(lpRow);
    refreshLocalProfiles();
    if (!prov_.keyFilePath.isEmpty()) reloadKeyFile();  // startup: the first account is selected automatically
    else applyKeySelection();
    refreshProvider();
    auto* limits = new QLabel(tr("Resource limits for optional workers: 30 s per request, 8 MiB output, sandboxed experiments: 256 MiB / 5 s CPU."), this);
    limits->setWordWrap(true);
    lay->addWidget(limits);
}
int ModelManager::engineCount() const { return static_cast<int>(gen::GeneratorRegistry::builtin().size()); }
void ModelManager::refreshModeNote() {
    if (!modeUnchosen_) return;
    // MG-4379: a lost mode and one that was never chosen are told apart: the first holds everything back.
    modeUnchosen_->setText(net_.modeLost ? tr("The network mode you chose cannot be read from the settings any more. Until you choose it again in this "
                                              "list the studio stays offline, Claude Code too. Choosing the entry that is shown counts as well.")
                                         : tr("No network mode was chosen yet. Claude Code still goes online until you choose one in this "
                                              "list; the other AI providers stay offline."));
    modeUnchosen_->setVisible(!modeStored_ || net_.modeLost);
}
void ModelManager::showMode() {
    if (!mode_) return;
    const QSignalBlocker b(mode_);
    mode_->setCurrentIndex(modeStored_ ? mode_->findData(int(net_.mode)) : -1);
    mode_->setAccessibleDescription(modeStored_ ? QString() : mode_->placeholderText());  // a list without an entry has no value to read
}
void ModelManager::persistNetwork() {
    std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
    // MG-4110: while no mode was chosen, editing hosts or LAN servers stores the lists only, never a mode.
    if (modeStored_) qt::saveNetworkSettings(*st, net_);
    else qt::saveNetworkLists(*st, net_);
    st->sync();
}
void ModelManager::editNetwork(const std::function<void(qt::NetworkSettings&)>& change) {
    const auto before = readStored();
    change(net_);
    persistNetwork();
    showStored(before);  // MG-172: the provider gate depends on the network mode, allowlist and local profiles
}
// Shows the rows; the row that was selected stays selected.
static void showRows(QListWidget* list, const QStringList& rows) {
    const QString selected = list->currentItem() ? list->currentItem()->text() : QString();
    list->clear();
    list->addItems(rows);
    if (const auto at = rows.indexOf(selected); at >= 0) list->setCurrentRow(int(at));
}
void ModelManager::refreshAllowlist() {
    QStringList rows;
    for (const auto& e : net_.allowlist) rows << QString("%1:%2  %3").arg(e.host).arg(e.port).arg(e.label);
    showRows(allowlist_, rows);
}
void ModelManager::setNetworkMode(qt::NetworkMode m) {
    editNetwork([this, m](qt::NetworkSettings& n) {
        n.mode = m;
        n.modeLost = false;  // MG-4379
        modeStored_ = true;  // MG-4110: any pick is a choice
    });
    if (!endpoint_->text().isEmpty()) setEndpoint(endpoint_->text());
}
template <class Entry>
static void addOnce(std::vector<Entry>& list, const Entry& e) {
    if (std::none_of(list.begin(), list.end(), [&](const Entry& x) { return x.host == e.host && x.port == e.port; })) list.push_back(e);
}
template <class Entry>
static void removeEntry(std::vector<Entry>& list, const Entry& e) {
    std::erase_if(list, [&](const Entry& x) { return x.host == e.host && x.port == e.port; });
}
void ModelManager::addKnownProvider(const QString& host) {
    for (const auto& k : qt::knownProviderEntries()) {
        if (k.host != host) continue;
        editNetwork([&k](qt::NetworkSettings& n) { addOnce(n.allowlist, k); });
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
    editNetwork([&probe](qt::NetworkSettings& n) { addOnce(n.allowlist, probe.allowlist.front()); });
    return true;
}
void ModelManager::removeAllowlistEntry(int index) {
    if (index < 0 || index >= int(net_.allowlist.size())) return;
    const qt::AllowlistEntry shown = net_.allowlist[std::size_t(index)];  // the list may have changed since
    editNetwork([&shown](qt::NetworkSettings& n) { removeEntry(n.allowlist, shown); });
}
QString ModelManager::endpointStatus() const { return status_->text(); }
void ModelManager::setEndpoint(const QString& url) {
    endpoint_->setText(url);
    if (url.isEmpty()) status_->setText(tr("No endpoint configured; planning runs offline."));
    else {
        auto v = qt::validateLoopbackUrl(url);
        if (!v) status_->setText(tr("Rejected: %1").arg(QString::fromStdString(v.error().message)));
        else if (net_.mode == qt::NetworkMode::Offline)
            status_->setText(modeStored_ ? tr("Endpoint accepted (loopback). Not contacted: networking is off until you choose a network mode.")
                                         : tr("Endpoint accepted (loopback). Not contacted: no network mode was chosen yet."));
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
    if (net_.mode == qt::NetworkMode::Offline && net_.modeLost) return qt::networkModeLostText();  // MG-4379
    if (!modeStored_) return tr("no network mode was chosen yet; choose Local only in the Models panel");  // MG-4436
    if (net_.mode == qt::NetworkMode::Offline) return tr("networking is off (offline mode); choose Local only in the Models panel");
    return QString();
}
std::optional<qt::LlmEndpointConfig> ModelManager::approvedLlm() const {
    if (!llmGateReason().isEmpty()) return std::nullopt;
    qt::LlmEndpointConfig cfg;
    cfg.baseUrl = endpoint_->text().trimmed();
    cfg.model = model_->text().trimmed();
    cfg.timeoutMs = 30000;  // documented worker limit
    cfg.network = net_;      // MG-139: the user's explicit network mode and allowlist
    cfg.consentPolicy.loopback = prov_.loopbackConsent;  // MG-486: the explicit loopback consent policy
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
    // MG-4036 send-rights: no-opened-song: the connection test sends a fixed short text, never a song.
    qt::ProviderChainOptions o;  // MG-482: shared pipeline (MG-486: a status check; refused without a consent source when required)
    o.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile_);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
    o.entry = qt::ProviderEntryPoint::ModelsConnectionTest;
    o.local = *cfg;
    {  // RP-179 C12-R1: a non-loopback endpoint is billable; the studio prices and recorded unpriced approval apply
        std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
        const qt::StudioProviderPrefs sp = qt::loadStudioProviderPrefs(*st);
        o.prices = qt::priceTableFor(sp);
        o.unpricedApproved = sp.allowUnpricedBillable;
        o.budget = qt::studioChainLimits(sp, qt::parameterLimits(settingsFile_, mg::ai::ProviderKind::LocalCompatible));  // MG-4287, MG-4735
    }
    o.spendCount = testSpend_;
    if (songRecord_) songRecord_(o, "connection_test");  // MG-4735: in the studio this is the window's count
    auto built = factory_->build(std::move(o));
    if (!built) {
        testResult_->setText(tr("Not contacted: %1.").arg(QString::fromStdString(built.error().message)));
        return testResult_->text();
    }
    qt::ProviderChain& p = *built.value();
    p.stateContent(mg::ai::SongContent::noSong());  // two fixed sentences
    // MG-547: the request runs on a worker thread; this thread keeps painting until it returns.
    using Reply = decltype(p.complete(std::string(), std::string()));
    auto r = runOffUiThread<Reply>(
        [&p] { return p.complete("You are a connectivity check for a local music tool.", "Reply with the single word OK."); });
    if (r.ok) testResult_->setText(tr("Connected to %1 (model '%2', %3 ms). Reply is shown only as a connectivity check.")
                                       .arg(QString::fromStdString(p.name()), QString::fromStdString(r.model)).arg(p.adapterElapsedMs()));
    else {
        const auto& all = p.budgetLedger().attempts();
        const std::string code = !all.empty() ? all.back().failureCode : std::string();
        if (code.rfind("budget.persistent", 0) == 0)
            testResult_->setText(tr("Not contacted: the request could not be entered in the song's cost record; nothing was sent."));
        else if (code.rfind("budget.", 0) == 0) testResult_->setText(tr("Not contacted: %1").arg(QString::fromStdString(r.error)));
        else testResult_->setText(tr("Connection failed: %1").arg(QString::fromStdString(r.error)));
    }
    return testResult_->text();
}

// ---------------- MG-172 provider settings ----------------
qt::ProviderSettings ModelManager::readStored() {
    const qt::ProviderSettings before = prov_;
    std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
    net_ = qt::loadNetworkSettings(*st);
    prov_ = qt::loadProviderSettings(*st);
    modeStored_ = qt::networkModeStored(*st);  // MG-4110
    return before;
}
void ModelManager::showStored(const qt::ProviderSettings& before) {
    // MG-4281: another writer changed the key file or the chosen account (Connect AI with a pasted key).
    if (prov_.keyFilePath != before.keyFilePath) reloadKeyFile();
    else if (prov_.selectedAccount != before.selectedAccount) applyKeySelection();
    // MG-4318: "Test connection" and local planning use the stored address and model, also after a removal in AI settings.
    const bool local = prov_.provider == qt::ProviderChoice::LocalCompatible;
    const bool nowLocal = local && before.provider != qt::ProviderChoice::LocalCompatible;
    if (prov_.localEndpoint != before.localEndpoint || nowLocal || (local && endpoint_->text().isEmpty())) setEndpoint(prov_.localEndpoint);
    if (prov_.localModel != before.localModel || nowLocal || (local && model_->text().isEmpty())) model_->setText(prov_.localModel);
    refreshModeNote();
    showMode();
    refreshAllowlist();
    refreshLocalProfiles();
    refreshProvider();
    refreshLlmGate();
}
void ModelManager::editProvider(const std::function<void(qt::ProviderSettings&)>& change) {
    const auto before = readStored();
    change(prov_);
    persistProvider();
    showStored(before);
}
void ModelManager::reloadProviderSettings() {
    showStored(readStored());
    emit providerChanged();
}
void ModelManager::persistProvider() {
    std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
    qt::saveProviderSettings(*st, prov_);
    // MG-483: remember the nonsecret profile (opaque id, kind, origin, model, capabilities) of a complete provider
    // choice; incomplete settings (e.g. no model yet) register nothing. Never a key or an e-mail address.
    if (auto profile = qt::profileFromSettings(prov_); profile && profile.value().kind != mg::ai::ProviderKind::Offline) {
        auto reg = qt::loadProviderProfiles(*st);
        if (reg.add(profile.value())) qt::saveProviderProfiles(*st, reg);
    }
}
mg::ai::ProviderProfileRegistry ModelManager::providerProfiles() const {
    std::unique_ptr<QSettings> st = qt::openUserSettings(settingsFile_);
    return qt::loadProviderProfiles(*st);
}
void ModelManager::refreshProvider() {
    if (!providerKind_) return;
    const bool claude = prov_.provider == qt::ProviderChoice::Claude;
    const bool local = prov_.provider == qt::ProviderChoice::LocalCompatible;
    {
        QSignalBlocker b1(providerKind_), b2(maxTokens_), b3(timeout_), b4(maxRequests_);
        providerKind_->setCurrentIndex(providerKind_->findData(int(prov_.provider)));
        maxTokens_->setValue(prov_.limits.maxOutputTokens);
        timeout_->setValue(prov_.limits.timeoutSeconds);
        maxRequests_->setValue(prov_.limits.maxRequestsPerSession);
    }
    providerModel_->setText(claude ? prov_.claudeModel : local ? prov_.localModel : QString());
    providerModel_->setEnabled(claude || local);
    providerEndpoint_->setText(claude ? prov_.claudeEndpoint : local ? prov_.localEndpoint : QString());
    providerEndpoint_->setPlaceholderText(claude ? QString(qt::kAnthropicApiBase) + tr(" (official API; leave empty)") : QStringLiteral("http://127.0.0.1:1234/v1"));
    providerEndpoint_->setEnabled(claude || local);
    workspace_->setText(prov_.workspaceId);
    workspace_->setEnabled(claude);
    {
        QSignalBlocker b(streaming_);
        streaming_->setChecked(prov_.streaming);
    }
    streaming_->setEnabled(claude);
    {
        QSignalBlocker b(cachePrompts_);
        cachePrompts_->setChecked(prov_.cachePrompts);
    }
    cachePrompts_->setEnabled(claude);
    {
        QSignalBlocker b(loopbackConsent_);
        loopbackConsent_->setChecked(loopbackConsentRequired());
    }
    capabilities_->setText(qt::describeCapabilities(qt::capabilitiesFor(prov_)));
    const QString bad = storedKeyProblem(), unread = keyStoreProblem();
    apiKeyStatus_->setText(!unread.isEmpty() ? unread.left(1).toUpper() + unread.mid(1)
                           : usesSessionKey() ? tr(mg::ai::kSessionOnlyKeyText)  // MG-1302
                           : hasApiKey()   ? tr("API key stored in %1").arg(store_->backendName())
                           : bad.isEmpty() ? tr("No API key stored")
                                           : tr("The stored value is not a usable Claude key and is never sent: %1").arg(bad));
    if (migration_.secretsKept > 0 && !hasApiKey() && qt::keptKeyInFile(*qt::openUserSettings(settingsFile_), migration_))  // MG-4962
        apiKeyStatus_->setText(apiKeyStatus_->text() + "\n" +
                               (bad.isEmpty() && unread.isEmpty() && !migration_.storeRefused  // the store works by now and holds nothing
                                    ? tr("A Claude key from older settings is still in the settings file as plain text, because the key store could not take it "
                                         "when MidiGenesis started. Start MidiGenesis again, or save a key here. The next start then removes it from the file.")
                                : bad.isEmpty()
                                    ? tr("A Claude key from older settings is still in the settings file as plain text, because the key store could not take it. "
                                         "Make the key store work again (for example, unlock it) and start MidiGenesis again, or save a key here. The next start "
                                         "then removes it from the file.")
                                    : tr("A Claude key from older settings is still in the settings file as plain text, because the stored value was not "
                                         "overwritten. Save a key here, or remove the stored value, and start MidiGenesis again. That start then removes it from "
                                         "the file.")));
    refreshAccounts();
    const QString why = providerGateReason();
    const QString limit = qt::localLimitProblem(prov_);  // MG-4430
    providerStatus_->setText(!why.isEmpty()     ? tr("Not available: %1").arg(why)
                             : !limit.isEmpty() ? limit
                                                : tr("Ready: nothing is sent until you start a request (and allow it)."));
    emit providerChanged();
}
void ModelManager::setProvider(qt::ProviderChoice c) {
    editProvider([this, c](qt::ProviderSettings& p) {
        p.provider = c;
        if (c != qt::ProviderChoice::LocalCompatible) return;  // keep the MG-117 loopback gate in sync
        setEndpoint(p.localEndpoint);
        model_->setText(p.localModel);
    });
}
bool ModelManager::setProviderModel(const QString& model) {
    auto v = qt::validateModelId(model);
    if (!v) {
        providerStatus_->setText(tr("Rejected model id: %1").arg(QString::fromStdString(v.error().message)));
        return false;
    }
    const auto shown = prov_.provider;  // MG-4318: the text is for the provider shown, also if another one is stored by now
    if (shown == qt::ProviderChoice::Offline) return false;
    editProvider([&](qt::ProviderSettings& p) {
        (shown == qt::ProviderChoice::Claude ? p.claudeModel : p.localModel) = v.value();
        if (shown == qt::ProviderChoice::LocalCompatible) model_->setText(v.value());
    });
    return true;
}
void ModelManager::setProviderEndpoint(const QString& url) {
    const QString u = url.trimmed().left(qt::kMaxEndpointUrlLength);
    const auto shown = prov_.provider;
    if (shown == qt::ProviderChoice::Offline) return;
    editProvider([&](qt::ProviderSettings& p) {
        if (shown == qt::ProviderChoice::LocalCompatible && p.localEndpoint != u) p.local.supportsGrammar = false;  // MG-1254: stated about the old server
        (shown == qt::ProviderChoice::Claude ? p.claudeEndpoint : p.localEndpoint) = u;
        if (shown == qt::ProviderChoice::LocalCompatible) setEndpoint(u);
    });
}
bool ModelManager::setLimits(const qt::ProviderLimits& l) {
    auto v = qt::validateLimits(l);
    if (!v) {
        refreshProvider();  // restores the previous valid values in the spin boxes
        providerStatus_->setText(tr("Rejected limits: %1").arg(QString::fromStdString(v.error().message)));
        return false;
    }
    const qt::ProviderLimits shown = prov_.limits, now = v.value();
    editProvider([&](qt::ProviderSettings& p) {  // MG-4318: a limit still as shown was not changed here
        if (now.maxOutputTokens != shown.maxOutputTokens) p.limits.maxOutputTokens = now.maxOutputTokens;
        if (now.timeoutSeconds != shown.timeoutSeconds) p.limits.timeoutSeconds = now.timeoutSeconds;
        if (now.maxRequestsPerSession != shown.maxRequestsPerSession) p.limits.maxRequestsPerSession = now.maxRequestsPerSession;
    });
    return true;
}
bool ModelManager::setWorkspaceId(const QString& id) {
    QString now;
    if (!id.trimmed().isEmpty()) {
        auto v = qt::validateWorkspaceId(id);
        if (!v) {
            workspace_->setText(prov_.workspaceId);
            providerStatus_->setText(tr("Rejected workspace id: %1").arg(QString::fromStdString(v.error().message)));
            return false;
        }
        now = v.value();
    }
    editProvider([&now](qt::ProviderSettings& p) { p.workspaceId = now; });
    return true;
}
void ModelManager::setLoopbackConsentRequired(bool on) {
    editProvider([on](qt::ProviderSettings& p) { p.loopbackConsent = on ? mg::ai::LoopbackConsent::Require : mg::ai::LoopbackConsent::Exempt; });
}
void ModelManager::setStreaming(bool on) {
    editProvider([on](qt::ProviderSettings& p) { p.streaming = on; });
}
void ModelManager::setCachePrompts(bool on) {
    editProvider([on](qt::ProviderSettings& p) { p.cachePrompts = on; });
}
void ModelManager::setBatchOptIn(bool on) {
    editProvider([on](qt::ProviderSettings& p) { p.batchOptIn = on; });
}
void ModelManager::setCredentialStore(std::shared_ptr<qt::CredentialStore> store, const QString& target) {
    if (store) store_ = std::move(store);
    if (!target.isEmpty()) credentialTarget_ = target;
    refreshProvider();
}
bool ModelManager::hasApiKey() const {
    return qt::readClaudeKey(*store_, credentialTarget_).ok();
}
QString ModelManager::storedKeyProblem() const {
    const auto k = qt::readClaudeKey(*store_, credentialTarget_);
    if (k.ok() || k.error().code == "cred.none" || qt::keyErrorIsItsOwnSentence(k.error().code)) return {};
    return QString::fromStdString(k.error().message);
}
QString ModelManager::keyStoreProblem() const {
    const auto k = qt::readClaudeKey(*store_, credentialTarget_);
    return !k.ok() && qt::keyErrorIsItsOwnSentence(k.error().code) ? QString::fromStdString(k.error().message) : QString();
}
bool ModelManager::saveApiKey(const QString& key) {
    auto r = qt::enterClaudeKey(*store_, credentialTarget_, key);  // MG-4060: checks first; the old key stays on a refusal
    if (apiKey_) apiKey_->clear();
    applyKeySelection();
    refreshProvider();
    if (!r) {
        const bool stored = r.error().code == qt::kKeyNotConfirmedCode;  // MG-1302: stored, but not to be used yet
        apiKeyStatus_->setText((stored ? QStringLiteral("%1") : tr("Key not saved: %1")).arg(qt::redactSecrets(QString::fromStdString(r.error().message), {key})));
        return false;
    }
    return true;
}
bool ModelManager::usesSessionKey() const {
    return credentialTarget_ == QLatin1String(qt::kClaudeCredentialTarget) && store_->sessionKey() && store_->sessionKey()->held();
}
void ModelManager::removeApiKey() {
    if (usesSessionKey()) {  // MG-1302: only the key of this session; the line then says what is stored
        (void)store_->sessionKey()->forget();
        applyKeySelection();
        refreshProvider();
        return;
    }
    qt::noteKeyChange(credentialTarget_);
    const auto removed = store_->remove(credentialTarget_);
    const bool left = store_->read(credentialTarget_).has_value();
    applyKeySelection();
    refreshProvider();
    if (removed.ok() && !left) return;  // the line now says that no key is stored
    // MG-4362: the reason is the delete's own; a read before it can't tell "no key" from a store that doesn't answer.
    const QString reason = removed.ok() ? tr("the stored key is still present after the delete")
                                        : qt::redactSecrets(QString::fromStdString(removed.error().message));
    QString text = tr("The key could not be removed: %1").arg(reason);
    if (left) text += (reason.endsWith(QLatin1Char('.')) ? QStringLiteral(" ") : QStringLiteral(". ")) + apiKeyStatus_->text();  // "API key stored in ..."
    apiKeyStatus_->setText(text);
}
bool ModelManager::addLocalProfile(const QString& host, int port, const QString& label) {
    const QString h = host.trimmed().toLower();
    if (h.isEmpty() || port < 1 || port > 65535) return false;
    qt::NetworkSettings probe;
    probe.mode = qt::NetworkMode::LocalOnly;
    probe.localProfiles.push_back({h, port, label});
    const QString url = (h.contains(':') ? QString("http://[%1]:%2/") : QString("http://%1:%2/")).arg(h).arg(port);
    if (qt::evaluateEndpoint(url, probe).code != "net.ok_local_profile") return false;  // canonical private IP literal only
    editNetwork([&probe](qt::NetworkSettings& n) { addOnce(n.localProfiles, probe.localProfiles.front()); });
    return true;
}
void ModelManager::removeLocalProfile(int index) {
    if (index < 0 || index >= int(net_.localProfiles.size())) return;
    const qt::LocalProfile shown = net_.localProfiles[std::size_t(index)];
    editNetwork([&shown](qt::NetworkSettings& n) { removeEntry(n.localProfiles, shown); });
}
void ModelManager::refreshLocalProfiles() {
    if (!localProfiles_) return;
    QStringList rows;
    for (const auto& p : net_.localProfiles) rows << QString("%1:%2  %3").arg(p.host).arg(p.port).arg(p.label);
    showRows(localProfiles_, rows);
}
QString ModelManager::providerGateReason() const {
    switch (prov_.provider) {
        case qt::ProviderChoice::Offline: return tr("the provider is Offline; choose a provider in the Models panel");
        case qt::ProviderChoice::LocalCompatible:
            if (!qt::validateModelId(prov_.localModel).ok()) return tr("no model id entered for the local server");
            return llmGateReason();
        case qt::ProviderChoice::Claude: break;
    }
    if (const QString why = claudeGateReason(); !why.isEmpty()) return why;
    if (pool_->exhausted())
        return tr("every key-file account was rejected (401/403); fix the keys, reload the key file or use Switch account");
    if (const QString why = chosenAccountProblem(); !why.isEmpty()) return why;  // MG-4286: never another account's key
    if (const QString bad = hasUsableKey() ? QString() : storedKeyProblem(); !bad.isEmpty())
        return tr("the stored value is not a usable Claude key (%1); replace or remove it").arg(bad);
    if (const QString unread = hasUsableKey() ? QString() : keyStoreProblem(); !unread.isEmpty()) return unread;  // MG-4855
    if (!hasUsableKey() && pool_->size() > 0)
        return qt::keyStoreWords(tr("the Credential Manager key is chosen in the Models panel, but there is no API key stored; nothing was sent and no other key "
                  "was used. Store the key again or choose an account of the key file there"));
    if (!hasUsableKey()) return tr("no API key stored; paste your key and choose Save key, or load a key file");
    return QString();
}
QString ModelManager::claudeGateReason() const {
    if (!qt::validateModelId(prov_.claudeModel).ok()) return tr("no Claude model id entered");
    if (const QString held = qt::savedModelHold(prov_); !held.isEmpty()) return held;  // MG-2576 (T011): never used silently
    if (net_.mode == qt::NetworkMode::Offline && net_.modeLost) return qt::networkModeLostText();  // MG-4379
    if (!modeStored_) return tr("no network mode was chosen yet; choose a network mode first");  // MG-4436
    if (net_.mode == qt::NetworkMode::Offline) return tr("networking is off (offline network mode); choose a network mode first");
    const QString base = prov_.claudeEndpoint.trimmed().isEmpty() ? QString(qt::kAnthropicApiBase) : prov_.claudeEndpoint.trimmed();
    const auto d = qt::evaluateEndpoint(base + "/v1/messages", net_);
    return d.allowed ? QString() : tr("the endpoint is refused by the network policy: %1").arg(d.reason);
}
std::optional<qt::ClaudeConfig> ModelManager::claudeConfig(qt::ConsentCheck consent) const {
    if (prov_.provider != qt::ProviderChoice::Claude || !providerGateReason().isEmpty()) return std::nullopt;
    // MG-4286: the key of the chosen account, read on every send, so an announced failover and a switch apply.
    auto cfg = qt::claudeConfigFrom(prov_, net_, chosenAccountKey(qt::makeCredentialSource(store_, {credentialTarget_, false})), std::move(consent));
    cfg.streamIdleTimeoutMs = streamIdleMs_;
    return cfg;
}

// ---------------- MG-169/MG-172 amendment: key file and accounts ----------------
bool ModelManager::hasUsableKey() const { return credentialManagerChosen() ? hasApiKey() : chosenAccountProblem().isEmpty(); }
QString ModelManager::activeAccountEmail() const { return QString::fromStdString(pool_->activeEmail()); }

void ModelManager::applyKeySelection() {
    std::vector<mg::ai::KeyAccount> byEmail;  // e-mails only: the resolver needs no key text
    for (const auto& e : pool_->emails()) byEmail.push_back({e, {}, 0, 0});
    const auto sel = mg::ai::resolveKeySelection(byEmail, prov_.selectedAccount.toStdString(), hasApiKey());
    keySelectionNote_ = qt::keyStoreWords(QString::fromStdString(sel.note));
    // MG-4281: what the person chose, without the fall-through of the rule above.
    const QString& chosen = prov_.selectedAccount;
    if (chosen == QLatin1String(mg::ai::kCredentialManagerAccount) || (chosen.isEmpty() && prov_.keyFilePath.isEmpty()))
        *claudeKeyChoice_ = ClaudeKeyChoice::CredentialManager;
    else if (sel.source == mg::ai::KeySource::ExplicitSelection || (chosen.isEmpty() && sel.source == mg::ai::KeySource::KeyFileFirst))
        *claudeKeyChoice_ = ClaudeKeyChoice::KeyFile;
    else *claudeKeyChoice_ = ClaudeKeyChoice::Unusable;
    // MG-4286: an account that was not chosen is never the active one.
    const bool fromFile = *claudeKeyChoice_ == ClaudeKeyChoice::KeyFile;
    pool_->selectIndex(fromFile ? sel.index : -1);
    resolvedIndex_ = fromFile ? sel.index : -1;
    keySource_ = fromFile || (credentialManagerChosen() && hasApiKey()) ? sel.source : mg::ai::KeySource::None;
}

QString ModelManager::chosenAccountProblem() const {
    const ClaudeKeyChoice choice = *claudeKeyChoice_;
    if (choice == ClaudeKeyChoice::CredentialManager || (choice == ClaudeKeyChoice::KeyFile && pool_->activeIndex() >= 0)) return QString();
    QString why;
    if (choice == ClaudeKeyChoice::KeyFile) why = tr("the provider rejected every account of the key file");
    else if (prov_.keyFilePath.isEmpty()) why = tr("no key file is loaded");
    else if (pool_->size() > 0) why = tr("the account is not in the key file");
    else why = keyFileIssues_.isEmpty() ? tr("the key file holds no account") : QString(keyFileIssues_).replace(QLatin1Char('\n'), QStringLiteral("; "));
    const QString who = prov_.selectedAccount.isEmpty() ? tr("the first account") : prov_.selectedAccount;
    const QString file = prov_.keyFilePath.isEmpty() ? tr("none") : QFileInfo(prov_.keyFilePath).fileName();  // never the full path
    return tr("the Claude account chosen in the Models panel cannot be used: %1, key file %2 (%3); nothing was sent and no other key was "
              "used. Load the key file again or choose another account there")
        .arg(who, file, why);
}

std::uint64_t ModelManager::heldSessionKeyNumber() const { return usesSessionKey() ? store_->sessionKey()->number() : 0; }

qt::CredentialSource ModelManager::onlyWithKey(std::uint64_t number, qt::CredentialSource key) const {
    const bool claudeTarget = credentialTarget_ == QLatin1String(qt::kClaudeCredentialTarget);
    return [number, key = std::move(key), store = store_, claudeTarget]() -> std::optional<QString> {
        auto k = key ? key() : std::nullopt;  // read first: a number that is still the same then belongs to this key
        return (claudeTarget && store->sessionKey() ? store->sessionKey()->number() : 0) == number ? k : std::nullopt;
    };
}

QString ModelManager::keyInUseText(const QString& account) const {
    if (account != QLatin1String(mg::ai::kCredentialManagerAccount)) return tr("the key of %1").arg(account);
    return heldSessionKeyNumber() != 0 ? tr("the key kept for this session") : tr("the stored key");
}

qt::CredentialSource ModelManager::chosenAccountKey(qt::CredentialSource credentialManager) const {
    return [choice = claudeKeyChoice_, pool = pool_, credentialManager = std::move(credentialManager)]() -> std::optional<QString> {
        if (*choice == ClaudeKeyChoice::CredentialManager) return credentialManager ? credentialManager() : std::nullopt;
        if (*choice == ClaudeKeyChoice::KeyFile)
            if (auto k = pool->activeKey()) return QString::fromStdString(*k);
        return std::nullopt;  // never another key
    };
}

QString ModelManager::chosenAccountName() const {
    if (!hasUsableKey()) return QString();
    return credentialManagerChosen() ? QString::fromLatin1(mg::ai::kCredentialManagerAccount) : activeAccountEmail();
}

QString ModelManager::accountProblem(const QString& account) const {
    if (account == QLatin1String(mg::ai::kCredentialManagerAccount))
        return hasApiKey() ? QString() : tr("no usable API key is stored there; nothing was sent and no other key was used. Store the key again");
    if (pool_->keyFor(account.toStdString())) return QString();
    QString why;
    if (prov_.keyFilePath.isEmpty()) why = tr("no key file is loaded");
    else if (pool_->size() > 0) why = tr("the account is not in the key file");
    else why = keyFileIssues_.isEmpty() ? tr("the key file holds no account") : QString(keyFileIssues_).replace(QLatin1Char('\n'), QStringLiteral("; "));
    const QString file = prov_.keyFilePath.isEmpty() ? tr("none") : QFileInfo(prov_.keyFilePath).fileName();  // never the full path
    return tr("key file %1: %2; nothing was sent and no other key was used. Load the key file with this account again").arg(file, why);
}

std::optional<qt::ClaudeConfig> ModelManager::claudeConfigFor(const QString& account, qt::ConsentCheck consent) const {
    if (prov_.provider != qt::ProviderChoice::Claude || !claudeGateReason().isEmpty() || !accountProblem(account).isEmpty()) return std::nullopt;
    qt::CredentialSource key = [pool = pool_, email = account.toStdString()]() -> std::optional<QString> {
        if (auto k = pool->keyFor(email)) return QString::fromStdString(*k);
        return std::nullopt;  // never another key
    };
    if (account == QLatin1String(mg::ai::kCredentialManagerAccount)) key = qt::makeCredentialSource(store_, {credentialTarget_, false});
    auto cfg = qt::claudeConfigFrom(prov_, net_, std::move(key), std::move(consent));
    cfg.streamIdleTimeoutMs = streamIdleMs_;
    return cfg;
}

QString ModelManager::storedKeyName() { return qt::keyStoreWords(tr("Windows Credential Manager key")); }

std::function<mg::ai::PayingAccount()> ModelManager::chosenAccount(qt::CredentialSource credentialManager) const {
    return [choice = claudeKeyChoice_, pool = pool_, credentialManager = std::move(credentialManager), stored = storedKeyName().toStdString()] {
        const ClaudeKeyChoice now = *choice;
        if (now == ClaudeKeyChoice::KeyFile) return pool->activeAccount().value_or(mg::ai::PayingAccount{});
        const auto key = now == ClaudeKeyChoice::CredentialManager && credentialManager ? credentialManager() : std::nullopt;
        return key ? mg::ai::PayingAccount{stored, key->trimmed().toStdString()} : mg::ai::PayingAccount{};
    };
}

AccountInUse ModelManager::makeAccount(bool namedOnly) const {
    AccountInUse::Read read = chosenAccount(qt::makeCredentialSource(store_, {credentialTarget_, false}));
    AccountInUse::Ask ask = [self = QPointer<const ModelManager>(this)](const QString& question) {
        if (!self) return false;
        if (self->accountAsk_) return self->accountAsk_(question);
        QMessageBox box(QMessageBox::Question, tr("Another Claude account"), question, QMessageBox::Yes | QMessageBox::No, self->window());
        box.setAccessibleName(tr("Question about the Claude account that pays"));
        box.setTextFormat(Qt::PlainText);
        box.setDefaultButton(QMessageBox::No);
        box.setEscapeButton(QMessageBox::No);
        return box.exec() == QMessageBox::Yes;
    };
    AccountInUse::NameOf nameOf = [pool = pool_, stored = qt::makeCredentialSource(store_, {credentialTarget_, false})](const std::string& mark) {
        if (const std::string name = pool->nameOf(mark); !name.empty()) return QString::fromStdString(name);
        const auto key = stored();
        return key && mg::ai::sameAccount(mark, {storedKeyName().toStdString(), key->trimmed().toStdString()}) ? storedKeyName() : QString();
    };
    if (namedOnly)
        return AccountInUse::namedOnly(std::move(read), std::move(ask), std::move(nameOf), storedKeyName().toStdString(),
                                       [target = credentialTarget_] { return qt::keyChanges(target); });
    return {std::move(read), std::move(ask), std::move(nameOf)};
}

AccountInUse ModelManager::accountInUse() const { return makeAccount(false); }

// Ruling 620: the key file's accounts are in memory, so only the Credential Manager key waits for the press.
AccountInUse ModelManager::accountNamedOnly() const { return makeAccount(credentialManagerChosen()); }

bool ModelManager::reloadKeyFile() {
    keyFileIssues_.clear();
    if (prov_.keyFilePath.isEmpty()) {
        pool_->clear();
        applyKeySelection();
        refreshProvider();
        return false;
    }
    auto r = qt::loadKeyFile(prov_.keyFilePath);
    if (!r) {
        pool_->clear();
        keyFileIssues_ = QString::fromStdString(r.error().message);
    } else {
        auto parsed = std::move(r).take();
        keyFileIssues_ = QString::fromStdString(mg::ai::describeIssues(parsed.issues));
        pool_->setAccounts(std::move(parsed.accounts));
    }
    applyKeySelection();
    refreshProvider();
    return pool_->size() > 0;
}

bool ModelManager::loadKeyFile(const QString& path) {
    const QString p = qt::sanitizeKeyFilePath(path);
    if (p.isEmpty()) {
        if (keyFileStatus_) keyFileStatus_->setText(tr("Rejected key file path."));
        return false;
    }
    auto before = readStored();
    prov_.keyFilePath = p;
    persistProvider();
    const bool loaded = reloadKeyFile();  // also when the same file is chosen again
    before.keyFilePath = prov_.keyFilePath;  // read just now, with the account
    before.selectedAccount = prov_.selectedAccount;
    showStored(before);
    return loaded;
}

void ModelManager::stopUsingKeyFile() {
    auto before = readStored();
    prov_.keyFilePath.clear();
    if (prov_.selectedAccount != QLatin1String(mg::ai::kCredentialManagerAccount)) prov_.selectedAccount.clear();
    persistProvider();
    reloadKeyFile();
    before.keyFilePath = prov_.keyFilePath;  // read just now, with the account
    before.selectedAccount = prov_.selectedAccount;
    showStored(before);
}

bool ModelManager::switchAccount(const QString& selection) {
    const QString sel = qt::sanitizeAccountSelection(selection);
    if (sel.isEmpty()) return false;
    showStored(readStored());  // MG-4318: the accounts of the key file stored by now
    const bool cm = sel == QLatin1String(mg::ai::kCredentialManagerAccount);
    if (cm) {
        if (!hasApiKey()) return false;
    } else if (!pool_->selectEmail(sel.toStdString())) {
        return false;
    }
    prov_.selectedAccount = sel;  // the e-mail (or the Credential Manager token), never the key
    persistProvider();
    applyKeySelection();
    notices_ << tr("Switched to %1 by your choice.").arg(cm ? qt::keyStoreWords(tr("the Credential Manager key")) : sel);
    if (accountNotice_) accountNotice_->setText(notices_.back());
    refreshProvider();
    return true;
}

bool ModelManager::saveAccountToKeyFile(const QString& email, const QString& key) {
    if (accountKey_) accountKey_->clear();
    if (prov_.keyFilePath.isEmpty()) {
        if (keyFileStatus_) keyFileStatus_->setText(tr("Not saved: choose a key file first (Load key file...)."));
        return false;
    }
    auto r = qt::saveKeyFileAccount(prov_.keyFilePath, email, key);
    if (!r) {
        if (keyFileStatus_)
            keyFileStatus_->setText(tr("Not saved: %1").arg(qt::redactSecrets(QString::fromStdString(r.error().message), {key})));
        return false;
    }
    reloadKeyFile();
    if (keyFileStatus_) keyFileStatus_->setText(keyFileStatus_->text() + tr(" Saved %1 to the key file.").arg(email.trimmed()));
    return true;
}

bool ModelManager::saveAccountToCredentialManager(const QString& key) {
    if (accountKey_) accountKey_->clear();
    const bool ok = saveApiKey(key);
    if (ok && keyFileStatus_ && pool_->size() > 0)
        keyFileStatus_->setText(keyFileStatus_->text() +
                                tr(" Saved to %1; choose it in the account list and Switch account to use it while a key file is loaded.")
                                    .arg(store_->backendName()));
    return ok;
}

void ModelManager::showAccountNotice(const mg::ai::AccountNotice& n) {
    notices_ << QString::fromStdString(n.text);
    if (accountNotice_) accountNotice_->setText(notices_.back());
    refreshProvider();
}

void ModelManager::refreshAccounts() {
    if (!accounts_) return;
    {
        QSignalBlocker b(accounts_);
        accounts_->clear();
        const auto emails = pool_->emails();
        const auto masks = pool_->maskedKeys();
        for (std::size_t i = 0; i < emails.size(); ++i) {
            QString label = QString::fromStdString(emails[i]) + "  (" + QString::fromStdString(masks[i]) + ")";
            if (pool_->isUnusable(static_cast<int>(i))) label += tr("  [rejected this session]");
            accounts_->addItem(label, QString::fromStdString(emails[i]));
        }
        if (hasApiKey()) accounts_->addItem(qt::keyStoreWords(tr("Credential Manager key")), QString(mg::ai::kCredentialManagerAccount));
        const int active = pool_->activeIndex();
        if (active >= 0) accounts_->setCurrentIndex(active);
        else accounts_->setCurrentIndex(credentialManagerChosen() && hasApiKey() ? accounts_->count() - 1 : -1);
    }
    {
        QSignalBlocker b(keyFilePath_);
        keyFilePath_->setText(prov_.keyFilePath);
    }
    QString status = prov_.keyFilePath.isEmpty() ? tr("No key file configured.") : tr("%1 account(s) loaded from the key file.").arg(pool_->size());
    if (!keyFileIssues_.isEmpty()) status += tr(" Problems: %1").arg(keyFileIssues_);
    keyFileStatus_->setText(status);
    QString active;
    const int idx = pool_->activeIndex();
    if (idx >= 0) {
        const auto masks = pool_->maskedKeys();
        QString src = tr("after automatic failover");
        if (idx == resolvedIndex_ && keySource_ == mg::ai::KeySource::ExplicitSelection) src = tr("your selection");
        else if (idx == resolvedIndex_ && keySource_ == mg::ai::KeySource::KeyFileFirst) src = tr("first key-file account");
        active = tr("Active key: %1 (%2), %3.").arg(activeAccountEmail(), QString::fromStdString(masks[static_cast<std::size_t>(idx)]), src);
    } else if (pool_->exhausted()) {
        active = tr("Active key: none - every key-file account was rejected.");
    } else if (!hasUsableKey() && !(prov_.keyFilePath.isEmpty() && prov_.selectedAccount.isEmpty())) {
        active = tr("Active key: none - the chosen account cannot be used, and no other key is used instead.");  // MG-4286
    } else if (usesSessionKey()) {
        active = tr("Active key: the key of this session.");
    } else if (hasApiKey()) {
        active = tr("Active key: the %1 key.").arg(store_->backendName());
    } else {
        active = tr("Active key: none.");
    }
    if (!keySelectionNote_.isEmpty()) active += " " + tr("Note: %1.").arg(keySelectionNote_);
    activeAccount_->setText(active);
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
        return QMessageBox::question(this, tr("Delete composition"), tr("Permanently remove '%1' from the library index?").arg(id),
                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;  // MG-4864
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
    for (QPushButton* b : {enable, disable, rescanBtn}) b->setAutoDefault(false);  // MG-5007: Enter never turns an extension on
    message_ = new QLabel(this);
    message_->setObjectName("extensionMessage");
    message_->setAccessibleName(tr("Extension status message"));
    message_->setWordWrap(true);
    connect(enable, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) enableRow(table_->currentRow()); });
    connect(disable, &QPushButton::clicked, this, [this] { if (table_->currentRow() >= 0) disableRow(table_->currentRow()); });
    connect(rescanBtn, &QPushButton::clicked, this, &ExtensionsDialog::rescan);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setAutoDefault(false);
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
    FocusNavigator::normalizeTabKeys(this);  // MG-528: Tab leaves the extension table (no keyboard trap)
    exposeLabelTextTree(this);              // MG-529: status labels speak their live text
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
    QString st = !m.valid                       ? tr("refused: %1").arg(m.problem)
                 : host_->enabled(m.id)         ? tr("enabled (isolated process)")
                 : host_->workerStopped(m.id)   ? tr("unavailable: its worker process stopped; enable it again")  // MG-1741
                 : !host_->startProblem(m.id).isEmpty() ? tr("disabled (could not start: %1)").arg(host_->startProblem(m.id))
                                                : tr("disabled");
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
