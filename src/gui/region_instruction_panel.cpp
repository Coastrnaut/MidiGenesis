// MG-453 region instruction panel.
#include "region_instruction_panel.h"

#include <algorithm>

#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/role.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
std::string s(const QString& t) { return t.toStdString(); }
}  // namespace

RegionInstructionPanel::RegionInstructionPanel(ws::WorkspaceService& song, QString branch, QWidget* parent)
    : QWidget(parent), song_(&song), branch_(std::move(branch)) {
    setObjectName("regionInstructionPanel");
    setAccessibleName(tr("Region instruction"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("regionInstructionText");
    text_->setAccessibleName(tr("Instruction for the region"));
    text_->setTabChangesFocus(true);
    form->addRow(tr("&Instruction"), text_);
    auto* bars = new QHBoxLayout();
    fromBar_ = new QSpinBox(this);
    fromBar_->setObjectName("regionInstructionFromBar");
    fromBar_->setAccessibleName(tr("First bar of the region"));
    fromBar_->setRange(1, orch::kMaxInstructionBar);
    toBar_ = new QSpinBox(this);
    toBar_->setObjectName("regionInstructionToBar");
    toBar_->setAccessibleName(tr("Last bar of the region, inclusive"));
    toBar_->setRange(1, orch::kMaxInstructionBar);
    bars->addWidget(fromBar_);
    bars->addWidget(new QLabel(tr("to"), this));
    bars->addWidget(toBar_);
    form->addRow(tr("&Bars"), bars);
    tracks_ = new QListWidget(this);
    tracks_->setObjectName("regionInstructionTracks");
    tracks_->setAccessibleName(tr("Tracks of the region; none ticked means every track"));
    form->addRow(tr("Tr&acks"), tracks_);
    auto* notes = new QHBoxLayout();
    chosenLabel_ = new QLabel(this);
    chosenLabel_->setObjectName("regionInstructionChosen");
    chosenLabel_->setAccessibleDescription(tr("Chosen notes"));
    clearNotes_ = new QPushButton(tr("Clear chosen notes"), this);
    clearNotes_->setObjectName("regionInstructionClearNotes");
    clearNotes_->setAccessibleName(tr("Clear the chosen notes"));
    notes->addWidget(chosenLabel_, 1);
    notes->addWidget(clearNotes_);
    form->addRow(tr("Notes"), notes);
    constraints_ = new QPlainTextEdit(this);
    constraints_->setObjectName("regionInstructionConstraints");
    constraints_->setAccessibleName(tr("Constraints, one per line"));
    constraints_->setTabChangesFocus(true);
    form->addRow(tr("&Constraints"), constraints_);
    role_ = new QComboBox(this);
    role_->setObjectName("regionInstructionRole");
    role_->setAccessibleName(tr("Role that should work on the region"));
    for (const auto& p : orch::builtinRoleProfiles()) role_->addItem(q(p.title), q(p.id));
    role_->setCurrentIndex(std::max(0, role_->findData(QString(orch::kDefaultInstructionRole))));
    form->addRow(tr("&Role"), role_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    showScope_ = new QPushButton(tr("Show &scope"), this);
    showScope_->setObjectName("regionInstructionShowScope");
    showScope_->setAccessibleName(tr("Show exactly what this instruction includes and leaves out"));
    save_ = new QPushButton(tr("Save instr&uction"), this);
    save_->setObjectName("regionInstructionSave");
    save_->setAccessibleName(tr("Save the instruction in the song workspace"));
    buttons->addWidget(showScope_);
    buttons->addWidget(save_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    scope_ = new QPlainTextEdit(this);
    scope_->setObjectName("regionInstructionScope");
    scope_->setAccessibleName(tr("Payload scope of the instruction"));
    scope_->setReadOnly(true);
    scope_->setTabChangesFocus(true);
    root->addWidget(scope_, 1);
    saved_ = new QListWidget(this);
    saved_->setObjectName("regionInstructionSaved");
    saved_->setAccessibleName(tr("Saved region instructions"));
    root->addWidget(saved_);
    status_ = new QLabel(this);
    status_->setObjectName("regionInstructionStatus");
    status_->setAccessibleDescription(tr("Region instruction status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(showScope_, &QPushButton::clicked, this, [this] { showScope(); });
    connect(save_, &QPushButton::clicked, this, [this] { save(); });
    connect(clearNotes_, &QPushButton::clicked, this, [this] { setChosenNotes({}); });
    exposeLabelTextTree(this);
    reloadSong();
    setChosenNotes({});
    refreshSaved();
}

void RegionInstructionPanel::reloadSong() {
    tracks_->clear();
    auto snap = song_->snapshot(s(branch_));
    if (!snap.ok()) {
        status_->setText(tr("The song could not be read: %1").arg(q(snap.error().message)));
        return;
    }
    for (const auto& t : snap.value().envelope.score.tracks) {
        auto* item = new QListWidgetItem(q(t.name), tracks_);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
}

void RegionInstructionPanel::setChosenNotes(const std::vector<StableId>& ids) {
    chosen_ = ids;
    chosenLabel_->setText(ids.empty() ? tr("No notes chosen: every note in the bars and tracks may change")
                                      : tr("%1 chosen note(s): only these may be changed or removed").arg(ids.size()));
}

void RegionInstructionPanel::setBars(int fromBar, int toBar) {
    fromBar_->setValue(fromBar);
    toBar_->setValue(toBar);
}

void RegionInstructionPanel::setTracks(const QStringList& names) {
    for (int i = 0; i < tracks_->count(); ++i)
        tracks_->item(i)->setCheckState(names.contains(tracks_->item(i)->text()) ? Qt::Checked : Qt::Unchecked);
}

orch::RegionInstruction RegionInstructionPanel::instruction() const {
    orch::RegionInstruction in;
    in.text = s(text_->toPlainText().trimmed());
    in.fromBar = fromBar_->value();
    in.toBar = toBar_->value();
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->checkState() == Qt::Checked) in.tracks.push_back(s(tracks_->item(i)->text()));
    in.notes = chosen_;
    for (const auto& line : constraints_->toPlainText().split('\n')) {
        const QString t = line.trimmed();
        if (!t.isEmpty()) in.constraints.push_back(s(t));
    }
    in.role = s(role_->currentData().toString());
    return in;
}

bool RegionInstructionPanel::showScope() {
    auto snap = song_->snapshot(s(branch_));
    if (!snap.ok()) {
        status_->setText(tr("Not shown: %1").arg(q(snap.error().message)));
        return false;
    }
    const auto in = instruction();
    auto p = orch::instructionPayload(snap.value().envelope.score, in, snap.value().revision.id.str());
    if (!p.ok()) {
        const auto sc = orch::resolveInstruction(snap.value().envelope.score, in);
        QString t = tr("This instruction has problems and cannot be used yet:\n");
        for (const auto& d : sc.diagnostics) t += tr("Problem (%1): %2\n").arg(q(d.field), q(d.message));
        scope_->setPlainText(t);
        status_->setText(tr("Scope: %1 problem(s). Nothing was saved or sent.").arg(sc.diagnostics.size()));
        return false;
    }
    scope_->setPlainText(q(p.value().scopeText));
    status_->setText(tr("Scope shown. Nothing was saved or sent."));
    return true;
}

bool RegionInstructionPanel::save() {
    auto r = orch::saveRegionInstruction(*song_, ws::processIdGenerator(), s(branch_), instruction(), orch::TaskActor::user(),
                                         ws::UtcTime{QDateTime::currentMSecsSinceEpoch()});
    if (!r.ok()) {
        status_->setText(tr("Not saved: %1").arg(q(r.error().message)));
        return false;
    }
    refreshSaved();
    status_->setText(tr("Saved: %1").arg(q(r.value().summary)));
    return true;
}

QString RegionInstructionPanel::scopeText() const { return scope_->toPlainText(); }
QString RegionInstructionPanel::statusText() const { return status_->text(); }

QStringList RegionInstructionPanel::savedLines() const {
    QStringList out;
    for (int i = 0; i < saved_->count(); ++i) out << saved_->item(i)->text();
    return out;
}

void RegionInstructionPanel::refreshSaved() {
    saved_->clear();
    auto l = orch::listRegionInstructions(*song_);
    if (!l.ok()) {
        saved_->addItem(tr("Saved instructions could not be read: %1").arg(q(l.error().message)));
        return;
    }
    auto head = song_->snapshot(s(branch_));
    for (const auto& i : l.value()) {
        QString line = tr("%1 (song version %2)").arg(q(i.summary), q(i.revision.str()));
        if (head.ok() && head.value().revision.id != i.revision)
            line += tr(" - written for an older song version; Show scope resolves it against the current song");
        saved_->addItem(line);
    }
}

}  // namespace mg::gui
