#include "midigenesis/midi/output_schedule.h"

#include <algorithm>

#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/live.h"

namespace mg::midi::output {

namespace {
struct Entry {
    double seconds;
    int order;  // 0 program, 1 controls, 2 note off, 3 note on
    std::uint32_t packed;
};
}  // namespace

std::vector<TimedMessage> scheduleComposition(const Composition& c, double fromSeconds) {
    const auto audible = edit::audibleTracks(c);
    std::vector<Entry> all;
    for (const auto& t : c.tracks) {
        if (std::find(audible.begin(), audible.end(), t.id) == audible.end()) continue;
        const int ch = std::clamp(t.channel, 0, 15);
        all.push_back({0.0, 0, live::packShort(0xC0 | ch, std::clamp(t.program, 0, 127), 0)});
        for (const auto& e : t.controls) {
            const double s = c.timeMap.tickToSeconds(e.tick);
            switch (e.type) {
                case ControlType::ProgramChange: all.push_back({s, 0, live::packShort(0xC0 | ch, e.a & 0x7F, 0)}); break;
                case ControlType::ControlChange: all.push_back({s, 1, live::packShort(0xB0 | ch, e.a & 0x7F, e.b & 0x7F)}); break;
                case ControlType::ChannelPressure: all.push_back({s, 1, live::packShort(0xD0 | ch, e.b & 0x7F, 0)}); break;
                case ControlType::PolyPressure: all.push_back({s, 1, live::packShort(0xA0 | ch, e.a & 0x7F, e.b & 0x7F)}); break;
                case ControlType::PitchBend: {
                    const int v = std::clamp(e.b, -8192, 8191) + 8192;
                    all.push_back({s, 1, live::packShort(0xE0 | ch, v & 0x7F, (v >> 7) & 0x7F)});
                    break;
                }
            }
        }
        for (const auto& n : t.notes) {
            const int p = std::clamp(n.pitch, 0, 127);
            all.push_back({c.timeMap.tickToSeconds(n.start), 3, live::packShort(0x90 | ch, p, std::clamp(n.velocity, 1, 127))});
            all.push_back({c.timeMap.tickToSeconds(n.end()), 2, live::packShort(0x80 | ch, p, 0)});
        }
    }
    std::stable_sort(all.begin(), all.end(), [](const Entry& a, const Entry& b) { return a.seconds != b.seconds ? a.seconds < b.seconds : a.order < b.order; });
    std::vector<TimedMessage> out;
    out.reserve(all.size());
    for (const auto& e : all) {
        if (e.order == 3 && e.seconds < fromSeconds) continue;  // notes before the start point are not struck
        if (e.order == 2 && e.seconds <= fromSeconds) continue;
        out.push_back({std::max(0.0, e.seconds - fromSeconds), e.packed});
    }
    return out;
}

std::vector<TimedMessage> scheduleLoopPass(const Composition& c, double loopStart, double loopEnd) {
    std::vector<TimedMessage> out;
    if (!(loopEnd - loopStart >= 0.001)) return out;
    const double length = loopEnd - loopStart;
    const auto audible = edit::audibleTracks(c);
    std::vector<Entry> all;
    auto inRegion = [&](double s) { return s >= loopStart && s < loopEnd; };
    for (const auto& t : c.tracks) {
        if (std::find(audible.begin(), audible.end(), t.id) == audible.end()) continue;
        const int ch = std::clamp(t.channel, 0, 15);
        all.push_back({0.0, 0, live::packShort(0xC0 | ch, std::clamp(t.program, 0, 127), 0)});
        for (const auto& e : t.controls) {
            const double s = c.timeMap.tickToSeconds(e.tick);
            if (!inRegion(s)) continue;
            const double at = s - loopStart;
            switch (e.type) {
                case ControlType::ProgramChange: all.push_back({at, 0, live::packShort(0xC0 | ch, e.a & 0x7F, 0)}); break;
                case ControlType::ControlChange: all.push_back({at, 1, live::packShort(0xB0 | ch, e.a & 0x7F, e.b & 0x7F)}); break;
                case ControlType::ChannelPressure: all.push_back({at, 1, live::packShort(0xD0 | ch, e.b & 0x7F, 0)}); break;
                case ControlType::PolyPressure: all.push_back({at, 1, live::packShort(0xA0 | ch, e.a & 0x7F, e.b & 0x7F)}); break;
                case ControlType::PitchBend: {
                    const int v = std::clamp(e.b, -8192, 8191) + 8192;
                    all.push_back({at, 1, live::packShort(0xE0 | ch, v & 0x7F, (v >> 7) & 0x7F)});
                    break;
                }
            }
        }
        for (const auto& n : t.notes) {
            const double s = c.timeMap.tickToSeconds(n.start);
            if (!inRegion(s)) continue;
            const int p = std::clamp(n.pitch, 0, 127);
            const double off = std::min(c.timeMap.tickToSeconds(n.end()), loopEnd);
            all.push_back({s - loopStart, 3, live::packShort(0x90 | ch, p, std::clamp(n.velocity, 1, 127))});
            all.push_back({std::min(off - loopStart, length), 2, live::packShort(0x80 | ch, p, 0)});
        }
    }
    std::stable_sort(all.begin(), all.end(), [](const Entry& a, const Entry& b) { return a.seconds != b.seconds ? a.seconds < b.seconds : a.order < b.order; });
    out.reserve(all.size());
    for (const auto& e : all) out.push_back({e.seconds, e.packed});
    return out;
}

std::vector<std::uint32_t> safeResetMessages(const std::vector<std::pair<int, int>>& sounding) {
    std::vector<std::uint32_t> out;
    for (const auto& [ch, pitch] : sounding) out.push_back(live::packShort(0x80 | (ch & 0x0F), pitch & 0x7F, 0));
    for (int ch = 0; ch < 16; ++ch) {
        out.push_back(live::packShort(0xB0 | ch, 64, 0));   // sustain off
        out.push_back(live::packShort(0xB0 | ch, 120, 0));  // All Sound Off
        out.push_back(live::packShort(0xB0 | ch, 121, 0));  // Reset All Controllers
        out.push_back(live::packShort(0xB0 | ch, 123, 0));  // All Notes Off
    }
    return out;
}

}  // namespace mg::midi::output
