// MG-099 preview playback transport over rendered PCM.
#include "midigenesis/qt/playback.h"

#include <QAudioDevice>
#include <QAudioSink>
#include <QEventLoop>
#include <QMediaDevices>
#include <QTimer>
#include <cmath>
#include <cstring>

namespace mg::qt {

// MG-515: unbuffered, so QIODevice never keeps read-ahead samples of earlier material: after a stop, seek or reload
// the very next read reflects the new state (no stale audio can sound after an audition was stopped or replaced).
PcmSource::PcmSource(QObject* parent) : QIODevice(parent) { open(QIODevice::ReadOnly | QIODevice::Unbuffered); }

void PcmSource::setPcm(QByteArray pcm, int sampleRate, int channels) {
    if (stream_) { stream_->cancel(); stream_.reset(); }  // MG-519: the worker never outlives its material
    pcm_ = std::move(pcm);
    queued_.clear();
    sampleRate_ = sampleRate;
    channels_ = channels;
    frame_ = 0;
    loopStart_ = loopEnd_ = 0;
}
void PcmSource::setStream(std::shared_ptr<exporter::ChunkStream> stream) {
    setPcm({}, stream ? stream->sampleRate() : 44100, stream ? stream->channels() : 2);
    stream_ = std::move(stream);
}
qint64 PcmSource::frames() const {
    if (stream_) return static_cast<qint64>(stream_->totalFrames());
    return channels_ ? pcm_.size() / (2 * channels_) : 0;
}
void PcmSource::setPlaying(bool p) {
    playing_ = p;
    if (stream_ && p && !stream_->running() && frame_ < frames()) stream_->start(static_cast<std::size_t>(frame_));
}
void PcmSource::seekFrame(qint64 f) {
    frame_ = std::clamp<qint64>(f, 0, frames());
    if (!stream_) return;
    if (playing_) stream_->start(static_cast<std::size_t>(frame_));  // restart at the new position
    else stream_->cancel();                                         // restarted by the next play
}
void PcmSource::setLoop(qint64 s, qint64 e) {
    loopStart_ = std::clamp<qint64>(s, 0, frames());
    loopEnd_ = std::clamp<qint64>(e, 0, frames());
}
bool PcmSource::queuePcmAtLoopStart(QByteArray pcm) {
    const qint64 bpf = 2 * channels_;
    if (stream_ || loopEnd_ <= loopStart_ || pcm.isEmpty() || bpf <= 0 || pcm.size() % bpf != 0) return false;
    queued_ = std::move(pcm);
    return true;
}
bool PcmSource::atEnd() const { return false; }  // continuous stream (silence when stopped or finished)
qint64 PcmSource::bytesAvailable() const { return (frames() - frame_) * 2 * channels_ + QIODevice::bytesAvailable(); }

qint64 PcmSource::readData(char* data, qint64 maxlen) {
    const qint64 bpf = 2 * channels_;
    qint64 want = (maxlen / bpf) * bpf;
    if (!playing_ || want <= 0) { std::memset(data, 0, static_cast<std::size_t>(maxlen)); return maxlen; }
    if (stream_) return readStream(data, want);
    qint64 written = 0;
    while (written < want) {
        bool looping = loopEnd_ > loopStart_;
        qint64 limit = looping ? loopEnd_ : frames();
        if (frame_ >= limit) {
            if (looping) {
                frame_ = loopStart_;
                if (!queued_.isEmpty()) {  // MG-1425: the queued material starts exactly at this loop start
                    pcm_ = std::move(queued_);
                    queued_.clear();
                    ++swaps_;
                    loopStart_ = std::min(loopStart_, frames());
                    loopEnd_ = std::min(loopEnd_, frames());
                    frame_ = loopStart_;
                    if (loopEnd_ <= loopStart_) continue;  // the new material is shorter than the loop start: plays to its end
                }
                continue;
            }
            std::memset(data + written, 0, static_cast<std::size_t>(want - written));  // finished: silence
            playing_ = false;
            return want;
        }
        qint64 n = std::min((want - written) / bpf, limit - frame_);
        std::memcpy(data + written, pcm_.constData() + frame_ * bpf, static_cast<std::size_t>(n * bpf));
        written += n * bpf;
        frame_ += n;
    }
    return written;
}

qint64 PcmSource::readStream(char* data, qint64 want) {
    // MG-519: never waits for the worker. Missing audio is silence and the playhead stays (the stream counts it).
    const std::size_t ch = static_cast<std::size_t>(channels_);
    std::size_t framesWanted = static_cast<std::size_t>(want / (2 * channels_));
    const bool looping = loopEnd_ > loopStart_;
    if (looping && frame_ < loopEnd_) framesWanted = std::min<std::size_t>(framesWanted, static_cast<std::size_t>(loopEnd_ - frame_));
    scratch_.resize(framesWanted * ch);
    const auto r = stream_->read(scratch_.data(), framesWanted);
    auto* out = reinterpret_cast<qint16*>(data);
    for (std::size_t i = 0; i < framesWanted * ch; ++i)
        out[i] = static_cast<qint16>(std::lround(std::clamp(double(scratch_[i]), -1.0, 1.0) * 32767.0));
    const qint64 used = static_cast<qint64>(framesWanted * ch * 2);
    if (used < want) std::memset(data + used, 0, static_cast<std::size_t>(want - used));
    frame_ = static_cast<qint64>(stream_->position());
    if (looping && frame_ >= loopEnd_) {
        frame_ = loopStart_;
        stream_->start(static_cast<std::size_t>(frame_));
    } else if (r.ended) {
        playing_ = false;  // finished (or the stream ended on an error): silence from here on
    }
    return want;
}

PreviewPlayer::PreviewPlayer(QObject* parent) : QObject(parent), source_(new PcmSource(this)) {}
PreviewPlayer::~PreviewPlayer() { stop(); }

QAudioFormat PreviewPlayer::format(int sampleRate, int channels) {
    QAudioFormat f;
    f.setSampleRate(sampleRate);
    f.setChannelCount(channels);
    f.setSampleFormat(QAudioFormat::Int16);
    return f;
}

Status PreviewPlayer::load(const Composition& c, const audio::RenderOptions& opt) { return load(c, opt, nullptr); }

Status PreviewPlayer::load(const Composition& c, const audio::RenderOptions& opt, const exporter::SynthBackend* backend) {
    stop();
    auto buf = backend ? backend->render(c, opt) : audio::render(c, opt);
    if (!buf) return buf.error();
    loadBuffer(buf.value());
    return okStatus();
}

Status PreviewPlayer::loadStreaming(const Composition& c, const audio::RenderOptions& opt, exporter::StreamOptions so) {
    stop();
    auto s = exporter::makeSongStream(c, opt, std::move(so));
    if (!s) return s.error();
    sampleRate_ = opt.sampleRate;
    source_->setStream(s.value());
    return okStatus();
}

QByteArray PreviewPlayer::toPcm16(const audio::Buffer& b) {
    QByteArray pcm(static_cast<qsizetype>(b.samples.size() * 2), 0);
    auto* out = reinterpret_cast<qint16*>(pcm.data());
    for (std::size_t i = 0; i < b.samples.size(); ++i)
        out[i] = static_cast<qint16>(std::lround(std::clamp(double(b.samples[i]), -1.0, 1.0) * 32767.0));
    return pcm;
}

void PreviewPlayer::loadBuffer(const audio::Buffer& b) {
    stop();
    sampleRate_ = b.sampleRate;
    source_->setPcm(toPcm16(b), sampleRate_, b.channels);
}

Status PreviewPlayer::play(bool useDevice) {
    if (source_->frames() == 0) return Status::fail("playback.empty", "nothing loaded");
    source_->setPlaying(true);
    if (useDevice && !sink_) {
        QAudioDevice dev = deviceSource_ ? deviceSource_() : QMediaDevices::defaultAudioOutput();
        if (dev.isNull()) { source_->setPlaying(false); return Status::fail("playback.no_device", "no audio output device"); }
        sink_ = new QAudioSink(dev, format(sampleRate_, 2), this);
        sink_->start(source_);
        if (sink_->error() != QAudio::NoError) {
            delete sink_; sink_ = nullptr;
            source_->setPlaying(false);
            return Status::fail("playback.device_error", "audio output could not start");
        }
    }
    emit stateChanged(true);
    return okStatus();
}

void PreviewPlayer::pause() { source_->setPlaying(false); emit stateChanged(false); }

void PreviewPlayer::stop() {
    if (sink_) { sink_->stop(); delete sink_; sink_ = nullptr; }
    if (source_) { source_->setPlaying(false); source_->seekFrame(0); source_->dropQueuedPcm(); }
    emit stateChanged(false);
}

void PreviewPlayer::seek(double s) { source_->seekFrame(static_cast<qint64>(std::llround(std::max(0.0, s) * sampleRate_))); }
void PreviewPlayer::setLoop(double a, double b) { source_->setLoop(static_cast<qint64>(std::llround(a * sampleRate_)), static_cast<qint64>(std::llround(b * sampleRate_))); }
double PreviewPlayer::position() const { return double(source_->frame()) / sampleRate_; }
double PreviewPlayer::duration() const { return double(source_->frames()) / sampleRate_; }
bool PreviewPlayer::isPlaying() const { return source_->playing(); }

DeviceSmoke smokeTestDefaultOutput(int ms, const PreviewPlayer::DeviceSource& source) {
    DeviceSmoke r;
    QAudioDevice dev = source ? source() : QMediaDevices::defaultAudioOutput();
    if (dev.isNull()) { r.error = "no default audio output device"; return r; }
    r.deviceFound = true;
    r.deviceName = dev.description();
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track t; t.id = c.allocateId(); t.role = TrackRole::Piano;
    for (int i = 0; i < 4; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 240, 200, 72 + i * 2, 70});
    c.tracks.push_back(t);
    PreviewPlayer p;
    p.setDeviceSource(source);
    if (auto st = p.load(c); !st) { r.error = QString::fromStdString(st.error().message); return r; }
    auto st = p.play(true);
    if (!st) { r.error = QString::fromStdString(st.error().message); return r; }
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
    r.bytesConsumed = p.source()->frame() * 4;
    r.started = r.bytesConsumed > 0;
    p.stop();
    return r;
}

}  // namespace mg::qt
