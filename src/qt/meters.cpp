// MG-517 meter service over the shared transport.
#include "midigenesis/qt/meters.h"

namespace mg::qt {

using transport::PlayState;
using transport::TransportOwner;

MeterService::MeterService(TransportService* transport, QObject* parent) : QObject(parent), transport_(transport) {
    connect(transport_, &TransportService::ownerChanged, this, [this](int) {
        if (!measured()) clear();
    });
}

Status MeterService::measure(const Composition& song, const exporter::PreviewMix& mix, const audio::RenderOptions& opt,
                             const exporter::SynthBackend* backend, double windowSeconds) {
    const auto snap = transport_->snapshot();
    if (snap.owner != TransportOwner::Song) return Status::fail("meters.not_song", "the transport does not hold song audio");
    if (snap.stale) return Status::fail("meters.stale", "the loaded song audio is out of date");
    const PcmSource* src = transport_->player()->source();
    // MG-519: streamed audio has no complete played buffer to measure; nothing is estimated.
    if (src->streaming()) return Status::fail("meters.streaming", "streamed song audio is not measured");
    if (src->frames() == 0) return Status::fail("meters.no_audio", "the player holds no audio");
    auto tl = exporter::measureTrackMeters(song, mix, opt, backend, windowSeconds, transport_->renderCache().get());
    if (!tl) return tl.error();
    const QByteArray& pcm = src->pcm();
    master_ = exporter::measurePcm16(reinterpret_cast<const std::int16_t*>(pcm.constData()), static_cast<std::size_t>(src->frames()),
                                     src->channels(), tl.value().windowFrames);
    timeline_ = std::move(tl.value());
    key_ = snap.contentKey;
    renderGeneration_ = transport_->loadCount();
    follower_.resetClips();
    ++measures_;
    emit measuredChanged();
    return okStatus();
}

bool MeterService::measured() {
    if (!timeline_) return false;
    const auto snap = transport_->snapshot();
    return snap.owner == TransportOwner::Song && !snap.stale && snap.contentKey == key_ && transport_->loadCount() == renderGeneration_;
}

exporter::MeterMode MeterService::mode() const {
    return transport_->useDevice() ? exporter::MeterMode::Device : exporter::MeterMode::Logical;
}

QString MeterService::modeLabel() const { return QString::fromUtf8(exporter::meterModeLabel(mode())); }

exporter::MeterReading MeterService::reading() {
    exporter::MeterReading r;
    r.mode = mode();
    if (!measured()) {
        r.invalidReason = "No song audio loaded";
        return r;
    }
    const auto snap = transport_->snapshot();
    r = follower_.read(*timeline_, master_, snap.position, mode(), snap.state == PlayState::Playing);
    if (snap.state != PlayState::Playing) {  // nothing is sounding: report silence, keep the clip latches
        r.master.sounding = false;
        r.master.peakDbfs = r.master.rmsDbfs = float(exporter::kMeterFloorDbfs);
        for (auto& t : r.tracks) {
            t.level.sounding = false;
            t.level.peakDbfs = t.level.rmsDbfs = float(exporter::kMeterFloorDbfs);
        }
    }
    return r;
}

void MeterService::resetClips() { follower_.resetClips(); }

void MeterService::clear() {
    if (!timeline_ && master_.empty()) return;
    timeline_.reset();
    master_.clear();
    key_.clear();
    follower_.resetClips();
    emit measuredChanged();
}

}  // namespace mg::qt
