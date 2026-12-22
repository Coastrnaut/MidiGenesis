#pragma once
// MG-2215 test helper: an input stream that delivers a prefix (optionally in slow pieces), then blocks without end of
// input until release() is called, then reports end of input. A blocked reader therefore never sees end of input
// during the test, as with a producer that stalls with the pipe open. Instances are made with make() and never freed:
// a reader thread given up on a timeout may still hold them.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <istream>
#include <streambuf>
#include <string>
#include <thread>

namespace mgtest {

class StalledBuf : public std::streambuf {
public:
    StalledBuf(std::string prefix, std::size_t piece, std::chrono::milliseconds gap)
        : data_(std::move(prefix)), piece_(piece == 0 ? data_.size() : piece), gap_(gap) {}
    void release() { released_ = true; }

protected:
    int_type underflow() override {
        if (pos_ < data_.size()) {
            if (pos_ > 0 && gap_.count() > 0) std::this_thread::sleep_for(gap_);
            const std::size_t n = std::min(piece_ == 0 ? data_.size() : piece_, data_.size() - pos_);
            char* p = data_.data() + pos_;
            setg(p, p, p + n);
            pos_ += n;
            return traits_type::to_int_type(*p);
        }
        while (!released_) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        return traits_type::eof();
    }

private:
    std::string data_;
    std::size_t piece_;
    std::chrono::milliseconds gap_;
    std::size_t pos_ = 0;
    std::atomic<bool> released_{false};
};

struct Stalled {
    StalledBuf* buf;
    std::istream* in;
    void release() { buf->release(); }
};

// Never freed (see the header comment).
inline Stalled makeStalled(std::string prefix, std::size_t piece = 0, std::chrono::milliseconds gap = std::chrono::milliseconds(0)) {
    auto* b = new StalledBuf(std::move(prefix), piece, gap);
    return {b, new std::istream(b)};
}

}  // namespace mgtest
