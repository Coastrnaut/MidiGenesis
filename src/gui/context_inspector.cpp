// Studio 2.0 context inspector panel (MG-398). See context_inspector.h.
#include "context_inspector.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/shell/song_content.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/workspace/album_record.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::gui {

namespace {
QPushButton* inspectorButton(QWidget* parent, const QString& text, const char* name, const QString& spoken) {
    auto* b = new QPushButton(text, parent);
    b->setObjectName(QString::fromLatin1(name));
    b->setAccessibleName(spoken);
    return b;
}
}  // namespace

ContextInspectorPanel::ContextInspectorPanel(StudioDocument* doc, mg::tl::SharedSelection* selection, QWidget* parent)
    : QWidget(parent), doc_(doc), selection_(selection) {
    setObjectName(QStringLiteral("contextInspector"));
    setAccessibleName(tr("Inspector"));
    auto* root = new QVBoxLayout(this);
    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("inspectorTitle"));
    title_->setTextFormat(Qt::PlainText);
    QFont f = title_->font();
    f.setBold(true);
    title_->setFont(f);
    root->addWidget(title_);
    table_ = new QTableWidget(0, 2, this);
    table_->setObjectName(QStringLiteral("inspectorProperties"));
    table_->setAccessibleName(tr("Selected material properties"));
    table_->setHorizontalHeaderLabels({tr("Property"), tr("Value")});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setTabKeyNavigation(false);
    root->addWidget(table_, 1);
    locks_ = new QLabel(this);
    locks_->setObjectName(QStringLiteral("inspectorLocks"));
    locks_->setAccessibleDescription(tr("Lock state"));
    locks_->setTextFormat(Qt::PlainText);
    locks_->setWordWrap(true);
    root->addWidget(locks_);

    auto* form = new QFormLayout();
    velocity_ = new QSpinBox(this);
    velocity_->setObjectName(QStringLiteral("inspectorVelocity"));
    velocity_->setAccessibleName(tr("Velocity for the selected notes"));
    velocity_->setRange(1, 127);
    velocity_->setValue(90);
    applyVelocity_ = inspectorButton(this, tr("Set"), "inspectorVelocityApply", tr("Set the velocity of the selected notes"));
    auto* vRow = new QHBoxLayout();
    vRow->addWidget(velocity_);
    vRow->addWidget(applyVelocity_);
    form->addRow(tr("Velocity"), vRow);
    transpose_ = new QSpinBox(this);
    transpose_->setObjectName(QStringLiteral("inspectorTranspose"));
    transpose_->setAccessibleName(tr("Semitones to transpose the selected notes"));
    transpose_->setRange(-mg::shell::kInspectorMaxTranspose, mg::shell::kInspectorMaxTranspose);
    transpose_->setValue(1);
    applyTranspose_ = inspectorButton(this, tr("Transpose"), "inspectorTransposeApply", tr("Transpose the selected notes"));
    auto* tRow = new QHBoxLayout();
    tRow->addWidget(transpose_);
    tRow->addWidget(applyTranspose_);
    form->addRow(tr("Semitones"), tRow);
    lockNotes_ = inspectorButton(this, tr("Lock notes"), "inspectorLockNotes", tr("Lock the selected notes"));
    unlockNotes_ = inspectorButton(this, tr("Unlock notes"), "inspectorUnlockNotes", tr("Unlock the selected notes"));
    auto* lRow = new QHBoxLayout();
    lRow->addWidget(lockNotes_);
    lRow->addWidget(unlockNotes_);
    form->addRow(tr("Note locks"), lRow);
    name_ = new QLineEdit(this);
    name_->setObjectName(QStringLiteral("inspectorTrackName"));
    name_->setAccessibleName(tr("Name of the active track"));
    applyName_ = inspectorButton(this, tr("Rename"), "inspectorRenameApply", tr("Rename the active track"));
    auto* nRow = new QHBoxLayout();
    nRow->addWidget(name_);
    nRow->addWidget(applyName_);
    form->addRow(tr("Track name"), nRow);
    program_ = new QSpinBox(this);
    program_->setObjectName(QStringLiteral("inspectorInstrument"));
    program_->setAccessibleName(tr("General MIDI instrument of the active track"));
    program_->setRange(0, 127);
    applyProgram_ = inspectorButton(this, tr("Set instrument"), "inspectorInstrumentApply", tr("Set the instrument of the active track"));
    auto* pRow = new QHBoxLayout();
    pRow->addWidget(program_);
    pRow->addWidget(applyProgram_);
    form->addRow(tr("Instrument"), pRow);
    lockTrack_ = inspectorButton(this, tr("Lock track"), "inspectorLockTrack", tr("Lock the active track"));
    unlockTrack_ = inspectorButton(this, tr("Unlock track"), "inspectorUnlockTrack", tr("Unlock the active track"));
    // MG-1076 FR-006: reachable by Tab from the track selection; the accessible name is the visible text and the longer
    // phrase moves to the description.
    for (QPushButton* b : {lockTrack_, unlockTrack_}) {
        b->setFocusPolicy(Qt::StrongFocus);
        b->setAccessibleDescription(b->accessibleName());
        b->setAccessibleName(b->text());
    }
    auto* ltRow = new QHBoxLayout();
    ltRow->addWidget(lockTrack_);
    ltRow->addWidget(unlockTrack_);
    form->addRow(tr("Track lock"), ltRow);
    root->addLayout(form);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("inspectorStatus"));
    status_->setAccessibleDescription(tr("Inspector status"));
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    root->addWidget(status_);
    // MG-3782: declared key next to the key the notes sound in, per song and section (read-only).
    keyCheck_ = new QLabel(this);
    keyCheck_->setObjectName(QStringLiteral("inspectorKeyCheck"));
    keyCheck_->setAccessibleDescription(tr("Declared and estimated key"));
    keyCheck_->setTextFormat(Qt::PlainText);
    keyCheck_->setWordWrap(true);
    root->addWidget(keyCheck_);

    using K = mg::shell::InspectorEditKind;
    connect(applyVelocity_, &QPushButton::clicked, this, [this] { noteEdit(K::SetVelocity, velocity_->value()); });
    connect(applyTranspose_, &QPushButton::clicked, this, [this] { noteEdit(K::Transpose, transpose_->value()); });
    connect(lockNotes_, &QPushButton::clicked, this, [this] { noteEdit(K::LockNotes, 0); });
    connect(unlockNotes_, &QPushButton::clicked, this, [this] { noteEdit(K::UnlockNotes, 0); });
    connect(applyName_, &QPushButton::clicked, this, [this] { trackEdit(K::RenameTrack, 0, name_->text()); });
    connect(name_, &QLineEdit::returnPressed, this, [this] { trackEdit(K::RenameTrack, 0, name_->text()); });
    connect(applyProgram_, &QPushButton::clicked, this, [this] { trackEdit(K::SetInstrument, program_->value()); });
    connect(lockTrack_, &QPushButton::clicked, this, [this] { trackEdit(K::LockTrack, 0); });
    connect(unlockTrack_, &QPushButton::clicked, this, [this] { trackEdit(K::UnlockTrack, 0); });

    if (selection_) token_ = selection_->subscribe([this](const mg::tl::SharedSelection&) { refresh(); });
    connect(doc_, &StudioDocument::changed, this, &ContextInspectorPanel::songChanged);
    songChanged();
}

ContextInspectorPanel::~ContextInspectorPanel() { detachSelection(); }

void ContextInspectorPanel::detachSelection() {
    if (selection_) selection_->unsubscribe(token_);
    selection_ = nullptr;
}

mg::shell::InspectorSelection ContextInspectorPanel::currentSelection() const {
    mg::shell::InspectorSelection s;
    if (!selection_) return s;
    s.tracks = selection_->tracks();
    s.activeTrack = selection_->activeTrack();
    s.range = selection_->range();
    s.notes = selection_->notes();
    s.barsFirst = selection_->newest() == mg::tl::SelectionPart::Range;  // MG-4079
    return s;
}

// MG-3038: which album track the open branch is. Read when the song changes or the inspector is shown, not on every selection.
void ContextInspectorPanel::readAlbum() {
    albumRows_.clear();
    auto* service = doc_->workspaceService();
    auto* bridge = doc_->bridge();
    if (!service || !bridge) return;
    const auto album = ws::albumRecord(*service);
    if (!album.ok() || !album.value()) return;
    if (const auto* t = album.value()->trackOf(bridge->head().branch.id.str())) {
        albumRows_.push_back({"album", tr("Album").toStdString(), album.value()->title + " (" + album.value()->albumId + ")", false});
        albumRows_.push_back({"album_track", tr("Album track").toStdString(), std::to_string(t->position) + ". " + t->title, false});
    }
}

void ContextInspectorPanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    songChanged();
}

void ContextInspectorPanel::songChanged() {
    readAlbum();
    refresh();
}

void ContextInspectorPanel::refresh() {
    inspection_ = mg::shell::inspect(doc_->comp(), currentSelection());
    inspection_.rows.insert(inspection_.rows.end(), albumRows_.begin(), albumRows_.end());
    QStringList keyLines;
    for (const auto& r : mg::shell::keyRows(doc_->comp())) keyLines << QString::fromStdString(mg::shell::keyRowText(r));
    keyCheck_->setText(keyLines.join(QLatin1Char('\n')));
    title_->setText(QString::fromStdString(inspection_.title));
    title_->setAccessibleDescription(tr("What the inspector shows"));
    table_->setRowCount(static_cast<int>(inspection_.rows.size()));
    for (int i = 0; i < static_cast<int>(inspection_.rows.size()); ++i) {
        const auto& r = inspection_.rows[static_cast<std::size_t>(i)];
        auto* label = new QTableWidgetItem(QString::fromStdString(r.label));
        QString value = QString::fromStdString(r.value);
        if (r.locked) value += tr(" (locked)");
        auto* v = new QTableWidgetItem(value);
        v->setData(Qt::AccessibleTextRole, QString::fromStdString(r.label) + QStringLiteral(": ") + value);
        table_->setItem(i, 0, label);
        table_->setItem(i, 1, v);
    }
    QStringList lines;
    for (const auto& l : inspection_.lockLines) lines << QString::fromStdString(l);
    if (!inspection_.rangeLine.empty()) lines << QString::fromStdString(inspection_.rangeLine);
    locks_->setText(lines.isEmpty() ? tr("Nothing locked") : lines.join(QLatin1Char('\n')));
    const bool readOnly = doc_->workspaceReadOnly();
    const QString roReason = tr("The song is open read-only in this window");
    for (QWidget* w : std::initializer_list<QWidget*>{velocity_, applyVelocity_, transpose_, applyTranspose_})
        w->setEnabled(!readOnly && inspection_.canEditNotes);
    const bool anyNotes = !inspection_.notes.empty();
    for (QWidget* w : std::initializer_list<QWidget*>{lockNotes_, unlockNotes_}) w->setEnabled(!readOnly && anyNotes);
    const bool track = inspection_.canEditTrack;
    for (QWidget* w : std::initializer_list<QWidget*>{name_, applyName_, program_, applyProgram_})
        w->setEnabled(!readOnly && track && !inspection_.trackLocked);
    lockTrack_->setEnabled(!readOnly && track && !inspection_.trackLocked);
    unlockTrack_->setEnabled(!readOnly && track && inspection_.trackLocked);
    if (track) {
        for (const Track& t : doc_->comp().tracks) {
            if (t.id != inspection_.trackId) continue;
            if (!name_->hasFocus()) name_->setText(QString::fromStdString(t.name));  // MG-4519: also while notes or bars are shown
            if (!program_->hasFocus()) program_->setValue(t.program);
        }
    }
    QString why;
    if (readOnly) why = roReason;
    else if (!inspection_.canEditNotes && anyNotes) why = QString::fromStdString(inspection_.notesReason);
    for (QWidget* w : std::initializer_list<QWidget*>{applyVelocity_, applyTranspose_}) w->setToolTip(why);
}

bool ContextInspectorPanel::applyEdit(const mg::shell::InspectorEdit& edit, QString* error) {
    QString err;
    const bool ok = doc_->apply(QString::fromStdString(mg::shell::inspectorEditLabel(edit)),
                                [edit](Composition& c) { return mg::shell::applyInspectorEdit(c, edit); }, &err);
    status_->setText(ok ? tr("%1: done").arg(QString::fromStdString(mg::shell::inspectorEditLabel(edit)))
                        : tr("Not changed: %1").arg(err));
    if (error) *error = err;
    refresh();
    return ok;
}

void ContextInspectorPanel::noteEdit(mg::shell::InspectorEditKind kind, int value) {
    mg::shell::InspectorEdit e;
    e.kind = kind;
    e.notes = inspection_.notes;
    e.value = value;
    (void)applyEdit(e);
}

void ContextInspectorPanel::trackEdit(mg::shell::InspectorEditKind kind, int value, const QString& text) {
    mg::shell::InspectorEdit e;
    e.kind = kind;
    e.track = inspection_.trackId;
    e.value = value;
    e.text = text.toStdString();
    (void)applyEdit(e);
}

}  // namespace mg::gui
