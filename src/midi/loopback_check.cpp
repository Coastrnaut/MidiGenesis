// MG-2554 MIDI loopback check: matching and report (Qt-free).
#include "midigenesis/midi/loopback_check.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace mg::midi::loopback {

namespace {
std::uint32_t pack(int status, int d1, int d2) {
    return static_cast<std::uint32_t>(status) | (static_cast<std::uint32_t>(d1) << 8) | (static_cast<std::uint32_t>(d2) << 16);
}
}  // namespace

std::uint32_t probeNoteOn(int index) { return pack(0x90 | kChannel, index % 128, 1 + index / 128); }
std::uint32_t probeNoteOff(int index) { return pack(0x80 | kChannel, index % 128, 0); }

int probeIndexOf(std::uint32_t packed, int count) {
    const int status = static_cast<int>(packed & 0xFF), d1 = static_cast<int>((packed >> 8) & 0xFF), d2 = static_cast<int>((packed >> 16) & 0xFF);
    if (status != (0x90 | kChannel) || d2 == 0 || d1 > 127 || d2 > 127) return -1;
    const int index = (d2 - 1) * 128 + d1;
    return index < count ? index : -1;
}

Report matchLoopback(const std::vector<Probe>& probes, const std::vector<Arrival>& arrivals, std::string output,
                     std::string input, bool stopped, std::string stopReason) {
    Report r;
    r.output = std::move(output);
    r.input = std::move(input);
    r.sent = static_cast<int>(probes.size());
    r.stopped = stopped;
    r.stopReason = std::move(stopReason);
    std::vector<bool> got(probes.size(), false);
    std::vector<std::int64_t> delays;
    int highest = -1;
    for (const auto& a : arrivals) {
        const int i = probeIndexOf(a.packed, r.sent);
        if (i < 0) {
            const int status = static_cast<int>(a.packed & 0xFF), d1 = static_cast<int>((a.packed >> 8) & 0xFF);
            const bool offStatus = status == (0x80 | kChannel) || (status == (0x90 | kChannel) && ((a.packed >> 16) & 0xFF) == 0);
            const bool probeOff = offStatus && d1 < std::min(r.sent, 128);  // a test note's note-off: not counted
            if (!probeOff) ++r.other;
            continue;
        }
        if (got[i]) { ++r.duplicates; continue; }
        got[i] = true;
        ++r.received;
        if (i < highest) ++r.reordered;
        highest = std::max(highest, i);
        const std::int64_t delay = std::max<std::int64_t>(0, a.atMs - probes[i].sentMs);
        delays.push_back(delay);
        if (delay > kLateMs) ++r.late;
    }
    r.lost = r.sent - r.received;
    if (!delays.empty()) {
        std::sort(delays.begin(), delays.end());
        const auto rank = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(delays.size())));
        r.p95DelayMs = static_cast<int>(delays[std::max<std::size_t>(rank, 1) - 1]);
    }
    if (r.stopped || r.lost > 0 || r.reordered > 0 || r.sent == 0) r.verdict = Verdict::Failed;
    else if (r.late > 0) r.verdict = Verdict::Slow;
    else r.verdict = Verdict::Ok;
    return r;
}

const char* verdictText(Verdict v) {
    switch (v) {
    case Verdict::Ok: return "loopback OK";
    case Verdict::Slow: return "loopback SLOW";
    default: return "loopback FAILED";
    }
}

std::string reportText(const Report& r) {
    std::ostringstream o;
    o << "MIDI loopback check: output \"" << r.output << "\" -> input \"" << r.input << "\"\n";
    o << "sent " << r.sent << ", received " << r.received << ", lost " << r.lost << ", reordered " << r.reordered
      << ", late (over " << kLateMs << " ms) " << r.late << ", 95th-percentile delay ";
    if (r.p95DelayMs) o << *r.p95DelayMs << " ms\n";
    else o << "none\n";
    if (r.duplicates > 0) o << "duplicates " << r.duplicates << "\n";
    if (r.other > 0) o << "other messages " << r.other << " (not test notes)\n";
    if (r.received == 0 && r.sent > 0) o << "input \"" << r.input << "\" received none of the test notes\n";
    if (r.stopped) o << "stopped: " << r.stopReason << "\n";
    o << verdictText(r.verdict) << "\n";
    return o.str();
}

}  // namespace mg::midi::loopback
