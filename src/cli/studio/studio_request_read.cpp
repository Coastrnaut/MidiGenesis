// MG-2215: bounded standard-input request read (see studio_request_read.h).
#include "studio_request_read.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <istream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace mg::studio {

namespace {

std::atomic<bool> gAbandoned{false};

struct ReadState {
    std::mutex m;
    std::condition_variable cv;
    bool done = false;
    std::string text;
};

constexpr std::size_t kChunk = 64u * 1024u;

}  // namespace

RequestRead readBoundedRequest(std::istream& in, std::size_t maxBytes, std::chrono::milliseconds limit) {
    auto state = std::make_shared<ReadState>();
    const std::size_t cap = maxBytes + 1;
    std::istream* stream = &in;
    // The worker owns a reference to the state, so a reader left blocked after a timeout never touches freed memory.
    std::thread worker([state, stream, cap] {
        std::string got;
        std::vector<char> buf(kChunk);
        while (got.size() < cap) {
            const std::size_t want = std::min(kChunk, cap - got.size());
            // One byte at a time would be slow; read() blocks until `want` bytes or end of input, so ask for the
            // smaller of a chunk and what is still allowed. readsome() is not used: it returns 0 on pipes.
            stream->read(buf.data(), static_cast<std::streamsize>(want));
            const std::streamsize n = stream->gcount();
            if (n > 0) got.append(buf.data(), static_cast<std::size_t>(n));
            if (!*stream) break;  // end of input or a read error
        }
        std::lock_guard<std::mutex> lock(state->m);
        state->text = std::move(got);
        state->done = true;
        state->cv.notify_all();
    });
    std::unique_lock<std::mutex> lock(state->m);
    const bool finished = state->cv.wait_for(lock, limit, [&] { return state->done; });
    RequestRead r;
    if (!finished) {
        lock.unlock();
        worker.detach();
        gAbandoned = true;
        r.outcome = RequestReadOutcome::timeout;
        return r;
    }
    lock.unlock();
    worker.join();
    if (state->text.size() > maxBytes) {
        r.outcome = RequestReadOutcome::oversize;
        return r;
    }
    r.text = std::move(state->text);
    return r;
}

RequestRead readBoundedRequest(std::istream& in, std::size_t maxBytes) {
    return readBoundedRequest(in, maxBytes, std::chrono::seconds(kRequestReadSeconds));
}

bool requestReaderAbandoned() { return gAbandoned.load(); }

}  // namespace mg::studio
