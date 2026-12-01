// MG-439 harmony lane panel.
#include "harmony_lane_panel.h"

#include "accessible_naming.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace mg::gui {

using arrange::HarmonyEditKind;

namespace {
constexpr int kRoleKind = Qt::UserRole;      // 0 = chord, 1 = key
constexpr int kRoleValue = Qt::UserRole + 1;  // chord index or key bar
const char* kPitch[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char* kScales[] = {"major", "minor", "dorian", "phrygian", "lydian", "mixolydian", "locrian", "harmonic_minor", "melodic_minor"};
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

HarmonyLanePanel::HarmonyLanePanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("harmonyLanePanel");
    setAccessibleName(tr("Harmony lane"));
    auto* root = new QVBoxLayout(this);
    list_ = new QListWidget(this);
    list_->setObjectName("harmonyLaneList");
    list_->setAccessibleName(tr("Chords and key changes by bar and beat"));
    root->addWidget(list_, 1);

    auto* form = new QFormLayout();
    root->addLayout(form);
    kind_ = new QComboBox(this);
    kind_->setObjectName("harmonyEditKind");
    kind_->setAccessibleName(tr("Harmony change to make"));
    kind_->addItem(tr("Change chord symbol"), int(HarmonyEditKind::SetSymbol));
    kind_->addItem(tr("Move or resize chord"), int(HarmonyEditKind::SetSpan));
    kind_->addItem(tr("Add chord"), int(HarmonyEditKind::AddChord));
    kind_->addItem(tr("Delete chord"), int(HarmonyEditKind::DeleteChord));
    kind_->addItem(tr("Lock or unlock chord"), int(HarmonyEditKind::SetLock));
    kind_->addItem(tr("Set key at bar"), int(HarmonyEditKind::SetKeyChange));
    kind_->addItem(tr("Remove key change at bar"), int(HarmonyEditKind::RemoveKeyChange));
    form->addRow(tr("&Change"), kind_);
    symbol_ = new QLineEdit(this);
    symbol_->setObjectName("harmonySymbol");
    symbol_->setAccessibleName(tr("Chord symbol"));
    form->addRow(tr("&Symbol"), symbol_);
    bar_ = new QSpinBox(this);
    bar_->setObjectName("harmonyBar");
    bar_->setAccessibleName(tr("Bar number"));
    bar_->setRange(1, 99999);
    beat_ = new QSpinBox(this);
    beat_->setObjectName("harmonyBeat");
    beat_->setAccessibleName(tr("Beat in the bar"));
    beat_->setRange(1, 64);
    length_ = new QSpinBox(this);
    length_->setObjectName("harmonyLength");
    length_->setAccessibleName(tr("Length in beats"));
    length_->setRange(1, 4096);
    auto* pos = new QHBoxLayout();
    pos->addWidget(bar_);
    pos->addWidget(beat_);
    pos->addWidget(length_);
    form->addRow(tr("Bar, beat, beats"), pos);
    lock_ = new QCheckBox(tr("&Locked"), this);
    lock_->setObjectName("harmonyLock");
    lock_->setAccessibleName(tr("Chord locked"));
    form->addRow(QString(), lock_);
    tonic_ = new QComboBox(this);
    tonic_->setObjectName("harmonyKeyTonic");
    tonic_->setAccessibleName(tr("Key tonic"));
    for (int i = 0; i < 12; ++i) tonic_->addItem(kPitch[i], i);
    scale_ = new QComboBox(this);
    scale_->setObjectName("harmonyKeyScale");
    scale_->setAccessibleName(tr("Key scale"));
    for (const char* s : kScales) scale_->addItem(s, QString(s));
    auto* key = new QHBoxLayout();
    key->addWidget(tonic_);
    key->addWidget(scale_);
    form->addRow(tr("&Key"), key);

    auto* buttons = new QHBoxLayout();
    preview_ = new QPushButton(tr("&Preview"), this);
    preview_->setObjectName("harmonyPreview");
    preview_->setAccessibleName(tr("Preview the harmony change"));
    commit_ = new QPushButton(tr("C&ommit"), this);
    commit_->setObjectName("harmonyCommit");
    commit_->setAccessibleName(tr("Commit the previewed harmony change"));
    buttons->addWidget(preview_);
    buttons->addWidget(commit_);
    root->addLayout(buttons);
    summary_ = new QPlainTextEdit(this);
    summary_->setObjectName("harmonySummary");
    summary_->setAccessibleName(tr("Harmony preview summary"));
    summary_->setReadOnly(true);
    summary_->setTabChangesFocus(true);
    summary_->setMaximumHeight(90);
    root->addWidget(summary_);
    status_ = new QLabel(this);
    status_->setObjectName("harmonyStatus");
    status_->setAccessibleDescription(tr("Harmony lane status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto inputChanged = [this] {
        if (pending_) {
            pending_.reset();
            summary_->clear();
            status_->setText(tr("Settings changed; preview again."));
        }
        updateControls();
    };
    connect(list_, &QListWidget::currentRowChanged, this, [this, inputChanged] { selectionChanged(); inputChanged(); });
    connect(kind_, &QComboBox::currentIndexChanged, this, inputChanged);
    connect(symbol_, &QLineEdit::textEdited, this, inputChanged);
    connect(bar_, &QSpinBox::valueChanged, this, inputChanged);
    connect(beat_, &QSpinBox::valueChanged, this, inputChanged);
    connect(length_, &QSpinBox::valueChanged, this, inputChanged);
    connect(lock_, &QCheckBox::toggled, this, inputChanged);
    connect(tonic_, &QComboBox::currentIndexChanged, this, inputChanged);
    connect(scale_, &QComboBox::currentIndexChanged, this, inputChanged);
    connect(preview_, &QPushButton::clicked, this, [this] { preview(); });
    connect(commit_, &QPushButton::clicked, this, [this] { commit(); });
    connect(doc_, &StudioDocument::changed, this, [this] {
        if (!committing_ && pending_) {
            pending_.reset();
            summary_->clear();
            status_->setText(tr("The song changed; select and preview again."));
        }
        rebuild();
    });
    rebuild();
    exposeLabelTextTree(this);
}

void HarmonyLanePanel::rebuild() {
    const std::optional<arrange::ChordRef> previous = selected_;
    lane_ = arrange::buildHarmonyLane(doc_->comp());
    const QSignalBlocker b(list_);
    list_->clear();
    int select = -1;
    for (const auto& k : lane_.keys) {
        auto* it = new QListWidgetItem(k.initial ? tr("Song key %1").arg(q(k.name)) : tr("Key change at bar %1: %2").arg(k.bar + 1).arg(q(k.name)), list_);
        it->setData(kRoleKind, 1);
        it->setData(kRoleValue, k.bar);
    }
    if (lane_.chords.empty()) {
        auto* it = new QListWidgetItem(tr("No chords"), list_);
        it->setData(kRoleKind, -1);
    }
    for (const auto& c : lane_.chords) {
        auto* it = new QListWidgetItem(q(c.description), list_);
        it->setData(kRoleKind, 0);
        it->setData(kRoleValue, int(c.index));
        // Keep the selection only when the same chord identity still exists.
        if (previous) {
            const ChordEvent& e = doc_->comp().chords[c.index];
            if (e.start == previous->start && e.duration == previous->duration && e.symbol == previous->symbol) select = list_->count() - 1;
        }
    }
    list_->setCurrentRow(select);
    selectionChanged();
    updateControls();
}

void HarmonyLanePanel::selectionChanged() {
    selected_.reset();
    auto* it = list_->currentItem();
    if (!it) return;
    if (it->data(kRoleKind).toInt() == 0) {
        auto ref = arrange::chordRef(doc_->comp(), std::size_t(it->data(kRoleValue).toInt()));
        if (!ref) return;
        selected_ = ref.value();
        for (const auto& c : lane_.chords) {
            if (c.index != ref->index) continue;
            const QSignalBlocker b1(symbol_), b2(bar_), b3(beat_), b4(length_), b5(lock_), b6(tonic_), b7(scale_);
            symbol_->setText(q(c.symbol));
            bar_->setValue(c.pos.bar + 1);
            beat_->setValue(c.pos.beat + 1);
            if (c.lengthBeats > 0) length_->setValue(c.lengthBeats);
            lock_->setChecked(c.locked);
            tonic_->setCurrentIndex(c.key.tonic);
            const int s = scale_->findData(q(c.key.scale));
            if (s >= 0) scale_->setCurrentIndex(s);
        }
    } else if (it->data(kRoleKind).toInt() == 1) {
        const QSignalBlocker b2(bar_);
        bar_->setValue(it->data(kRoleValue).toInt() + 1);
    }
}

arrange::HarmonyEdit HarmonyLanePanel::currentEdit() const {
    arrange::HarmonyEdit e;
    e.kind = static_cast<HarmonyEditKind>(kind_->currentData().toInt());
    if (selected_) e.ref = *selected_;
    e.symbol = symbol_->text().trimmed().toStdString();
    e.bar = bar_->value() - 1;
    e.beat = beat_->value() - 1;
    e.lengthBeats = length_->value();
    e.locked = lock_->isChecked();
    e.key = KeySignature{tonic_->currentData().toInt(), scale_->currentData().toString().toStdString()};
    return e;
}

void HarmonyLanePanel::updateControls() {
    const auto k = static_cast<HarmonyEditKind>(kind_->currentData().toInt());
    const bool needsChord = k == HarmonyEditKind::SetSymbol || k == HarmonyEditKind::SetSpan || k == HarmonyEditKind::DeleteChord || k == HarmonyEditKind::SetLock;
    symbol_->setEnabled(k == HarmonyEditKind::SetSymbol || k == HarmonyEditKind::AddChord);
    const bool span = k == HarmonyEditKind::SetSpan || k == HarmonyEditKind::AddChord;
    bar_->setEnabled(span || k == HarmonyEditKind::SetKeyChange || k == HarmonyEditKind::RemoveKeyChange);
    beat_->setEnabled(span);
    length_->setEnabled(span);
    lock_->setEnabled(k == HarmonyEditKind::SetLock);
    tonic_->setEnabled(k == HarmonyEditKind::SetKeyChange);
    scale_->setEnabled(k == HarmonyEditKind::SetKeyChange);
    preview_->setEnabled(!needsChord || selected_.has_value());
    commit_->setEnabled(pending_.has_value());
}

bool HarmonyLanePanel::preview() {
    pending_.reset();
    const auto e = currentEdit();
    auto pv = arrange::previewHarmonyEdit(doc_->comp(), e);
    if (!pv) {
        summary_->setPlainText(tr("Refused (%1): %2").arg(q(pv.error().code), q(pv.error().message)));
        status_->setText(tr("Preview refused; nothing would change."));
        updateControls();
        return false;
    }
    pending_ = Pending{e, pv->baseFingerprint, q(pv->label)};
    summary_->setPlainText(q(pv->summary));
    status_->setText(tr("Preview ready. Commit applies exactly this as one undo step."));
    updateControls();
    return true;
}

bool HarmonyLanePanel::commit() {
    if (!pending_) {
        status_->setText(tr("Preview the change first."));
        return false;
    }
    const Pending p = *pending_;
    QString err;
    committing_ = true;
    // Workspace seam (MG-327): one StudioDocument undo step; the bridge commits the same call as one revision.
    const bool ok = doc_->apply(p.label, [&](Composition& c) { return arrange::commitHarmonyEdit(c, p.edit, p.fingerprint); }, &err);
    committing_ = false;
    pending_.reset();
    summary_->clear();
    status_->setText(ok ? tr("%1 (one undo step).").arg(p.label) : tr("Not committed: %1").arg(err));
    updateControls();
    return ok;
}

QString HarmonyLanePanel::laneText() const { return q(lane_.text()); }
QString HarmonyLanePanel::summaryText() const { return summary_->toPlainText(); }
QString HarmonyLanePanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
