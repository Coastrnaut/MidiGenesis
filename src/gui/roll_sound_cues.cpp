#include "roll_sound_cues.h"

#include <QSettings>
#include <QTimer>
#include <memory>

#include "pianoroll_raster.h"

namespace mg::gui {
namespace {
const QString kKey = QStringLiteral("ui/rollSoundCues");
std::unique_ptr<QSettings> settings(const QString& file) {
    return file.isEmpty() ? std::make_unique<QSettings>() : std::make_unique<QSettings>(file, QSettings::IniFormat);
}
}  // namespace

RollSoundCues::RollSoundCues(qt::TransportService* transport, QString settingsFile, QObject* parent)
    : QObject(parent), transport_(transport), file_(std::move(settingsFile)), player_(new qt::PreviewPlayer(this)), end_(new QTimer(this)),
      enabled_(settings(file_)->value(kKey, false).toBool()) {
    end_->setSingleShot(true);
    connect(end_, &QTimer::timeout, player_, &qt::PreviewPlayer::stop);  // the device is not held between two cues
}

void RollSoundCues::attach(LayeredRollWidget* roll) {
    connect(roll, &LayeredRollWidget::placeReached, this, [this](const mg::roll::Place& p) { play(p.kind); });
}

void RollSoundCues::setEnabled(bool on) {
    enabled_ = on;
    if (!on) player_->stop();
    auto s = settings(file_);
    s->setValue(kKey, on);
    s->sync();
}

void RollSoundCues::play(mg::roll::PlaceKind kind) {
    if (!enabled_ || transport_->isPlaying()) return;
    player_->loadBuffer(mg::roll::cueSound(kind));  // stops the cue that still sounds
    if (!player_->play(transport_->useDevice()).ok()) return;  // no device: the text of the place is there anyway
    ++played_;
    last_ = kind;
    end_->start(static_cast<int>(player_->duration() * 1000) + 150);  // 150 ms for the device buffer
}

}  // namespace mg::gui
