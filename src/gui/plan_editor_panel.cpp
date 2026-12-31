// MG-452 plan editor panel.
#include "plan_editor_panel.h"

#include <algorithm>
#include <map>
#include <set>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace mg::gui {

namespace {
constexpr int kPlannedName = Qt::UserRole;  // MG-3986: on a name cell, the name of the section in the AI's plan
QString q(const std::string& s) { return QString::fromStdString(s); }
std::string s(const QString& t) { return t.toStdString(); }
const orch::TaskKind kKinds[8] = {orch::TaskKind::Form, orch::TaskKind::Harmony, orch::TaskKind::Motif, orch::TaskKind::Review,
                                  orch::TaskKind::Bass, orch::TaskKind::Rhythm, orch::TaskKind::Orchestration, orch::TaskKind::Expression};
QStringList splitList(const QString& text, QChar sep) {
    QStringList out;
    for (const auto& part : text.split(sep)) {
        const QString t = part.trimmed();
        if (!t.isEmpty()) out << t;
    }
    return out;
}
}  // namespace

PlanEditorPanel::PlanEditorPanel(ws::WorkspaceService& song, orch::SessionService* sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(sessions), editor_(std::make_unique<orch::PlanEditor>(song)) {
    setObjectName("planEditorPanel");
    setAccessibleName(tr("Plan editor"));
    auto* root = new QVBoxLayout(this);

    auto* top = new QHBoxLayout();
    plans_ = new QComboBox(this);
    plans_->setObjectName("planEditorPlans");
    plans_->setAccessibleName(tr("Saved plans with status"));
    newButton_ = new QPushButton(tr("Ne&w plan"), this);
    newButton_->setObjectName("planEditorNew");
    newButton_->setAccessibleName(tr("Start a new unsaved plan"));
    top->addWidget(new QLabel(tr("Plan:"), this));
    top->addWidget(plans_, 1);
    top->addWidget(newButton_);
    root->addLayout(top);

    auto* briefBox = new QGroupBox(tr("Brief"), this);
    auto* form = new QFormLayout(briefBox);
    name_ = new QLineEdit(briefBox);
    name_->setObjectName("planEditorName");
    name_->setAccessibleName(tr("Plan name"));
    name_->setMaxLength(int(orch::kMaxPlanNameBytes));
    form->addRow(tr("Na&me"), name_);
    prompt_ = new QPlainTextEdit(briefBox);
    prompt_->setObjectName("planEditorPrompt");
    prompt_->setAccessibleName(tr("Musical prompt"));
    prompt_->setTabChangesFocus(true);
    form->addRow(tr("&Prompt"), prompt_);
    genre_ = new QLineEdit(briefBox);
    genre_->setObjectName("planEditorGenre");
    genre_->setAccessibleName(tr("Genre"));
    form->addRow(tr("Genre"), genre_);
    mood_ = new QLineEdit(briefBox);
    mood_->setObjectName("planEditorMood");
    mood_->setAccessibleName(tr("Mood"));
    form->addRow(tr("Moo&d"), mood_);
    key_ = new QLineEdit(briefBox);
    key_->setObjectName("planEditorKey");
    key_->setAccessibleName(tr("Key"));
    form->addRow(tr("&Key"), key_);
    tempo_ = new QSpinBox(briefBox);
    tempo_->setObjectName("planEditorTempo");
    tempo_->setAccessibleName(tr("Tempo in beats per minute"));
    tempo_->setRange(0, 400);
    form->addRow(tr("Tempo (BPM)"), tempo_);
    auto* meter = new QHBoxLayout();
    meterNum_ = new QSpinBox(briefBox);
    meterNum_->setObjectName("planEditorMeterNumerator");
    meterNum_->setAccessibleName(tr("Beats per bar"));
    meterNum_->setRange(0, 64);
    meterDen_ = new QComboBox(briefBox);
    meterDen_->setObjectName("planEditorMeterDenominator");
    meterDen_->setAccessibleName(tr("Beat unit"));
    for (int d : {1, 2, 4, 8, 16, 32}) meterDen_->addItem(QString::number(d), d);
    meter->addWidget(meterNum_);
    meter->addWidget(new QLabel("/", briefBox));
    meter->addWidget(meterDen_);
    form->addRow(tr("Metre"), meter);
    target_ = new QSpinBox(briefBox);
    target_->setObjectName("planEditorTarget");
    target_->setAccessibleName(tr("Target duration in seconds, 0 for unspecified"));
    target_->setRange(0, 7200);
    form->addRow(tr("Target d&uration (s)"), target_);
    instruments_ = new QLineEdit(briefBox);
    instruments_->setObjectName("planEditorInstruments");
    instruments_->setAccessibleName(tr("Instruments, separated by commas"));
    form->addRow(tr("&Instruments"), instruments_);
    constraints_ = new QPlainTextEdit(briefBox);
    constraints_->setObjectName("planEditorConstraints");
    constraints_->setAccessibleName(tr("Constraints, one per line"));
    constraints_->setTabChangesFocus(true);
    form->addRow(tr("&Constraints"), constraints_);
    root->addWidget(briefBox);

    auto* secBox = new QGroupBox(tr("Sections"), this);
    auto* secLayout = new QVBoxLayout(secBox);
    sections_ = new QTableWidget(0, 2, secBox);
    sections_->setObjectName("planEditorSections");
    sections_->setAccessibleName(tr("Song sections with name and length in bars"));
    sections_->setHorizontalHeaderLabels({tr("Section"), tr("Bars")});
    sections_->horizontalHeader()->setStretchLastSection(true);
    sections_->setTabKeyNavigation(false);
    secLayout->addWidget(sections_);
    auto* secButtons = new QHBoxLayout();
    addSection_ = new QPushButton(tr("Add section"), secBox);
    addSection_->setObjectName("planEditorAddSection");
    addSection_->setAccessibleName(tr("Add a section after the selected one"));
    removeSection_ = new QPushButton(tr("Remove section"), secBox);
    removeSection_->setObjectName("planEditorRemoveSection");
    removeSection_->setAccessibleName(tr("Remove the selected section"));
    upSection_ = new QPushButton(tr("Move up"), secBox);
    upSection_->setObjectName("planEditorSectionUp");
    upSection_->setAccessibleName(tr("Move the selected section earlier"));
    downSection_ = new QPushButton(tr("Move down"), secBox);
    downSection_->setObjectName("planEditorSectionDown");
    downSection_->setAccessibleName(tr("Move the selected section later"));
    for (auto* b : {addSection_, removeSection_, upSection_, downSection_}) secButtons->addWidget(b);
    secButtons->addStretch(1);
    secLayout->addLayout(secButtons);
    root->addWidget(secBox);

    auto* kindBox = new QGroupBox(tr("Work to plan"), this);
    auto* kindLayout = new QHBoxLayout(kindBox);
    for (int i = 0; i < 8; ++i) {
        const QString kind = q(std::string(orch::taskKindName(kKinds[i])));
        kinds_[i] = new QCheckBox(kind + (orch::isSongKind(kKinds[i]) ? tr(" (whole song)") : tr(" (each section)")), kindBox);
        kinds_[i]->setAccessibleName(tr("Plan %1 work").arg(kind));
        kindLayout->addWidget(kinds_[i]);
    }
    kinds_[0]->setObjectName("planEditorKindForm");
    kinds_[1]->setObjectName("planEditorKindHarmony");
    kinds_[2]->setObjectName("planEditorKindMotif");
    kinds_[3]->setObjectName("planEditorKindReview");
    kinds_[4]->setObjectName("planEditorKindBass");
    kinds_[5]->setObjectName("planEditorKindRhythm");
    kinds_[6]->setObjectName("planEditorKindOrchestration");
    kinds_[7]->setObjectName("planEditorKindExpression");
    root->addWidget(kindBox);

    previewButton_ = new QPushButton(tr("Preview plan"), this);
    previewButton_->setObjectName("planEditorPreview");
    previewButton_->setAccessibleName(tr("Validate and preview the plan without saving"));
    root->addWidget(previewButton_);
    taskTree_ = new QTreeWidget(this);
    taskTree_->setObjectName("planEditorTaskTree");
    taskTree_->setAccessibleName(tr("Tasks the plan would create, by region"));
    taskTree_->setHeaderLabels({tr("Region or task"), tr("Role"), tr("Waits for")});
    root->addWidget(taskTree_, 1);
    previewText_ = new QPlainTextEdit(this);
    previewText_->setObjectName("planEditorPreviewText");
    previewText_->setAccessibleName(tr("Plan preview and problems"));
    previewText_->setReadOnly(true);
    previewText_->setTabChangesFocus(true);
    root->addWidget(previewText_, 1);

    auto* actions = new QFormLayout();
    reason_ = new QLineEdit(this);
    reason_->setObjectName("planEditorRejectReason");
    reason_->setAccessibleName(tr("Reason for rejecting the plan"));
    altName_ = new QLineEdit(this);
    altName_->setObjectName("planEditorAlternativeName");
    altName_->setAccessibleName(tr("Name of the alternative plan"));
    mode_ = new QComboBox(this);
    mode_->setObjectName("planEditorMode");
    mode_->setAccessibleName(tr("Session mode"));
    mode_->addItem(tr("Guided"), int(ws::SessionMode::Guided));
    mode_->addItem(tr("Collaborative"), int(ws::SessionMode::Collaborative));
    mode_->addItem(tr("Autonomous"), int(ws::SessionMode::Autonomous));
    branch_ = new QLineEdit("main", this);
    branch_->setObjectName("planEditorBranch");
    branch_->setAccessibleName(tr("Target branch of the session"));
    actions->addRow(tr("Reject &reason"), reason_);
    actions->addRow(tr("&Alternative name"), altName_);
    actions->addRow(tr("Sessi&on mode"), mode_);
    actions->addRow(tr("&Branch"), branch_);
    root->addLayout(actions);
    auto* buttons = new QHBoxLayout();
    saveButton_ = new QPushButton(tr("&Save plan"), this);
    saveButton_->setObjectName("planEditorSave");
    saveButton_->setAccessibleName(tr("Save the plan as a new revision"));
    rejectButton_ = new QPushButton(tr("Re&ject plan"), this);
    rejectButton_->setObjectName("planEditorReject");
    rejectButton_->setAccessibleName(tr("Reject the saved plan"));
    altButton_ = new QPushButton(tr("Create a&lternative"), this);
    altButton_->setObjectName("planEditorAlternative");
    altButton_->setAccessibleName(tr("Create an alternative plan from the saved plan"));
    startButton_ = new QPushButton(tr("Start session"), this);
    startButton_->setObjectName("planEditorStart");
    startButton_->setAccessibleName(tr("Start a session from the saved plan"));
    for (auto* b : {saveButton_, rejectButton_, altButton_, startButton_}) buttons->addWidget(b);
    buttons->addStretch(1);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("planEditorStatus");
    status_->setAccessibleDescription(tr("Plan editor status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(newButton_, &QPushButton::clicked, this, [this] { newPlan(); });
    connect(plans_, QOverload<int>::of(&QComboBox::activated), this, [this](int i) {
        const QString id = plans_->itemData(i).toString();
        if (!id.isEmpty()) openPlan(id);
    });
    connect(addSection_, &QPushButton::clicked, this, [this] { addSection(); });
    connect(removeSection_, &QPushButton::clicked, this, [this] { removeSection(); });
    connect(upSection_, &QPushButton::clicked, this, [this] { moveSection(-1); });
    connect(downSection_, &QPushButton::clicked, this, [this] { moveSection(1); });
    connect(previewButton_, &QPushButton::clicked, this, [this] { preview(); });
    connect(saveButton_, &QPushButton::clicked, this, [this] { save(); });
    connect(rejectButton_, &QPushButton::clicked, this, [this] { reject(reason_->text()); });
    connect(altButton_, &QPushButton::clicked, this, [this] { createAlternative(altName_->text()); });
    connect(startButton_, &QPushButton::clicked, this,
            [this] { start(static_cast<ws::SessionMode>(mode_->currentData().toInt()), branch_->text()); });
    for (auto* e : {name_, genre_, mood_, key_, instruments_}) connect(e, &QLineEdit::textEdited, this, [this] { markEdited(); });
    connect(sections_, &QTableWidget::itemChanged, this, [this] { markEdited(); });
    // MG-3985: every field, also one that is set by a program, keeps the line before approval up to date.
    for (auto* e : {name_, genre_, mood_, key_, instruments_}) connect(e, &QLineEdit::textChanged, this, [this] { changed(); });
    for (auto* e : {prompt_, constraints_}) connect(e, &QPlainTextEdit::textChanged, this, [this] { changed(); });
    for (auto* e : {tempo_, meterNum_, target_}) connect(e, &QSpinBox::valueChanged, this, [this] { changed(); });
    connect(meterDen_, &QComboBox::currentIndexChanged, this, [this] { changed(); });
    for (auto* e : kinds_) connect(e, &QCheckBox::toggled, this, [this] { changed(); });
    // MG-3988: these three can differ between brief and AI plan; what the person enters decides then.
    const auto edited = [this](const char* field) {
        if (!loading_) emit valueEdited(QString::fromLatin1(field));
    };
    connect(tempo_, &QSpinBox::valueChanged, this, [edited] { edited(orch::kDivergenceTempo); });
    connect(meterNum_, &QSpinBox::valueChanged, this, [edited] { edited(orch::kDivergenceMeter); });
    connect(meterDen_, &QComboBox::currentIndexChanged, this, [edited] { edited(orch::kDivergenceMeter); });
    connect(key_, &QLineEdit::textChanged, this, [edited] { edited(orch::kDivergenceKey); });

    exposeLabelTextTree(this);
    newPlan();
    refreshPlans();
}

orch::PlanDraft PlanEditorPanel::draft() const {
    orch::PlanDraft d;
    d.name = s(name_->text());
    d.brief.prompt = s(prompt_->toPlainText());
    d.brief.genre = s(genre_->text().trimmed());
    d.brief.mood = s(mood_->text().trimmed());
    d.brief.key = s(key_->text().trimmed());
    d.brief.tempoBpm = tempo_->value();
    d.brief.meterNumerator = meterNum_->value();
    d.brief.meterDenominator = meterDen_->currentData().toInt();
    d.brief.targetSeconds = target_->value();
    for (const auto& i : splitList(instruments_->text(), ',')) d.brief.instruments.push_back(s(i));
    for (const auto& c : splitList(constraints_->toPlainText(), '\n')) d.brief.constraints.push_back(s(c));
    for (int r = 0; r < sections_->rowCount(); ++r) {
        auto* l = sections_->item(r, 0);
        auto* b = sections_->item(r, 1);
        orch::PlanSection sec{l ? s(l->text().trimmed()) : std::string(), b ? b->text().toInt() : 0};
        const std::string planned = l ? s(l->data(kPlannedName).toString()) : std::string();
        if (planned != sec.label) sec.from = planned;  // MG-3986: renamed; an unedited row says nothing
        d.sections.push_back(std::move(sec));
    }
    for (int i = 0; i < 8; ++i)
        if (kinds_[i]->isChecked()) (orch::isSongKind(kKinds[i]) ? d.songKinds : d.sectionKinds).push_back(kKinds[i]);
    return d;
}

void PlanEditorPanel::setDraft(const orch::PlanDraft& d) {
    loading_ = true;
    name_->setText(q(d.name));
    prompt_->setPlainText(q(d.brief.prompt));
    genre_->setText(q(d.brief.genre));
    mood_->setText(q(d.brief.mood));
    key_->setText(q(d.brief.key));
    tempo_->setValue(d.brief.tempoBpm);
    meterNum_->setValue(d.brief.meterNumerator);
    const int den = meterDen_->findData(d.brief.meterDenominator);
    meterDen_->setCurrentIndex(den >= 0 ? den : 2);
    target_->setValue(d.brief.targetSeconds);
    QStringList inst;
    for (const auto& i : d.brief.instruments) inst << q(i);
    instruments_->setText(inst.join(", "));
    QStringList cons;
    for (const auto& c : d.brief.constraints) cons << q(c);
    constraints_->setPlainText(cons.join("\n"));
    sections_->setRowCount(0);
    std::set<std::string> renamed;  // names that other rows had before their rename
    for (const auto& sec : d.sections) renamed.insert(sec.from);
    for (const auto& sec : d.sections) {
        const int r = sections_->rowCount();
        sections_->insertRow(r);
        auto* label = new QTableWidgetItem(q(sec.label));
        // MG-3986: the name in the AI's plan goes along with the cell. A row that has the old name of a renamed section is a new
        // section, so it gets none: a later rename must not claim the other section's details.
        if (!sec.from.empty()) label->setData(kPlannedName, q(sec.from));
        else if (!renamed.count(sec.label)) label->setData(kPlannedName, q(sec.label));
        sections_->setItem(r, 0, label);
        sections_->setItem(r, 1, new QTableWidgetItem(QString::number(sec.bars)));
    }
    for (int i = 0; i < 8; ++i) {
        const auto& v = orch::isSongKind(kKinds[i]) ? d.songKinds : d.sectionKinds;
        kinds_[i]->setChecked(std::find(v.begin(), v.end(), kKinds[i]) != v.end());
    }
    loading_ = false;
    changed();
}

QString PlanEditorPanel::previewText() const { return previewText_->toPlainText(); }
QString PlanEditorPanel::statusText() const { return status_->text(); }

QStringList PlanEditorPanel::planLines() const {
    QStringList out;
    for (int i = 0; i < plans_->count(); ++i) out << plans_->itemText(i);
    return out;
}

void PlanEditorPanel::markEdited() {
    if (loading_) return;
    status_->setText(planId_.isEmpty() ? tr("New plan: not saved yet.") : tr("Edited: changes are not saved until you press Save."));
    changed();
}

void PlanEditorPanel::changed() {
    if (!loading_) emit contentChanged();
}

void PlanEditorPanel::showResult(const QString& text, bool ok) {
    status_->setText((ok ? tr("Done: ") : tr("Not done: ")) + text);
}

bool PlanEditorPanel::preview() {
    const auto p = orch::previewPlan(draft());
    previewText_->setPlainText(q(p.text));
    taskTree_->clear();
    for (const auto& r : p.ranges) {
        auto* item = new QTreeWidgetItem(taskTree_, {tr("%1: bars %2-%3").arg(q(r.label)).arg(r.fromBar).arg(r.toBar), QString(), QString()});
        item->setExpanded(true);
    }
    auto* song = new QTreeWidgetItem(taskTree_, {tr("Whole song"), QString(), QString()});
    song->setExpanded(true);
    for (const auto& t : p.graph.tasks()) {
        QTreeWidgetItem* parent = song;
        if (!t.region.song)
            for (int i = 0; i < taskTree_->topLevelItemCount(); ++i)
                if (static_cast<std::size_t>(i) < p.ranges.size() && p.ranges[static_cast<std::size_t>(i)].label == t.region.label)
                    parent = taskTree_->topLevelItem(i);
        QStringList waits;
        for (const auto& w : t.prerequisites) waits << q(w);
        new QTreeWidgetItem(parent, {q(t.key), q(t.role), waits.join(", ")});
    }
    status_->setText(p.valid ? tr("Preview: valid, %1 tasks. Nothing was saved.").arg(p.graph.tasks().size())
                             : tr("Preview: the plan has problems (listed in the preview). Nothing was saved."));
    return p.valid;
}

bool PlanEditorPanel::save() {
    auto r = editor_->save(s(planId_), draft(), s(head_), orch::TaskActor::user(),
                           unreadable_.isEmpty() ? s(aiPlan_) : std::string());  // MG-3985: the form isn't the AI plan's then
    if (!r.ok()) {
        showResult(q(r.error().message), false);
        return false;
    }
    planId_ = q(r.value().id);
    head_ = q(r.value().headHash);
    aiPlan_ = q(r.value().aiPlan);
    unreadable_.clear();
    stored_ = r.value().status;
    asFilled_ = draft();
    refreshPlans();
    changed();
    showResult(tr("saved revision %1 of \"%2\".").arg(r.value().revisions.size()).arg(q(r.value().name)), true);
    return true;
}

bool PlanEditorPanel::reject(const QString& reason) {
    if (planId_.isEmpty()) {
        showResult(tr("save the plan before rejecting it."), false);
        return false;
    }
    auto r = editor_->reject(s(planId_), s(head_), s(reason), orch::TaskActor::user());
    if (!r.ok()) {
        showResult(q(r.error().message), false);
        return false;
    }
    stored_ = r.value().status;
    refreshPlans();
    changed();
    showResult(tr("plan \"%1\" rejected.").arg(q(r.value().name)), true);
    return true;
}

bool PlanEditorPanel::createAlternative(const QString& name) {
    if (planId_.isEmpty()) {
        showResult(tr("save the plan before creating an alternative."), false);
        return false;
    }
    auto r = editor_->createAlternative(s(planId_), s(name.trimmed()), orch::TaskActor::user());
    if (!r.ok()) {
        showResult(q(r.error().message), false);
        return false;
    }
    openPlan(q(r.value().id));
    showResult(tr("alternative \"%1\" created; the source plan is unchanged.").arg(q(r.value().name)), true);
    return true;
}

void PlanEditorPanel::setBranch(const QString& name) {
    if (!name.isEmpty() && !branch_->isModified()) branch_->setText(name);
}

bool PlanEditorPanel::start(ws::SessionMode mode, const QString& branch) {
    if (planId_.isEmpty()) {
        showResult(tr("save the plan before starting a session."), false);
        return false;
    }
    if (!sessions_) {
        showResult(tr("no session service is available in this window."), false);
        return false;
    }
    orch::DurableSessionConfig cfg;
    cfg.mode = mode;
    cfg.branch = s(branch.trimmed());
    auto r = editor_->start(s(planId_), s(head_), cfg, *sessions_, orch::TaskActor::user());
    if (!r.ok()) {
        showResult(q(r.error().message), false);
        return false;
    }
    stored_ = r.value().record.status;
    refreshPlans();
    changed();
    showResult(tr("session %1 created with %2 queued tasks; no provider work was started.")
                   .arg(q(r.value().session.record.id.str()))
                   .arg(r.value().session.tasks.size()),
               true);
    return true;
}

bool PlanEditorPanel::openPlan(const QString& planId) {
    auto l = editor_->load(s(planId));
    if (!l.ok()) {
        showResult(q(l.error().message), false);
        return false;
    }
    planId_ = planId;
    head_ = q(l.value().record.headHash);
    aiPlan_ = q(l.value().record.aiPlan);
    unreadable_.clear();
    stored_ = l.value().record.status;
    setDraft(l.value().draft);
    asFilled_ = draft();
    changed();
    refreshPlans();
    status_->setText(tr("Opened \"%1\" (%2).").arg(q(l.value().record.name)).arg(q(std::string(orch::planStatusName(l.value().record.status)))));
    emit planOpened();
    return true;
}

void PlanEditorPanel::newPlan() {
    planId_.clear();
    head_.clear();
    aiPlan_.clear();
    unreadable_.clear();
    stored_ = orch::PlanStatus::Draft;
    setDraft(orch::defaultPlanDraft());
    previewText_->clear();
    taskTree_->clear();
    status_->setText(tr("New plan: not saved yet."));
}

void PlanEditorPanel::openDraft(const orch::PlanDraft& d, const QString& source) {
    newPlan();
    setDraft(d);
    status_->setText(tr("New plan pre-filled from %1: not saved yet. The source is unchanged.").arg(source));
}

// ---- MG-3985: the content's link to the AI plan in review ----

bool PlanEditorPanel::holdsUsable(const QString& aiPlan) const {
    return !aiPlan.isEmpty() && aiPlan_ == aiPlan && unreadable_.isEmpty() && stored_ == orch::PlanStatus::Draft;
}

void PlanEditorPanel::fillFromAiPlan(const QString& aiPlan, const orch::PlanDraft& d) {
    openDraft(d, tr("the AI plan"));
    aiPlan_ = aiPlan;
    asFilled_ = draft();
    changed();
}

// MG-3987: the form has no field for some values and writes others in its own way, so changes are measured against what it returns
// itself, never against `d`. The content of the form stays.
void PlanEditorPanel::rememberAiForm(const QString& aiPlan, const orch::PlanDraft& d) {
    if (aiFormOf_ == aiPlan) return;
    const orch::PlanDraft held = draft();
    setDraft(d);
    aiForm_ = draft();
    aiFormOf_ = aiPlan;
    setDraft(held);
}

QString PlanEditorPanel::unusedChanges(const orch::PlanDraft& now) const {
    const std::map<std::string, QString> names{{"brief.prompt", tr("Prompt")}, {"brief.genre", tr("Genre")}, {"brief.mood", tr("Mood")},
                                               {"brief.targetSeconds", tr("Target duration")}, {"brief.instruments", tr("Instruments")},
                                               {"brief.constraints", tr("Constraints")}};
    QStringList fields, boxes;
    for (const auto& key : composer::changedWithoutEffect(aiForm_, now))
        if (const auto name = names.find(key); name != names.end()) fields << name->second;
    for (const auto kind : kKinds) {
        const auto ticked = [kind](const orch::PlanDraft& d) {
            const auto& v = orch::isSongKind(kind) ? d.songKinds : d.sectionKinds;
            return std::find(v.begin(), v.end(), kind) != v.end();
        };
        if (ticked(aiForm_) != ticked(now)) boxes << q(std::string(orch::taskKindName(kind)));
    }
    if (!boxes.isEmpty()) fields << tr("Work to plan (%1)").arg(boxes.join(QStringLiteral(", ")));
    if (fields.isEmpty()) return {};
    return tr("These changes will not change this song: %1. To have them used, change the brief and ask for a new plan.")
        .arg(fields.join(QStringLiteral(", ")));
}

void PlanEditorPanel::openAiPlan(const QString& aiPlan, const orch::PlanDraft& d) {
    rememberAiForm(aiPlan, d);
    if (holdsUsable(aiPlan)) return;
    // The plan saved last for this AI plan. One that can't be used is shown or named; an older one is never taken instead.
    const orch::PlanRecord* last = nullptr;
    auto all = editor_->list();
    if (all.ok())
        for (const auto& r : all.value())
            if (r.aiPlan == s(aiPlan) && !r.revisions.empty() && (!last || r.revisions.back().at >= last->revisions.back().at)) last = &r;
    if (all.ok() && !last) return fillFromAiPlan(aiPlan, d);
    if (last && openPlan(q(last->id))) return;
    const QString why = !all.ok() ? q(all.error().message) : last->damage.empty() ? statusText() : q(last->damage);
    newPlan();
    aiPlan_ = aiPlan;
    unreadable_ = why;
    changed();
    showResult(tr("your saved plan of this AI plan can't be read (%1).").arg(why), false);
}

void PlanEditorPanel::openAiDraft(const QString& aiPlan, const orch::PlanDraft& d) {
    rememberAiForm(aiPlan, d);
    if (!holdsUsable(aiPlan)) fillFromAiPlan(aiPlan, d);
}

ReviewedPlan PlanEditorPanel::reviewFor(const QString& aiPlan) const {
    ReviewedPlan out;
    const QString name = name_->text();
    if (aiPlan.isEmpty() || aiPlan_ != aiPlan)
        out.refusal = tr("the Plan editor holds \"%1\", which was not made from the AI plan in review. Choose File > Compose with AI to "
                         "bring the AI's plan back.").arg(name);
    else if (!unreadable_.isEmpty())
        out.refusal = tr("your saved plan of this AI plan can't be read (%1). Choose Edit plan in the Plan card for the AI's own plan.").arg(unreadable_);
    else if (stored_ == orch::PlanStatus::Rejected)
        out.refusal = tr("you rejected \"%1\". Save it again to use it, or choose Edit plan in the Plan card for the AI's own plan.").arg(name);
    else if (stored_ != orch::PlanStatus::Draft)
        out.refusal = tr("\"%1\" already started a session. Choose Edit plan in the Plan card for the AI's own plan.").arg(name);
    if (!out.refusal.isEmpty()) {
        out.line = tr("Approve is not possible yet: %1").arg(out.refusal);
        return out;
    }
    out.draft = draft();
    if (aiFormOf_ == aiPlan) out.unused = unusedChanges(out.draft);
    const bool edited = !(out.draft == asFilled_);
    if (planId_.isEmpty())
        out.line = edited ? tr("Approve uses the AI's plan with your changes in the Plan editor. They are not saved.")
                          : tr("Approve uses the AI's plan as it came.");
    else
        out.line = (edited ? tr("Approve uses your saved plan \"%1\", made from this AI plan, with your later changes. They are not saved.")
                           : tr("Approve uses your saved plan \"%1\", made from this AI plan.")).arg(q(asFilled_.name));
    return out;
}

void PlanEditorPanel::refreshPlans() {
    plans_->clear();
    plans_->addItem(tr("(new unsaved plan)"), QString());
    auto l = editor_->list();
    if (!l.ok()) {  // MG-4169: an unreadable plan history is named, never shown as an empty or partial list
        showResult(q(l.error().message), false);
        return;
    }
    for (const auto& r : l.value()) {
        QString line = tr("%1 - %2, %3 revision(s)").arg(q(r.name)).arg(q(std::string(orch::planStatusName(r.status)))).arg(r.revisions.size());
        if (r.sourcePlan) line += tr(", alternative");
        plans_->addItem(line, q(r.id));
        if (q(r.id) == planId_) plans_->setCurrentIndex(plans_->count() - 1);
    }
}

void PlanEditorPanel::addSection() {
    int r = sections_->currentRow();
    r = r < 0 ? sections_->rowCount() : r + 1;
    std::vector<std::string> taken;
    for (const auto& sec : draft().sections) {
        taken.push_back(sec.label);
        taken.push_back(sec.from);  // MG-3986: not the old name of a renamed section either
    }
    sections_->insertRow(r);
    sections_->setItem(r, 0, new QTableWidgetItem(q(composer::allowedSectionName("section_" + std::to_string(sections_->rowCount()), taken))));
    sections_->setItem(r, 1, new QTableWidgetItem("4"));
    sections_->setCurrentCell(r, 0);
    markEdited();
}

void PlanEditorPanel::removeSection() {
    const int r = sections_->currentRow();
    if (r < 0) return;
    sections_->removeRow(r);
    markEdited();
}

void PlanEditorPanel::moveSection(int delta) {
    const int r = sections_->currentRow();
    const int to = r + delta;
    if (r < 0 || to < 0 || to >= sections_->rowCount()) return;
    for (int c = 0; c < 2; ++c) {
        auto* a = sections_->takeItem(r, c);
        auto* b = sections_->takeItem(to, c);
        sections_->setItem(r, c, b);
        sections_->setItem(to, c, a);
    }
    sections_->setCurrentCell(to, 0);
    markEdited();
}

}  // namespace mg::gui
