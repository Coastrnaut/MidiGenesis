// MG-443 region lock panel.
#include "region_lock_panel.h"

#include "accessible_naming.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
constexpr int kAllTracks = -1;
QString lockGlyph() { return QString::fromUtf8("\xF0\x9F\x94\x92 "); }  // padlock + space: non-colour cue
}  // namespace

RegionLockPanel::RegionLockPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("regionLockPanel");
    setAccessibleName(tr("Region locks"));
    auto* root = new QVBoxLayout(this);
    list_ = new QListWidget(this);
    list_->setObjectName("regionLockList");
    list_->setAccessibleName(tr("Region locks with range, tracks, protected material and reason"));
    root->addWidget(list_, 1);
    auto* form = new QFormLayout();
    scope_ = new QComboBox(this);
    scope_->setObjectName("regionLockScope");
    scope_->setAccessibleName(tr("What to lock"));
    scope_->addItem(tr("Section (all tracks, everything)"), int(arrange::RegionScope::Section));
    scope_->addItem(tr("Track over bars (everything on the track)"), int(arrange::RegionScope::Track));
    scope_->addItem(tr("Chords over bars"), int(arrange::RegionScope::Chord));
    scope_->addItem(tr("Notes of a track over bars"), int(arrange::RegionScope::Note));
    scope_->addItem(tr("Bars (all tracks, everything)"), int(arrange::RegionScope::Range));
    form->addRow(tr("&Lock"), scope_);
    section_ = new QComboBox(this);
    section_->setObjectName("regionLockSection");
    section_->setAccessibleName(tr("Section to lock"));
    form->addRow(tr("S&ection"), section_);
    startBar_ = new QSpinBox(this);
    startBar_->setObjectName("regionLockStartBar");
    startBar_->setAccessibleName(tr("First bar (1-based)"));
    startBar_->setRange(1, 100000);
    form->addRow(tr("&From bar"), startBar_);
    endBar_ = new QSpinBox(this);
    endBar_->setObjectName("regionLockEndBar");
    endBar_->setAccessibleName(tr("Last bar, inclusive (1-based)"));
    endBar_->setRange(1, 100000);
    form->addRow(tr("&To bar (inclusive)"), endBar_);
    track_ = new QComboBox(this);
    track_->setObjectName("regionLockTrack");
    track_->setAccessibleName(tr("Track to lock"));
    form->addRow(tr("Trac&k"), track_);
    // MG-1559: what the lock protects of the notes (everything, their timing, or their pitch and velocity).
    aspect_ = new QComboBox(this);
    aspect_->setObjectName("regionLockAspect");
    aspect_->setAccessibleName(tr("What the lock protects"));
    aspect_->addItem(tr("Everything"), QStringLiteral("all"));
    aspect_->addItem(tr("Time only (start and length; velocity may change)"), QStringLiteral("time"));
    aspect_->addItem(tr("Edits only (pitch and velocity; notes may move)"), QStringLiteral("edit"));
    form->addRow(tr("&Protects"), aspect_);
    reason_ = new QLineEdit(this);
    reason_->setObjectName("regionLockReason");
    reason_->setAccessibleName(tr("Reason for the lock (required)"));
    reason_->setMaxLength(int(kMaxRegionLockReason));
    form->addRow(tr("&Reason"), reason_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    add_ = new QPushButton(tr("&Add lock"), this);
    add_->setObjectName("regionLockAdd");
    add_->setAccessibleName(tr("Add the region lock"));
    remove_ = new QPushButton(tr("Re&move selected lock"), this);
    remove_->setObjectName("regionLockRemove");
    remove_->setAccessibleName(tr("Remove the selected region lock"));
    buttons->addWidget(add_);
    buttons->addWidget(remove_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("regionLockStatus");
    status_->setAccessibleDescription(tr("Region lock status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(scope_, &QComboBox::currentIndexChanged, this, [this] { updateForm(); });
    connect(add_, &QPushButton::clicked, this, [this] { addLock(); });
    connect(remove_, &QPushButton::clicked, this, [this] { removeSelected(); });
    connect(doc_, &StudioDocument::changed, this, &RegionLockPanel::rebuild);
    rebuild();
    exposeLabelTextTree(this);
}

void RegionLockPanel::rebuild() {
    const Composition& c = doc_->comp();
    const int keepRow = list_->currentRow();
    list_->clear();
    auto locks = regionLocksOf(c);
    if (!locks.ok()) {
        auto* it = new QListWidgetItem(lockGlyph() + tr("The stored region locks cannot be read: every change is refused until you remove them."), list_);
        it->setData(Qt::UserRole, QStringLiteral("malformed"));
    } else {
        for (const auto& l : locks.value()) {
            auto* it = new QListWidgetItem(lockGlyph() + q(arrange::regionLockText(c, l)), list_);
            it->setData(Qt::UserRole, q(l.id));
        }
        if (locks->empty()) list_->addItem(tr("No region locks."));
    }
    if (keepRow >= 0 && keepRow < list_->count()) list_->setCurrentRow(keepRow);
    {
        const QSignalBlocker b1(section_);
        const QSignalBlocker b2(track_);
        const int s = section_->currentIndex(), t = track_->currentIndex();
        section_->clear();
        for (std::size_t i = 0; i < c.sections.size(); ++i)
            section_->addItem(tr("%1 (bars %2-%3)").arg(q(c.sections[i].label)).arg(c.sections[i].startBar + 1).arg(c.sections[i].startBar + c.sections[i].bars),
                              int(i));
        track_->clear();
        track_->addItem(tr("All tracks"), kAllTracks);
        for (const auto& tr : c.tracks) track_->addItem(q(tr.name), QVariant::fromValue<qulonglong>(tr.id));
        if (s >= 0 && s < section_->count()) section_->setCurrentIndex(s);
        if (t >= 0 && t < track_->count()) track_->setCurrentIndex(t);
    }
    updateForm();
}

void RegionLockPanel::updateForm() {
    const auto scope = arrange::RegionScope(scope_->currentData().toInt());
    section_->setEnabled(scope == arrange::RegionScope::Section);
    startBar_->setEnabled(scope != arrange::RegionScope::Section);
    endBar_->setEnabled(scope != arrange::RegionScope::Section);
    track_->setEnabled(scope == arrange::RegionScope::Track || scope == arrange::RegionScope::Note || scope == arrange::RegionScope::Range);
    remove_->setEnabled(list_->count() > 0 && !list_->item(0)->data(Qt::UserRole).toString().isEmpty());
}

QStringList RegionLockPanel::lockLines() const {
    QStringList out;
    for (int i = 0; i < list_->count(); ++i) out << list_->item(i)->text();
    return out;
}

QString RegionLockPanel::statusText() const { return status_->text(); }

bool RegionLockPanel::addLock() {
    arrange::RegionLockRequest r;
    r.scope = arrange::RegionScope(scope_->currentData().toInt());
    r.section = std::size_t(std::max(0, section_->currentData().toInt()));
    r.startBar = startBar_->value() - 1;
    r.endBar = endBar_->value();  // inclusive 1-based -> exclusive 0-based
    if (track_->currentData().toInt() != kAllTracks && track_->currentIndex() > 0) r.tracks.push_back(track_->currentData().value<qulonglong>());
    r.reason = reason_->text().trimmed().toStdString();
    r.aspect = aspect_->currentData().toString().toStdString();  // MG-1559
    if (r.scope == arrange::RegionScope::Section && section_->count() == 0) {
        status_->setText(tr("No lock added: the song has no sections."));
        return false;
    }
    QString err;
    const QString label = tr("Lock %1: %2").arg(scope_->currentText(), reason_->text().trimmed());
    const bool ok = doc_->apply(label, [&](Composition& c) { return arrange::addRegionLock(c, r); }, &err);
    status_->setText(ok ? tr("Region lock added (one undo step). Changes to the protected material are refused for everyone until you remove it.")
                        : tr("No lock added: %1").arg(err));
    if (ok) reason_->clear();
    return ok;
}

bool RegionLockPanel::removeSelected() {
    auto* it = list_->currentItem();
    const QString id = it ? it->data(Qt::UserRole).toString() : QString();
    if (id.isEmpty()) {
        status_->setText(tr("Select a region lock to remove."));
        return false;
    }
    QString err;
    const bool ok = doc_->apply(tr("Remove region lock %1").arg(id), [&](Composition& c) { return arrange::removeRegionLock(c, id.toStdString()); }, &err);
    status_->setText(ok ? tr("Region lock %1 removed (one undo step).").arg(id) : tr("Not removed: %1").arg(err));
    return ok;
}

QString RegionLockPanel::explain(const QStringList& violations) const {
    std::vector<std::string> v;
    for (const auto& s : violations) v.push_back(s.toStdString());
    return q(arrange::explainViolations(doc_->comp(), v));
}

}  // namespace mg::gui
