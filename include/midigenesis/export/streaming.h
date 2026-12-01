#pragma once
// MG-519 streaming preview (Qt-free). Long songs are rendered in chunks on a worker thread into a bounded queue; the
// audio pull reads without ever blocking on the render: missing audio is served as silence and reported (startup
// wait before the first chunk, underruns after it), and the playhead does not advance over silence. Cancellation
// stops the worker within one chunk render. The original oscillator renders any frame range exactly
// (audio::renderRegion), so the streamed samples equal the whole render. Other backends (FluidSynth) render whole
// songs only and keep the cached synchronous path (MG-518). No persistence, no network.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

struct StreamOptions {
    double chunkSeconds = 2.0;
    int chunksAhead = 4;  // chunks rendered ahead of the read position (memory bound)
    // Test hook, called on the worker before each chunk render with the chunk's first frame (e.g. to throttle).
    std::function<void(std::size_t firstFrame)> beforeChunk;
};

struct StreamStats {
    double firstChunkMs = -1.0;       // start() to first chunk ready (monotonic clock); -1 until then
    std::size_t chunksRendered = 0;
    std::size_t startupFrames = 0;    // silent frames served before the first chunk was ready
    std::size_t underruns = 0;        // reads after the first chunk that found no audio
    std::size_t underrunFrames = 0;   // silent frames served by those reads
    std::size_t peakBufferedFrames = 0;
    std::size_t framesRead = 0;       // audio frames delivered
    bool finished = false;            // every frame was rendered
    bool cancelled = false;
    std::string error;                // render error code (the stream then ends)
};

struct ReadResult {
    std::size_t audioFrames = 0;  // frames of real audio written (the rest of the request is silence)
    bool ended = false;           // the read position reached the end (or an error ended the stream)
};

class ChunkStream {
public:
    using RangeRenderer = std::function<Result<audio::Buffer>(std::size_t firstFrame, std::size_t frameCount)>;
    ChunkStream(RangeRenderer render, std::size_t totalFrames, int sampleRate, int channels, StreamOptions opt = {});
    ~ChunkStream();
    ChunkStream(const ChunkStream&) = delete;
    ChunkStream& operator=(const ChunkStream&) = delete;

    void start(std::size_t fromFrame);  // (re)starts the worker at fromFrame; earlier chunks are discarded
    void cancel();                      // stops and joins the worker; later reads are silence
    // Never blocks on the render: copies ready audio, fills the rest of `frames` with silence.
    ReadResult read(float* interleaved, std::size_t frames);
    std::size_t position() const;
    std::size_t totalFrames() const { return total_; }
    int sampleRate() const { return sampleRate_; }
    int channels() const { return channels_; }
    std::size_t chunkFrames() const { return chunkFrames_; }
    std::size_t maxBufferedFrames() const { return (std::size_t(opt_.chunksAhead) + 1) * chunkFrames_; }
    bool running() const;
    StreamStats stats() const;
    // Waits (test/diagnostic helper, never used by the audio pull) until pred(stats) or the timeout.
    bool waitFor(const std::function<bool(const StreamStats&)>& pred, int timeoutMs) const;

private:
    struct Chunk { std::size_t first; std::vector<float> samples; };
    void worker(std::size_t from, std::uint64_t generation);
    std::size_t bufferedFramesLocked() const;

    RangeRenderer render_;
    std::size_t total_;
    int sampleRate_, channels_;
    StreamOptions opt_;
    std::size_t chunkFrames_;
    mutable std::mutex mu_;
    mutable std::condition_variable cv_;
    std::deque<Chunk> ready_;
    std::size_t pos_ = 0;
    std::uint64_t generation_ = 0;
    bool stop_ = true;
    bool workerDone_ = true;
    bool firstReady_ = false;
    StreamStats stats_;
    std::chrono::steady_clock::time_point started_{};
    std::thread thread_;
};

// The song stream of the original oscillator (the composition is copied into the renderer).
// Errors (from the frame count): audio.bad_rate, audio.too_long.
Result<std::shared_ptr<ChunkStream>> makeSongStream(const Composition& c, const audio::RenderOptions& opt, StreamOptions so = {});

}  // namespace mg::exporter
