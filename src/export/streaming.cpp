// MG-519 streaming preview: chunked worker rendering with a bounded queue and a non-blocking reader.
#include "midigenesis/export/streaming.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mg::exporter {

ChunkStream::ChunkStream(RangeRenderer render, std::size_t totalFrames, int sampleRate, int channels, StreamOptions opt)
    : render_(std::move(render)), total_(totalFrames), sampleRate_(sampleRate), channels_(std::max(1, channels)), opt_(std::move(opt)) {
    opt_.chunksAhead = std::max(1, opt_.chunksAhead);
    chunkFrames_ = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(std::max(0.01, opt_.chunkSeconds) * sampleRate_)));
}

ChunkStream::~ChunkStream() { cancel(); }

void ChunkStream::cancel() {
    std::thread t;
    {
        std::lock_guard lk(mu_);
        if (!stop_) stats_.cancelled = true;
        stop_ = true;
        ++generation_;
        ready_.clear();
        t = std::move(thread_);
    }
    cv_.notify_all();
    if (t.joinable()) t.join();
}

void ChunkStream::start(std::size_t fromFrame) {
    cancel();
    std::lock_guard lk(mu_);
    pos_ = std::min(fromFrame, total_);
    stop_ = false;
    workerDone_ = false;
    firstReady_ = false;
    stats_.cancelled = false;
    stats_.finished = false;
    stats_.error.clear();
    stats_.firstChunkMs = -1.0;
    started_ = std::chrono::steady_clock::now();
    const std::uint64_t gen = ++generation_;
    thread_ = std::thread([this, from = pos_, gen] { worker(from, gen); });
}

std::size_t ChunkStream::bufferedFramesLocked() const {
    std::size_t n = 0;
    for (const auto& c : ready_) n += c.samples.size() / std::size_t(channels_);
    return n;
}

void ChunkStream::worker(std::size_t next, std::uint64_t gen) {
    while (true) {
        {
            std::unique_lock lk(mu_);
            // Bounded: wait while chunksAhead chunks are queued ahead of the reader.
            cv_.wait(lk, [&] { return stop_ || generation_ != gen || ready_.size() < std::size_t(opt_.chunksAhead); });
            if (stop_ || generation_ != gen) break;
            if (next >= total_) {
                stats_.finished = true;
                break;
            }
        }
        if (opt_.beforeChunk) opt_.beforeChunk(next);
        const std::size_t n = std::min(chunkFrames_, total_ - next);
        auto r = render_(next, n);
        std::unique_lock lk(mu_);
        if (stop_ || generation_ != gen) break;
        if (!r) {
            stats_.error = r.error().code;
            break;
        }
        Chunk ch{next, std::move(r.value().samples)};
        ch.samples.resize(n * std::size_t(channels_), 0.0f);
        ready_.push_back(std::move(ch));
        next += n;
        ++stats_.chunksRendered;
        if (!firstReady_) {
            firstReady_ = true;
            stats_.firstChunkMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started_).count();
        }
        stats_.peakBufferedFrames = std::max(stats_.peakBufferedFrames, bufferedFramesLocked());
        const bool done = next >= total_;
        if (done) stats_.finished = true;
        lk.unlock();
        cv_.notify_all();
        if (done) break;
    }
    std::lock_guard lk(mu_);
    if (generation_ == gen) workerDone_ = true;
    cv_.notify_all();
}

ReadResult ChunkStream::read(float* out, std::size_t frames) {
    ReadResult res;
    const std::size_t ch = std::size_t(channels_);
    std::size_t written = 0;
    {
        std::lock_guard lk(mu_);
        while (written < frames) {
            if (pos_ >= total_ || (!stats_.error.empty() && ready_.empty())) {
                res.ended = true;
                break;
            }
            while (!ready_.empty() && ready_.front().first + ready_.front().samples.size() / ch <= pos_) ready_.pop_front();
            if (ready_.empty() || ready_.front().first > pos_) {
                const std::size_t missing = frames - written;
                if (!stop_ || !ready_.empty()) {
                    if (firstReady_) {
                        ++stats_.underruns;
                        stats_.underrunFrames += missing;
                    } else {
                        stats_.startupFrames += missing;
                    }
                }
                break;
            }
            const Chunk& c = ready_.front();
            const std::size_t offset = pos_ - c.first;
            const std::size_t n = std::min(frames - written, c.samples.size() / ch - offset);
            std::memcpy(out + written * ch, c.samples.data() + offset * ch, n * ch * sizeof(float));
            written += n;
            pos_ += n;
        }
        stats_.framesRead += written;
    }
    if (written < frames) std::memset(out + written * ch, 0, (frames - written) * ch * sizeof(float));
    res.audioFrames = written;
    cv_.notify_all();  // space freed for the worker
    return res;
}

std::size_t ChunkStream::position() const {
    std::lock_guard lk(mu_);
    return pos_;
}

bool ChunkStream::running() const {
    std::lock_guard lk(mu_);
    return !stop_ && !workerDone_;
}

StreamStats ChunkStream::stats() const {
    std::lock_guard lk(mu_);
    return stats_;
}

bool ChunkStream::waitFor(const std::function<bool(const StreamStats&)>& pred, int timeoutMs) const {
    std::unique_lock lk(mu_);
    return cv_.wait_for(lk, std::chrono::milliseconds(timeoutMs), [&] { return pred(stats_); });
}

Result<std::shared_ptr<ChunkStream>> makeSongStream(const Composition& c, const audio::RenderOptions& opt, StreamOptions so) {
    auto frames = audio::renderFrames(c, opt);
    if (!frames) return frames.error();
    auto song = std::make_shared<const Composition>(c);
    auto renderer = [song, opt](std::size_t first, std::size_t count) { return audio::renderRegion(*song, opt, first, count); };
    return std::make_shared<ChunkStream>(std::move(renderer), frames.value(), opt.sampleRate, 2, std::move(so));
}

}  // namespace mg::exporter
