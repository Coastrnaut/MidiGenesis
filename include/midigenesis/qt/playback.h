#pragma once
// Preview playback transport (MG-099): renders with the offline synth and streams PCM through Qt Multimedia.
// Transport logic is testable without a device; a separate smoke test touches the real default output.
#include <QAudioDevice>
#include <QAudioFormat>
#include <QIODevice>
#include <QObject>
#include <functional>
#include <memory>

#include "midigenesis/export/audio.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/streaming.h"

class QAudioSink;

namespace mg::qt {

class PcmSource : public QIODevice {
    Q_OBJECT
public:
    explicit PcmSource(QObject* parent = nullptr);
    void setPcm(QByteArray pcm, int sampleRate, int channels);
    void setPlaying(bool p);
    bool playing() const { return playing_; }
    void seekFrame(qint64 frame);
    qint64 frame() const { return frame_; }
    void setLoop(qint64 startFrame, qint64 endFrame);  // end <= start disables looping
    // MG-1425: holds `pcm` (same channels and sample rate) and plays it from the first sample after the next wrap from the
    // loop end to the loop start; earlier samples stay the current material and playback never stops. A newer queue
    // replaces an older one; setPcm drops it. Refused (false) when not looping, streaming, empty or not whole frames.
    bool queuePcmAtLoopStart(QByteArray pcm);
    bool hasQueuedPcm() const { return !queued_.isEmpty(); }
    int swapsApplied() const { return swaps_; }
    void dropQueuedPcm() { queued_.clear(); }
    qint64 frames() const;
    const QByteArray& pcm() const { return pcm_; }  // MG-517: the exact 16-bit samples being played (master meter)
    int channels() const { return channels_; }
    int sampleRate() const { return sampleRate_; }
    // MG-519 streaming mode: audio comes from a chunked worker stream instead of a whole PCM buffer. Play starts
    // the worker, seek restarts it (or cancels it while not playing), setPcm drops it; reads never block.
    void setStream(std::shared_ptr<exporter::ChunkStream> stream);
    bool streaming() const { return stream_ != nullptr; }
    const std::shared_ptr<exporter::ChunkStream>& stream() const { return stream_; }
    bool atEnd() const override;
    qint64 bytesAvailable() const override;

protected:
    qint64 readData(char* data, qint64 maxlen) override;
    qint64 writeData(const char*, qint64) override { return -1; }

private:
    QByteArray pcm_;
    int channels_ = 2, sampleRate_ = 44100;
    qint64 frame_ = 0, loopStart_ = 0, loopEnd_ = 0;
    QByteArray queued_;
    int swaps_ = 0;
    bool playing_ = false;
    std::shared_ptr<exporter::ChunkStream> stream_;
    std::vector<float> scratch_;
    qint64 readStream(char* data, qint64 want);
};

class PreviewPlayer : public QObject {
    Q_OBJECT
public:
    explicit PreviewPlayer(QObject* parent = nullptr);
    ~PreviewPlayer() override;
    Status load(const Composition& c, const audio::RenderOptions& opt = {});
    // MG-294: renders with the given backend (nullptr = original oscillator), e.g. a run-time loaded FluidSynth.
    Status load(const Composition& c, const audio::RenderOptions& opt, const exporter::SynthBackend* backend);
    // MG-518: loads already rendered audio (e.g. from the render cache) without rendering.
    void loadBuffer(const audio::Buffer& b);
    // The 16-bit interleaved samples that loadBuffer plays (MG-1425: also used to queue a loop swap).
    static QByteArray toPcm16(const audio::Buffer& b);
    // MG-519: sets up a chunked worker stream of the original oscillator (no whole render). Errors: renderFrames'.
    Status loadStreaming(const Composition& c, const audio::RenderOptions& opt = {}, exporter::StreamOptions so = {});
    // useDevice=false keeps playback purely logical (tests, headless); true streams to the default output.
    Status play(bool useDevice = false);
    void pause();
    void stop();                       // stops output and resets to the start; nothing keeps sounding
    void seek(double seconds);
    void setLoop(double startSeconds, double endSeconds);
    double position() const;
    double duration() const;
    bool isPlaying() const;
    PcmSource* source() { return source_; }
    static QAudioFormat format(int sampleRate, int channels);
    // MG-5336: how play(true) finds the output device; empty = the system's default output. Tests plant a missing device.
    using DeviceSource = std::function<QAudioDevice()>;
    void setDeviceSource(DeviceSource source) { deviceSource_ = std::move(source); }
    const DeviceSource& deviceSource() const { return deviceSource_; }

signals:
    void stateChanged(bool playing);

private:
    PcmSource* source_ = nullptr;
    QAudioSink* sink_ = nullptr;
    DeviceSource deviceSource_;
    int sampleRate_ = 44100;
};

struct DeviceSmoke { bool deviceFound = false; bool started = false; QString deviceName; QString error; qint64 bytesConsumed = 0; };
// Plays a short rendered phrase on the default output for `ms` milliseconds (no human audibility check).
// The device is found through `source` when one is given (MG-5336), else it is the system's default output.
DeviceSmoke smokeTestDefaultOutput(int ms = 400, const PreviewPlayer::DeviceSource& source = {});

}  // namespace mg::qt
