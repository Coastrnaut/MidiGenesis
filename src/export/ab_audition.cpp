// A/B playback plan (MG-500). See include/midigenesis/export/ab_audition.h.
#include "midigenesis/export/ab_audition.h"

#include <algorithm>
#include <cstdio>
#include <map>

namespace mg::exporter {

namespace {
std::string name(const Track& t) { return t.name.empty() ? "track " + std::to_string(t.id) : t.name; }
std::string flag(bool b) { return b ? "on" : "off"; }
std::string ccText(int v) { return v < 0 ? std::string("none") : std::to_string(v); }

double endSeconds(const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.start + n.duration);
    return c.timeMap.tickToSeconds(end);
}
}  // namespace

const char* abSideName(AbSide s) { return s == AbSide::A ? "A" : "B"; }

AbPair prepareAbPair(const Composition& original, const Composition& candidate, const PreviewMix& mix, const std::string& idA,
                     const std::string& idB) {
    AbPair p;
    Composition b = candidate;
    std::map<StableId, const Track*> a;
    for (const auto& t : original.tracks) a[t.id] = &t;
    for (auto& t : b.tracks) {
        auto it = a.find(t.id);
        if (it == a.end()) {
            p.onlyInB.push_back(name(t) + ": only in B, played with its own settings");
            continue;
        }
        const Track& o = *it->second;
        const std::string n = name(t);
        if (t.channel != o.channel) p.aligned.push_back(n + ": channel " + std::to_string(t.channel) + " -> " + std::to_string(o.channel) + " (A's)");
        if (t.program != o.program) p.aligned.push_back(n + ": program " + std::to_string(t.program) + " -> " + std::to_string(o.program) + " (A's)");
        if (t.muted != o.muted) p.aligned.push_back(n + ": mute " + flag(t.muted) + " -> " + flag(o.muted) + " (A's)");
        if (t.solo != o.solo) p.aligned.push_back(n + ": solo " + flag(t.solo) + " -> " + flag(o.solo) + " (A's)");
        t.channel = o.channel;
        t.program = o.program;
        t.muted = o.muted;
        t.solo = o.solo;
        const int va = midiVolumeOf(o), vb = midiVolumeOf(t), pa = midiPanOf(o), pb = midiPanOf(t);
        if (va != vb) p.aligned.push_back(n + ": volume " + ccText(vb) + " -> " + ccText(va) + " (A's)");
        if (pa != pb) p.aligned.push_back(n + ": pan " + ccText(pb) + " -> " + ccText(pa) + " (A's)");
        // Controllers are track content: copy A's tick-0 volume and pan directly (no lock check on a render copy).
        auto setCc = [&t](int cc, int value) {
            auto& ev = t.controls;
            ev.erase(std::remove_if(ev.begin(), ev.end(),
                                    [cc](const ControlEvent& e) { return e.type == ControlType::ControlChange && e.a == cc && e.tick == 0; }),
                     ev.end());
            if (value >= 0) ev.insert(ev.begin(), ControlEvent{0, ControlType::ControlChange, cc, value});
        };
        if (va != vb) setCc(kCcVolume, va);
        if (pa != pb) setCc(kCcPan, pa);
    }
    p.a = applyPreviewMix(original, mix);
    p.b = applyPreviewMix(b, mix);
    const std::string mk = mix.key();
    p.keyA = "ab|A|" + idA + "|" + mk;
    p.keyB = "ab|B|" + idB + "|" + mk;
    return p;
}

AbSwitch planAbSwitch(const Composition& from, const Composition& to, double positionSeconds, bool playing, AbSide target) {
    AbSwitch s;
    const Tick tick = from.timeMap.secondsToTick(std::max(0.0, positionSeconds));
    s.toSeconds = std::clamp(to.timeMap.tickToSeconds(tick), 0.0, std::max(0.0, endSeconds(to)));
    s.resume = playing;
    const auto pos = to.timeMap.positionAtSeconds(s.toSeconds);
    s.text = std::string("Switched to ") + abSideName(target) + " at bar " + std::to_string(pos.bar + 1) + " beat " + std::to_string(pos.beat + 1) +
             (playing ? " (playing)" : " (paused)");
    return s;
}

}  // namespace mg::exporter
