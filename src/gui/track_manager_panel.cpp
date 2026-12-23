// MG-438 track manager panel.
#include "track_manager_panel.h"

#include "accessible_naming.h"
#include "midigenesis/core/preview_sound.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
constexpr int kRoleCount = static_cast<int>(TrackRole::Other) + 1;
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

TrackManagerPanel::TrackManagerPanel(StudioDocument* doc, roll::TrackLayerModel* layers, QWidget* parent)
    : QWidget(parent), doc_(doc), layers_(layers) {
    setObjectName("trackManagerPanel");
    setAccessibleName(tr("Track manager"));
    auto* root = new QVBoxLayout(this);

    list_ = new QListWidget(this);
    list_->setObjectName("trackManagerList");
    list_->setAccessibleName(tr("Tracks in song order"));
    root->addWidget(list_, 1);

    auto* moves = new QHBoxLayout();
    up_ = new QPushButton(tr("Move &up"), this);
    up_->setObjectName("trackManagerUp");
    up_->setAccessibleName(tr("Move selected track up"));
    down_ = new QPushButton(tr("Move do&wn"), this);
    down_->setObjectName("trackManagerDown");
    down_->setAccessibleName(tr("Move selected track down"));
    remove_ = new QPushButton(tr("&Remove..."), this);
    remove_->setObjectName("trackManagerRemove");
    remove_->setAccessibleName(tr("Remove selected track (asks for confirmation)"));
    moves->addWidget(up_);
    moves->addWidget(down_);
    moves->addWidget(remove_);
    root->addLayout(moves);

    auto* form = new QFormLayout();
    root->addLayout(form);
    auto row = [&](QWidget* field, QPushButton* button) {
        auto* h = new QHBoxLayout();
        h->addWidget(field, 1);
        h->addWidget(button);
        return h;
    };
    name_ = new QLineEdit(this);
    name_->setObjectName("trackManagerName");
    name_->setAccessibleName(tr("New name for the selected track"));
    name_->setMaxLength(int(arrange::kMaxTrackNameBytes));
    rename_ = new QPushButton(tr("Re&name"), this);
    rename_->setObjectName("trackManagerRename");
    rename_->setAccessibleName(tr("Rename selected track"));
    form->addRow(tr("Name"), row(name_, rename_));

    program_ = new QSpinBox(this);
    program_->setObjectName("trackManagerProgram");
    program_->setAccessibleName(tr("General MIDI instrument number 1 to 128, or 0 for none in MIDI files"));
    program_->setRange(0, 128);
    program_->setSpecialValueText(tr("none in MIDI files"));  // MG-3552
    program_->setKeyboardTracking(false);
    setProgram_ = new QPushButton(tr("Set &instrument"), this);
    setProgram_->setObjectName("trackManagerSetProgram");
    setProgram_->setAccessibleName(tr("Set instrument of selected track"));
    form->addRow(tr("Instrument"), row(program_, setProgram_));

    group_ = new QLineEdit(this);
    group_->setObjectName("trackManagerGroup");
    group_->setAccessibleName(tr("Group label, empty to ungroup"));
    group_->setMaxLength(int(arrange::kMaxGroupBytes));
    setGroup_ = new QPushButton(tr("Set &group"), this);
    setGroup_->setObjectName("trackManagerSetGroup");
    setGroup_->setAccessibleName(tr("Set group of selected track"));
    form->addRow(tr("Group"), row(group_, setGroup_));

    color_ = new QLineEdit(this);
    color_->setObjectName("trackManagerColor");
    color_->setAccessibleName(tr("Custom colour as #RRGGBB"));
    setColor_ = new QPushButton(tr("Set &colour"), this);
    setColor_->setObjectName("trackManagerSetColor");
    setColor_->setAccessibleName(tr("Set custom colour of selected track"));
    resetColor_ = new QPushButton(tr("&Palette colour"), this);
    resetColor_->setObjectName("trackManagerResetColor");
    resetColor_->setAccessibleName(tr("Use the palette colour for selected track"));
    auto* colourRow = row(color_, setColor_);
    colourRow->addWidget(resetColor_);
    form->addRow(tr("Colour (view only)"), colourRow);

    addName_ = new QLineEdit(this);
    addName_->setObjectName("trackManagerAddName");
    addName_->setAccessibleName(tr("Name of the track to add"));
    addName_->setMaxLength(int(arrange::kMaxTrackNameBytes));
    addRole_ = new QComboBox(this);
    addRole_->setObjectName("trackManagerAddRole");
    addRole_->setAccessibleName(tr("Role of the track to add"));
    for (int r = 0; r < kRoleCount; ++r) addRole_->addItem(q(roleName(static_cast<TrackRole>(r))), r);
    addRole_->setCurrentIndex(kRoleCount - 1);
    add_ = new QPushButton(tr("&Add track"), this);
    add_->setObjectName("trackManagerAdd");
    add_->setAccessibleName(tr("Add a new track at the end"));
    auto* addRow = new QHBoxLayout();
    addRow->addWidget(addName_, 1);
    addRow->addWidget(addRole_);
    addRow->addWidget(add_);
    form->addRow(tr("New track"), addRow);

    status_ = new QLabel(this);
    status_->setObjectName("trackManagerStatus");
    status_->setAccessibleDescription(tr("Track manager status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(list_, &QListWidget::currentRowChanged, this, [this](int r) {
        const auto& tracks = doc_->comp().tracks;
        if (r < 0 || r >= int(tracks.size())) return;
        keep_ = tracks[std::size_t(r)].id;
        name_->setText(q(tracks[std::size_t(r)].name));
        group_->setText(q(tracks[std::size_t(r)].group));
        const QSignalBlocker b(program_);
        program_->setValue(tracks[std::size_t(r)].program + 1);
    });
    connect(rename_, &QPushButton::clicked, this, [this] { rename(); });
    connect(up_, &QPushButton::clicked, this, [this] { moveBy(-1); });
    connect(down_, &QPushButton::clicked, this, [this] { moveBy(+1); });
    connect(add_, &QPushButton::clicked, this, [this] { add(); });
    connect(remove_, &QPushButton::clicked, this, [this] { remove(); });
    connect(setProgram_, &QPushButton::clicked, this, [this] { setProgram(); });
    connect(setGroup_, &QPushButton::clicked, this, [this] { setGroup(); });
    connect(setColor_, &QPushButton::clicked, this, [this] { setColor(false); });
    connect(resetColor_, &QPushButton::clicked, this, [this] { setColor(true); });
    connect(doc_, &StudioDocument::changed, this, &TrackManagerPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

StableId TrackManagerPanel::selectedTrack() const {
    const int r = list_->currentRow();
    const auto& tracks = doc_->comp().tracks;
    return r >= 0 && r < int(tracks.size()) ? tracks[std::size_t(r)].id : 0;
}

QString TrackManagerPanel::statusText() const { return status_->text(); }

void TrackManagerPanel::refresh() {
    if (layers_ && layers_->reconcile(doc_->comp()).ok()) emit layersChanged();
    const auto& tracks = doc_->comp().tracks;
    const QSignalBlocker b(list_);
    list_->clear();
    const PrivateMarks marks = doc_->presentPrivateMarks();
    int select = -1;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const Track& t = tracks[i];
        QString text = tr("%1 (track %2), %3, instrument %4").arg(q(t.name)).arg(t.id).arg(q(roleName(t.role))).arg(t.program + 1);
        if (hasOnlyPreviewSound(doc_->comp(), t)) text += tr(" only for listening here");
        if (!t.group.empty()) text += tr(", group %1").arg(q(t.group));
        if (t.locked) text += tr(", locked");
        if (const auto word = privateTrackWord(marks, t.id); !word.empty()) text += QStringLiteral(", ") + q(word);  // MG-4341
        list_->addItem(text);
        if (t.id == keep_) select = int(i);
    }
    if (select < 0 && !tracks.empty()) select = 0;
    list_->setCurrentRow(select);
    if (select >= 0) {
        const Track& t = tracks[std::size_t(select)];
        keep_ = t.id;
        name_->setText(q(t.name));
        group_->setText(q(t.group));
        const QSignalBlocker bp(program_);
        program_->setValue(t.program + 1);
    }
    const bool any = select >= 0;
    for (QWidget* w : std::initializer_list<QWidget*>{rename_, up_, down_, remove_, setProgram_, setGroup_}) w->setEnabled(any);
    setColor_->setEnabled(any && layers_);
    resetColor_->setEnabled(any && layers_);
}

bool TrackManagerPanel::applySong(const QString& label, const std::function<Status(Composition&)>& op) {
    // Workspace seam (MG-327): one StudioDocument undo step; the bridge commits the same call as one revision.
    QString err;
    const bool ok = doc_->apply(label, op, &err);
    status_->setText(ok ? tr("%1 (one undo step).").arg(label) : tr("Not changed: %1").arg(err));
    return ok;
}

void TrackManagerPanel::rename() {
    const StableId id = selectedTrack();
    if (!id) return;
    const std::string n = name_->text().toStdString();
    applySong(tr("Rename track to '%1'").arg(name_->text().trimmed()), [&](Composition& c) { return arrange::renameTrack(c, id, n); });
}

void TrackManagerPanel::moveBy(int delta) {
    const StableId id = selectedTrack();
    const int r = list_->currentRow();
    if (!id || (delta < 0 && r == 0)) {
        status_->setText(tr("Not changed: the track is already first."));
        return;
    }
    const std::size_t to = std::size_t(r + delta);
    applySong(delta < 0 ? tr("Move track up") : tr("Move track down"), [&](Composition& c) { return arrange::moveTrack(c, id, to); });
}

void TrackManagerPanel::add() {
    arrange::NewTrack nt;
    nt.name = addName_->text().toStdString();
    nt.role = static_cast<TrackRole>(addRole_->currentData().toInt());
    std::string notice;
    StableId added = 0;
    const bool ok = applySong(tr("Add track '%1'").arg(addName_->text().trimmed()), [&](Composition& c) -> Status {
        auto a = arrange::addTrack(c, nt);
        if (!a) return a.error();
        notice = a->notice;
        added = a->id;
        return okStatus();
    });
    if (ok) {
        keep_ = added;
        refresh();
        addName_->clear();
        if (!notice.empty()) status_->setText(status_->text() + " " + q(notice) + ".");
    }
}

bool TrackManagerPanel::confirmRemoval(const QString& text) {
    if (confirmer_) return confirmer_(text);
    QMessageBox box(QMessageBox::Warning, tr("Remove track"), text, QMessageBox::NoButton, this);
    auto* yes = box.addButton(tr("Remove track"), QMessageBox::DestructiveRole);
    auto* no = box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(no);  // safe default; Escape cancels
    box.setEscapeButton(no);
    box.exec();
    return box.clickedButton() == yes;
}

void TrackManagerPanel::remove() {
    const StableId id = selectedTrack();
    if (!id) return;
    auto conf = arrange::prepareRemoval(doc_->comp(), id);
    if (!conf) {
        status_->setText(tr("Not removed: %1").arg(q(conf.error().message)));
        return;
    }
    if (!confirmRemoval(q(conf->text()))) {
        status_->setText(tr("Track not removed (cancelled)."));
        return;
    }
    const arrange::RemovalConfirmation c = conf.value();
    applySong(tr("Remove track '%1'").arg(q(c.name)), [&](Composition& s) { return arrange::removeTrack(s, c); });
}

void TrackManagerPanel::setProgram() {
    const StableId id = selectedTrack();
    if (!id) return;
    const int program = program_->value() - 1;
    if (program < 0) {
        applySong(tr("Leave the instrument out of MIDI files"), [&](Composition& c) { return arrange::leaveInstrumentOut(c, id); });
        return;
    }
    applySong(tr("Set instrument to %1").arg(program + 1), [&](Composition& c) { return arrange::setTrackInstrument(c, id, program); });
}

void TrackManagerPanel::setGroup() {
    const StableId id = selectedTrack();
    if (!id) return;
    const std::string g = group_->text().toStdString();
    applySong(g.empty() ? tr("Remove track from its group") : tr("Set group '%1'").arg(group_->text().trimmed()),
              [&](Composition& c) { return arrange::setTrackGroup(c, {id}, g); });
}

void TrackManagerPanel::setColor(bool reset) {
    const StableId id = selectedTrack();
    if (!id || !layers_) return;
    std::optional<std::string> colour;
    if (!reset) colour = color_->text().trimmed().toStdString();
    const auto st = arrange::setTrackColor(*layers_, roll::TrackPalette::builtin(), theme_, id, colour);
    if (!st) {
        status_->setText(st.error().code == "pianoroll.color_low_contrast" ? tr("Colour not changed, too little contrast: %1").arg(q(st.error().message)) : tr("Colour not changed: %1").arg(q(st.error().message)));
        return;
    }
    status_->setText(reset ? tr("Palette colour restored (view preference, not part of the song).")
                           : tr("Colour set (view preference, not part of the song)."));
    emit layersChanged();
}

}  // namespace mg::gui
