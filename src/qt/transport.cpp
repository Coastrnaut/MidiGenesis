// MG-512 transport service over the single preview player.
#include "midigenesis/qt/transport.h"

#include <algorithm>

namespace mg::qt {

using transport::PlayState;
using transport::TransportOwner;

bool hasAudibleNotes(const Composition& c) {
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    return std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return !t.notes.empty() && !t.muted && (!anySolo || t.solo); });
}

TransportService::TransportService(bool useDevice, QObject* parent) : QObject(parent), player_(new PreviewPlayer(this)), useDevice_(useDevice) {
    connect(player_, &PreviewPlayer::stateChanged, this, [this](bool) { emit stateChanged(); });
}

void TransportService::changeOwner(TransportOwner previous) {
    const TransportOwner now = state_.snapshot().owner;
    if (previous == now) return;
    if (previous != TransportOwner::None) emit preempted(int(previous));
    emit ownerChanged(int(now));
}

Status TransportService::claimAndLoad(TransportOwner owner, const QString& label, const QString& key, const Composition& c,
                                      const audio::RenderOptions& opt, const exporter::SynthBackend* backend) {
    if (owner == TransportOwner::None) return Status::fail("transport.bad_owner", "a transport claim needs an owner");
    if (state_.isCurrent(owner, key.toStdString())) return okStatus();
    if (!hasAudibleNotes(c)) return Status::fail("transport.empty", "nothing to play: no unmuted track has notes");
    const TransportOwner previous = state_.snapshot().owner;
    player_->stop();  // nothing of the previous owner keeps sounding
    ++renders_;
    auto st = player_->load(c, opt, backend);
    Status claimed = st.ok() ? state_.claim(owner, label.toStdString(), key.toStdString(), player_->duration()) : Status(st.error());
    if (!claimed.ok()) {
        player_->source()->setPcm({}, 44100, 2);  // drop whatever the player still held
        state_.release(previous);
        changeOwner(previous);
        emit stateChanged();
        return claimed;
    }
    map_ = c.timeMap;
    changeOwner(previous);
    emit stateChanged();
    return okStatus();
}

Status TransportService::play() {
    snapshot();
    auto st = state_.play();
    if (!st.ok()) return st;
    player_->seek(state_.snapshot().position);  // play from the end restarts at 0
    auto p = player_->play(useDevice_);
    if (!p.ok()) {
        state_.stop();
        player_->stop();
        return p;
    }
    emit stateChanged();
    return okStatus();
}

void TransportService::pause() {
    snapshot();
    state_.pause();
    player_->pause();
}

void TransportService::stop() {
    state_.stop();
    player_->stop();
}

void TransportService::seek(double seconds) {
    snapshot();
    state_.seek(seconds);
    player_->seek(state_.snapshot().position);
    if (state_.snapshot().state != PlayState::Playing && player_->isPlaying()) player_->pause();
    emit stateChanged();
}

void TransportService::setLoop(double a, double b) {
    state_.setLoop(a, b);
    player_->setLoop(state_.snapshot().loopStart, state_.snapshot().loopEnd);
}

void TransportService::invalidate(TransportOwner owner) {
    if (!isOwner(owner)) return;
    player_->stop();
    state_.invalidate(owner);
}

void TransportService::invalidateAll() {
    if (state_.snapshot().owner == TransportOwner::None) return;
    player_->stop();
    state_.invalidateAll();
}

void TransportService::release(TransportOwner owner) {
    if (!isOwner(owner)) return;
    player_->stop();
    state_.release(owner);
    emit ownerChanged(int(TransportOwner::None));
}

transport::TransportSnapshot TransportService::snapshot() {
    state_.sync(player_->position(), player_->isPlaying());
    return state_.snapshot();
}

MusicalPosition TransportService::musicalPosition() {
    const auto s = snapshot();
    if (s.owner == TransportOwner::None) return {};
    return map_.positionAtSeconds(s.position);
}

bool TransportService::isPlaying() { return snapshot().state == PlayState::Playing; }

QString TransportService::describe() {
    const auto s = snapshot();
    if (s.owner == TransportOwner::None) return tr("Transport: nothing loaded");
    QString who = QString::fromLatin1(transport::ownerName(s.owner)).replace('_', ' ');
    if (!s.label.empty() && s.owner == TransportOwner::CandidateAudition) who += QString(" (%1)").arg(QString::fromStdString(s.label));
    const QString st = s.stale ? tr("Out of date") : s.state == PlayState::Playing ? tr("Playing") : s.state == PlayState::Paused ? tr("Paused") : tr("Stopped");
    return tr("%1: %2 at %3").arg(st, who, QString::fromStdString(formatPosition(musicalPosition())));
}

}  // namespace mg::qt
