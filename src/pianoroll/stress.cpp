// Layered piano roll large-score stress fixture (MG-430). Qt-free, deterministic.
#include "midigenesis/pianoroll/stress.h"

#include <algorithm>
#include <array>

namespace mg::roll {

namespace {
struct Lcg {
    std::uint64_t s;
    std::uint64_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return s >> 17;
    }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

struct Spec {
    const char* name;
    TrackRole role;
    int channel;
    int program;
    int lowPitch, highPitch;
    int weightPercent;
    Tick minLen, maxLen;  // in sixteenths
};

// Weights sum to 100.
constexpr std::array<Spec, 7> kTracks = {{
    {"Drums", TrackRole::Drums, kPercussionChannel, 0, 35, 59, 30, 1, 1},
    {"Bass", TrackRole::Bass, 1, 33, 28, 52, 8, 2, 8},
    {"Piano", TrackRole::Piano, 2, 0, 48, 84, 20, 2, 8},
    {"Lead", TrackRole::Lead, 3, 81, 60, 96, 10, 1, 6},
    {"Pad", TrackRole::Pad, 4, 89, 48, 79, 5, 8, 32},
    {"Strings", TrackRole::Strings, 5, 48, 43, 88, 12, 4, 16},
    {"Arpeggio", TrackRole::Arpeggio, 6, 46, 55, 91, 15, 1, 2},
}};
}  // namespace

Composition stressSong(std::uint64_t seed, std::size_t notes, int bars) {
    Lcg rng{seed * 0x9E3779B97F4A7C15ULL + 1};
    Composition c;
    c.title = "MG-430 stress fixture";
    c.seed = seed;
    const Tick sixteenth = c.timeMap.ppq() / 4;
    const Tick songEnd = Tick(bars) * 4 * c.timeMap.ppq();
    const std::int64_t slots = songEnd / sixteenth;
    std::size_t assigned = 0;
    for (std::size_t ti = 0; ti < kTracks.size(); ++ti) {
        const Spec& sp = kTracks[ti];
        Track t;
        t.id = c.allocateId();
        t.name = sp.name;
        t.role = sp.role;
        t.channel = sp.channel;
        t.program = sp.program;
        const std::size_t count = ti + 1 == kTracks.size() ? notes - assigned : notes * std::size_t(sp.weightPercent) / 100;
        assigned += count;
        t.notes.reserve(count);
        std::size_t made = 0;
        if (sp.role == TrackRole::Pad) {  // a few whole-song pedal notes stress the longest-note bound
            for (int k = 0; k < 3 && made < count; ++k, ++made) {
                Note n;
                n.id = c.allocateId();
                n.start = 0;
                n.duration = songEnd;
                n.pitch = sp.lowPitch + 7 * k;
                n.velocity = 60;
                t.notes.push_back(n);
            }
        }
        for (; made < count; ++made) {
            Note n;
            n.id = c.allocateId();
            const Tick len = sixteenth * rng.range(sp.minLen, sp.maxLen);
            n.start = std::min<Tick>(sixteenth * rng.range(0, slots - 1), songEnd - len);
            n.duration = len;
            n.pitch = int(rng.range(sp.lowPitch, sp.highPitch));
            n.velocity = int(rng.range(40, 120));
            t.notes.push_back(n);
        }
        std::sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) {
            return a.start != b.start ? a.start < b.start : a.pitch != b.pitch ? a.pitch < b.pitch : a.id < b.id;
        });
        c.tracks.push_back(std::move(t));
    }
    return c;
}

}  // namespace mg::roll
