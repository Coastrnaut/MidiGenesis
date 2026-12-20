// MG-516 studio track mixer.
#include "track_mixer.h"

#include "editors.h"
#include "midigenesis/qt/meters.h"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QAction>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace mg::gui {

namespace {
QString describe(exporter::Audibility a) {
    switch (a) {
        case exporter::Audibility::Audible: return QObject::tr("Audible");
        case exporter::Audibility::Muted: return QObject::tr("Silent: muted");
        case exporter::Audibility::PreviewMuted: return QObject::tr("Silent: preview mute");
        case exporter::Audibility::SoloedElsewhere: return QObject::tr("Silent: another track is soloed");
        case exporter::Audibility::Empty: return QObject::tr("No notes");
    }
    return {};
}
}  // namespace

TrackMixerPanel::TrackMixerPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("trackMixer");
    setAccessibleName(tr("Track mixer"));
    auto* root = new QVBoxLayout(this);
    legend_ = new QLabel(tr("Mute, Solo, MIDI volume and MIDI pan are part of the song: saved with the project and undoable. "
                            "MIDI volume (CC7) and pan (CC10) are written into exported MIDI; Mute and Solo only affect playback "
                            "(standard MIDI export keeps every track). Trim and Preview mute affect this computer's preview only: "
                            "never saved in the song, never exported. The original oscillator ignores MIDI volume and pan; "
                            "FluidSynth applies them."),
                         this);
    legend_->setObjectName("mixerLegend");
    legend_->setAccessibleName(tr("What the mixer controls mean for export"));
    legend_->setWordWrap(true);
    root->addWidget(legend_);
    table_ = new QTableWidget(this);
    table_->setObjectName("mixerTable");
    table_->setAccessibleName(tr("Track mixer strips"));
    nameTableCornerButton(table_);  // MG-142 convention
    table_->setColumnCount(ColumnCount);
    table_->setHorizontalHeaderLabels({tr("Track"), tr("Mute"), tr("Solo"), tr("State"), tr("MIDI volume (export)"), tr("MIDI pan (export)"),
                                       tr("Trim dB (preview only)"), tr("Preview mute (preview only)"), tr("Level (measured)")});
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    root->addWidget(table_, 1);
    // MG-1659 exclusive solo: a button acting on the current row and the same command on the row context menu.
    exclusiveSolo_ = new QPushButton(tr("Solo only this track"), this);
    exclusiveSolo_->setObjectName("mixerExclusiveSolo");
    exclusiveSolo_->setAccessibleName(tr("Solo only this track"));
    exclusiveSolo_->setAccessibleDescription(tr("Solos the current row's track and clears every other solo; one Undo brings the earlier solos back"));
    exclusiveSolo_->setEnabled(false);
    root->addWidget(exclusiveSolo_);
    auto* exclusiveAction = new QAction(tr("Solo only this track"), table_);
    exclusiveAction->setObjectName("mixerExclusiveSoloAction");
    table_->setContextMenuPolicy(Qt::ActionsContextMenu);
    table_->addAction(exclusiveAction);
    connect(exclusiveSolo_, &QPushButton::clicked, this, [this] { exclusiveSoloCurrentRow(); });
    connect(exclusiveAction, &QAction::triggered, this, [this] { exclusiveSoloCurrentRow(); });
    connect(table_, &QTableWidget::currentCellChanged, this, [this](int row) { exclusiveSolo_->setEnabled(row >= 0); });
    reset_ = new QPushButton(tr("Reset preview-only values"), this);
    reset_->setObjectName("mixerResetPreview");
    reset_->setAccessibleName(tr("Reset preview-only trim and preview mute"));
    root->addWidget(reset_);
    // MG-517: meters measured from the rendered audio; the mode label says what the levels follow.
    meterMode_ = new QLabel(tr("Meters: no song audio measured yet"), this);
    meterMode_->setObjectName("mixerMeterMode");
    meterMode_->setAccessibleName(tr("What the level meters measure"));
    meterMode_->setWordWrap(true);
    root->addWidget(meterMode_);
    masterMeter_ = new QLabel(this);
    masterMeter_->setObjectName("mixerMasterMeter");
    masterMeter_->setAccessibleName(tr("Master level of the played audio"));
    root->addWidget(masterMeter_);
    meterReset_ = new QPushButton(tr("Reset clip indicators"), this);
    meterReset_->setObjectName("mixerMeterReset");
    meterReset_->setAccessibleName(tr("Reset the latched CLIP indicators"));
    meterReset_->setEnabled(false);
    root->addWidget(meterReset_);
    meterTimer_ = new QTimer(this);
    meterTimer_->setInterval(100);  // 10 Hz refresh (S540); a lookup only, never a render
    connect(meterTimer_, &QTimer::timeout, this, [this] { refreshMeters(); });
    status_ = new QLabel(this);
    status_->setObjectName("mixerStatus");
    status_->setAccessibleName(tr("Track mixer status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(reset_, &QPushButton::clicked, this, [this] { resetPreview(); });
    // Queued: a cell widget that triggered the change is never deleted inside its own signal.
    connect(doc_, &StudioDocument::changed, this, &TrackMixerPanel::refresh, Qt::QueuedConnection);
    refresh();
}

QString TrackMixerPanel::statusText() const { return status_->text(); }

bool TrackMixerPanel::applyScore(const QString& label, const std::function<Status(Composition&)>& op, QString* error) {
    // Workspace seam (MG-327): today one StudioDocument undo step; the workspace bridge will commit the same mutation.
    QString err;
    const bool ok = doc_->apply(label, op, &err);
    status_->setText(ok ? tr("%1 (one undo step).").arg(label) : err);
    if (!ok && error) *error = err;
    if (!ok) scheduleRefresh();  // put the refused control back to the document value
    return ok;  // on success StudioDocument::changed refreshes (queued)
}

bool TrackMixerPanel::setMute(StableId id, bool muted, QString* error) {
    return applyScore(muted ? tr("Mute track") : tr("Unmute track"), [id, muted](Composition& c) { return exporter::setTrackMute(c, id, muted); }, error);
}
bool TrackMixerPanel::setSolo(StableId id, bool solo, QString* error) {
    return applyScore(solo ? tr("Solo track") : tr("Unsolo track"), [id, solo](Composition& c) { return exporter::setTrackSolo(c, id, solo); }, error);
}
bool TrackMixerPanel::setExclusiveSolo(StableId id, QString* error) {  // MG-1659
    return applyScore(tr("Solo only this track"), [id](Composition& c) { return exporter::setExclusiveSolo(c, id); }, error);
}
void TrackMixerPanel::exclusiveSoloCurrentRow() {
    const int row = table_->currentRow();
    const auto& c = doc_->comp();
    if (row < 0 || row >= static_cast<int>(c.tracks.size())) return;
    setExclusiveSolo(c.tracks[static_cast<std::size_t>(row)].id);
}
bool TrackMixerPanel::setMidiVolume(StableId id, int value, QString* error) {
    return applyScore(tr("MIDI volume"), [id, value](Composition& c) { return exporter::setMidiVolume(c, id, value); }, error);
}
bool TrackMixerPanel::setMidiPan(StableId id, int value, QString* error) {
    return applyScore(tr("MIDI pan"), [id, value](Composition& c) { return exporter::setMidiPan(c, id, value); }, error);
}

void TrackMixerPanel::setPreviewTrim(StableId id, double db) {
    mix_.strips[id].trimDb = std::clamp(db, -24.0, 12.0);
    status_->setText(tr("Preview trim changed (not saved in the song, not exported)."));
    scheduleRefresh();
    emit previewMixChanged();
}

void TrackMixerPanel::setPreviewMute(StableId id, bool muted) {
    mix_.strips[id].previewMute = muted;
    status_->setText(tr("Preview mute changed (not saved in the song, not exported)."));
    scheduleRefresh();
    emit previewMixChanged();
}

void TrackMixerPanel::resetPreview() {
    if (mix_.strips.empty()) return;
    mix_.strips.clear();
    status_->setText(tr("Preview-only values reset."));
    scheduleRefresh();
    emit previewMixChanged();
}

void TrackMixerPanel::scheduleRefresh() {
    // Queued: the cell widget whose signal led here must not be deleted inside its own signal.
    QMetaObject::invokeMethod(this, [this] { refresh(); }, Qt::QueuedConnection);
}

QString TrackMixerPanel::stateText(StableId id) const { return describe(exporter::audibility(doc_->comp(), id, mix_)); }

void TrackMixerPanel::refresh() {
    if (updating_) return;
    updating_ = true;
    const auto& c = doc_->comp();
    // Preview strips of tracks that no longer exist are dropped.
    for (auto it = mix_.strips.begin(); it != mix_.strips.end();) {
        const StableId sid = it->first;
        const bool exists = std::any_of(c.tracks.begin(), c.tracks.end(), [sid](const Track& x) { return x.id == sid; });
        it = exists ? std::next(it) : mix_.strips.erase(it);
    }
    table_->setRowCount(static_cast<int>(c.tracks.size()));
    for (int i = 0; i < table_->rowCount(); ++i) {
        const Track& t = c.tracks[static_cast<std::size_t>(i)];
        const StableId id = t.id;
        const QString name = QString::fromStdString(t.name.empty() ? std::string("Track ") + std::to_string(i + 1) : t.name);
        auto* nameItem = new QTableWidgetItem(name + (t.locked ? tr(" (locked)") : QString()));
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        table_->setItem(i, Name, nameItem);
        auto check = [&](int col, bool val, const QString& what, std::function<void(bool)> fn) {
            auto* cb = new QCheckBox(table_);
            cb->setChecked(val);
            cb->setAccessibleName(what + " " + name);
            connect(cb, &QCheckBox::toggled, this, std::move(fn));
            table_->setCellWidget(i, col, cb);
        };
        check(Mute, t.muted, tr("Mute"), [this, id](bool on) { setMute(id, on); });
        check(Solo, t.solo, tr("Solo"), [this, id](bool on) { setSolo(id, on); });
        auto* state = new QTableWidgetItem(describe(exporter::audibility(c, id, mix_)));
        state->setFlags(state->flags() & ~Qt::ItemIsEditable);
        table_->setItem(i, State, state);
        auto spin = [&](int col, int val, const QString& what, std::function<void(int)> fn) {
            auto* sb = new QSpinBox(table_);
            sb->setRange(-1, 127);
            sb->setSpecialValueText(tr("not set"));
            sb->setValue(val);
            sb->setKeyboardTracking(false);  // one undo step per committed value, not per keystroke
            sb->setEnabled(!t.locked);
            sb->setAccessibleName(what + " " + name);
            connect(sb, &QSpinBox::valueChanged, this, std::move(fn));
            table_->setCellWidget(i, col, sb);
        };
        spin(Volume, exporter::midiVolumeOf(t), tr("MIDI volume CC7, exported,"), [this, id](int v) { setMidiVolume(id, v); });
        spin(Pan, exporter::midiPanOf(t), tr("MIDI pan CC10 (64 = centre), exported,"), [this, id](int v) { setMidiPan(id, v); });
        const auto strip = mix_.strips.count(id) ? mix_.strips.at(id) : exporter::PreviewStrip{};
        auto* trim = new QDoubleSpinBox(table_);
        trim->setRange(-24.0, 12.0);
        trim->setDecimals(1);
        trim->setSingleStep(1.0);
        trim->setSuffix(tr(" dB"));
        trim->setValue(strip.trimDb);
        trim->setKeyboardTracking(false);
        trim->setAccessibleName(tr("Preview-only trim, not exported,") + " " + name);
        connect(trim, &QDoubleSpinBox::valueChanged, this, [this, id](double v) { setPreviewTrim(id, v); });
        table_->setCellWidget(i, Trim, trim);
        check(PreviewMute, strip.previewMute, tr("Preview-only mute, not exported,"), [this, id](bool on) { setPreviewMute(id, on); });
    }
    reset_->setEnabled(!mix_.neutral());
    exclusiveSolo_->setEnabled(table_->currentRow() >= 0 && table_->currentRow() < table_->rowCount());  // MG-1659
    updating_ = false;
    refreshMeters();
}

void TrackMixerPanel::setMeterService(qt::MeterService* meters) {
    meters_ = meters;
    meterReset_->setEnabled(meters_ != nullptr);
    connect(meterReset_, &QPushButton::clicked, this, [this] {
        if (meters_) meters_->resetClips();
        refreshMeters();
    });
    connect(meters_, &qt::MeterService::measuredChanged, this, [this] { refreshMeters(); });
    if (isVisible()) meterTimer_->start();
    refreshMeters();
}

void TrackMixerPanel::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (meters_) meterTimer_->start();
}

void TrackMixerPanel::hideEvent(QHideEvent* e) {
    QWidget::hideEvent(e);
    meterTimer_->stop();
}

void TrackMixerPanel::refreshMeters() {
    if (!meters_) return;
    const exporter::MeterReading r = meters_->reading();
    meterMode_->setText(r.valid ? meters_->modeLabel() : tr("Meters: %1 (levels appear when the song is played with this dock open)")
                                                             .arg(QString::fromStdString(r.invalidReason)));
    masterMeter_->setText(r.valid ? tr("Master (played audio): %1").arg(QString::fromStdString(exporter::meterText(r.master))) : QString());
    const auto& c = doc_->comp();
    for (int i = 0; i < table_->rowCount() && i < static_cast<int>(c.tracks.size()); ++i) {
        const StableId id = c.tracks[static_cast<std::size_t>(i)].id;
        QString text = tr("No song audio loaded");
        if (r.valid) {
            const exporter::TrackLevel* l = r.find(id);
            text = l ? QString::fromStdString(exporter::meterText(*l)) : tr("Not measured: track added after the audio was rendered");
        }
        auto* item = table_->item(i, Meter);
        if (!item) {
            item = new QTableWidgetItem;
            item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            table_->setItem(i, Meter, item);
        }
        if (item->text() != text) item->setText(text);
    }
}

QString TrackMixerPanel::meterText(StableId track) const {
    const auto& c = doc_->comp();
    for (int i = 0; i < table_->rowCount() && i < static_cast<int>(c.tracks.size()); ++i)
        if (c.tracks[static_cast<std::size_t>(i)].id == track) return table_->item(i, Meter) ? table_->item(i, Meter)->text() : QString();
    return {};
}

QString TrackMixerPanel::masterMeterText() const { return masterMeter_->text(); }
QString TrackMixerPanel::meterModeText() const { return meterMode_->text(); }

}  // namespace mg::gui
