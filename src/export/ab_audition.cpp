// A/B playback plan (MG-500). See include/midigenesis/export/ab_audition.h.
#include "midigenesis/export/ab_audition.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

#include "midigenesis/core/platform.h"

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

std::vector<std::string> abRenderLabels(const AbPair& pair) {
    const std::size_t n = pair.aligned.size();
    std::string b = "B (candidate): aligned render, ";
    b += n == 0 ? std::string("no setting changed") : std::to_string(n) + (n == 1 ? " setting" : " settings") + " changed to A's";
    return {"A (original): raw render, its own settings", b};
}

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

// ---------------- MG-1381 elapsed-time switch ----------------

const char* abAlignmentName(AbAlignment a) { return a == AbAlignment::ElapsedTime ? "same elapsed time" : "same bar and beat"; }

AbSwitch planElapsedSwitch(const Composition& to, double positionSeconds, bool playing, AbSide target, double originSeconds, double loopStart,
                           double loopEnd) {
    AbSwitch s;
    s.resume = playing;
    s.toSeconds = std::max(0.0, positionSeconds);
    std::string limit;
    if (const double end = endSeconds(to); s.toSeconds > end) {
        s.toSeconds = end;
        limit = std::string("; moved to the end of ") + abSideName(target);
    }
    if (s.toSeconds < originSeconds) {
        s.toSeconds = originSeconds;
        limit = "; moved to the start bar";
    }
    if (loopEnd > loopStart && (s.toSeconds < loopStart || s.toSeconds >= loopEnd)) {
        s.toSeconds = loopStart;
        limit = "; moved to the start of the loop";
    }
    const auto pos = to.timeMap.positionAtSeconds(s.toSeconds);
    char seconds[32];
    std::snprintf(seconds, sizeof seconds, "%.1f", s.toSeconds);
    s.text = std::string("Switched to ") + abSideName(target) + " at " + seconds + " s, bar " + std::to_string(pos.bar + 1) + " beat " +
             std::to_string(pos.beat + 1) + (playing ? " (playing)" : " (paused)") + limit;
    return s;
}

// ---------------- MG-1072 aligned audition ----------------

namespace {
Error alignFail(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool planMatches(const AlignedAudition& plan, const std::vector<const Composition*>& variants) {
    const auto n = variants.size();
    if (n < 2 || n > static_cast<std::size_t>(kMaxAlignedVariants) || plan.originTick.size() != n || plan.originSeconds.size() != n) return false;
    for (const auto* v : variants)
        if (!v) return false;
    return true;
}

// Notes of variant `index` sounding at `tick`: origin <= start <= tick < end; sorted (channel, pitch), unique.
std::vector<NoteRelease> sounding(const Composition& c, int index, Tick origin, Tick tick) {
    std::set<std::pair<int, int>> keys;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start >= origin && n.start <= tick && tick < n.end()) keys.insert({t.channel, n.pitch});
    std::vector<NoteRelease> out;
    for (const auto& [ch, pitch] : keys) out.push_back(NoteRelease{index, ch, pitch});
    return out;
}

Tick tickAt(const Composition& c, double seconds) { return c.timeMap.secondsToTick(std::max(0.0, seconds)); }
}  // namespace

Result<AlignedAudition> planAlignedAudition(const std::vector<const Composition*>& variants, int bar) {
    if (variants.size() < 2 || variants.size() > static_cast<std::size_t>(kMaxAlignedVariants))
        return alignFail("ab.align.count", "choose 2 to 8 variants to audition");
    for (const auto* v : variants)
        if (!v) return alignFail("ab.align.count", "a variant to audition is missing");
    if (bar < 1) return alignFail("ab.align.bar", "the start bar is 1 or later");
    AlignedAudition plan;
    plan.bar = bar;
    for (std::size_t i = 0; i < variants.size(); ++i) {
        const Composition& c = *variants[i];
        const Tick origin = c.timeMap.barToTick(bar - 1);
        Tick end = 0;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) end = std::max(end, n.end());
        if (origin >= end)
            return alignFail("ab.align.bar", "bar " + std::to_string(bar) + " is after the end of variant " + std::to_string(i + 1));
        plan.originTick.push_back(origin);
        plan.originSeconds.push_back(c.timeMap.tickToSeconds(origin));
    }
    return plan;
}

Result<AlignedSwitch> planAlignedSwitch(const AlignedAudition& plan, const std::vector<const Composition*>& variants, int from, int to,
                                        double positionSeconds, bool playing) {
    const int n = static_cast<int>(variants.size());
    if (!planMatches(plan, variants) || from < 0 || from >= n || to < 0 || to >= n)
        return alignFail("ab.align.index", "the variant to switch is not part of this audition");
    const Composition& a = *variants[static_cast<std::size_t>(from)];
    const Composition& b = *variants[static_cast<std::size_t>(to)];
    AlignedSwitch s;
    s.resume = playing;
    if (from == to) {
        s.toSeconds = std::max(positionSeconds, plan.originSeconds[static_cast<std::size_t>(to)]);
    } else {
        const AbSwitch base = planAbSwitch(a, b, positionSeconds, playing, AbSide::B);
        s.toSeconds = std::max(base.toSeconds, plan.originSeconds[static_cast<std::size_t>(to)]);
        s.release = sounding(a, from, plan.originTick[static_cast<std::size_t>(from)], tickAt(a, positionSeconds));
    }
    const auto pos = b.timeMap.positionAtSeconds(s.toSeconds);
    s.text = "Switched to variant " + std::to_string(to + 1) + " at bar " + std::to_string(pos.bar + 1) + " beat " + std::to_string(pos.beat + 1) +
             (playing ? " (playing)" : " (paused)");
    return s;
}

Result<AlignedStop> planAlignedStop(const AlignedAudition& plan, const std::vector<const Composition*>& variants, int current,
                                    double positionSeconds) {
    const int n = static_cast<int>(variants.size());
    if (!planMatches(plan, variants) || current < 0 || current >= n) return alignFail("ab.align.index", "the variant playing is not part of this audition");
    const Composition& c = *variants[static_cast<std::size_t>(current)];
    AlignedStop out;
    out.release = sounding(c, current, plan.originTick[static_cast<std::size_t>(current)], tickAt(c, positionSeconds));
    std::set<int> channels;
    for (const auto* v : variants)
        for (const auto& t : v->tracks) channels.insert(t.channel);
    out.allNotesOff.assign(channels.begin(), channels.end());
    out.cleared = true;
    out.resetSeconds = plan.originSeconds[static_cast<std::size_t>(current)];
    return out;
}

// ---------------- MG-1287 passage audition ----------------

namespace {
std::string megabytes(std::uint64_t bytes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f MB", double(bytes) / (1024.0 * 1024.0));
    return buf;
}
std::string secondsText(double s) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", s);
    return buf;
}
}  // namespace

Result<PassageAudition> auditionPassage(const AbPair& pair, AbSide side, int fromBar, int toBar, std::uint64_t limitBytes,
                                        const audio::RenderOptions& opt, RenderCache* cache) {
    using R = Result<PassageAudition>;
    const Composition& c = side == AbSide::A ? pair.a : pair.b;
    if (fromBar < 1 || toBar < fromBar)
        return R::fail("ab.audition.bars", "choose a first bar of 1 or more and a last bar not before it");
    auto total = audio::renderFrames(c, opt);
    if (!total) return total.error();
    const double startSec = c.timeMap.tickToSeconds(c.timeMap.barToTick(fromBar - 1));
    const double endSec = c.timeMap.tickToSeconds(c.timeMap.barToTick(toBar));
    const auto first = static_cast<std::size_t>(std::llround(startSec * opt.sampleRate));
    if (first >= total.value())
        return R::fail("ab.audition.bars", "bar " + std::to_string(fromBar) + " starts after the end of side " + abSideName(side));
    const std::size_t last = std::min(total.value(), static_cast<std::size_t>(std::llround(endSec * opt.sampleRate)));
    PassageAudition p;
    p.side = side;
    p.fromBar = fromBar;
    p.toBar = toBar;
    p.firstFrame = first;
    p.frames = last - first;
    p.startSeconds = double(first) / opt.sampleRate;
    p.endSeconds = double(last) / opt.sampleRate;
    p.passageBytes = std::uint64_t(p.frames) * 2u * sizeof(float);
    p.limitBytes = limitBytes;
    if (p.passageBytes > limitBytes)
        return R::fail("ab.audition.budget", "bars " + std::to_string(fromBar) + "-" + std::to_string(toBar) + " of " + abSideName(side) +
                                                  " need " + megabytes(p.passageBytes) + " of audio, above the rendered-audio limit of " +
                                                  megabytes(limitBytes) + "; nothing was rendered. Choose a shorter passage or raise the limit.");
    const RenderKey key = makeRenderKey(std::string("audition:") + abSideName(side), c, nullptr, opt, {},
                                        RenderRegion{static_cast<std::int64_t>(first), static_cast<std::int64_t>(p.frames)});
    if (cache) {
        if (auto hit = cache->find(key)) {
            p.audio = hit;
            p.reused = true;
        }
    }
    if (!p.audio) {
        auto buf = audio::renderRegion(c, opt, first, p.frames);
        if (!buf) return buf.error();
        p.audio = std::make_shared<const audio::Buffer>(std::move(buf.value()));
        if (cache) cache->insert(key, p.audio);
    }
    const auto mem = mg::platform::processMemory();
    p.memoryKnown = mem.privateBytes > 0 || mem.peakPrivateBytes > 0;
    p.steadyMemoryBytes = mem.privateBytes > 0 ? std::uint64_t(mem.privateBytes) : 0;
    p.peakMemoryBytes = std::max<std::uint64_t>(mem.peakPrivateBytes > 0 ? std::uint64_t(mem.peakPrivateBytes) : 0, p.steadyMemoryBytes);
    p.keptBytes = cache ? cache->stats().bytes : 0;
    p.text = std::string(p.reused ? "Replayed" : "Auditioned") + " bars " + std::to_string(fromBar) + "-" + std::to_string(toBar) + " of " +
             abSideName(side) + " (" + secondsText(p.startSeconds) + "-" + secondsText(p.endSeconds) + " s, " + std::to_string(p.frames) +
             " frames, " + megabytes(p.passageBytes) + " of audio, limit " + megabytes(limitBytes) + ", rendered on this computer); " +
             (p.memoryKnown ? "peak memory " + megabytes(p.peakMemoryBytes) + ", steady memory " + megabytes(p.steadyMemoryBytes)
                            : std::string("peak and steady memory use not known on this computer")) +
             "; " + megabytes(p.keptBytes) + " kept for repeats.";
    return p;
}

}  // namespace mg::exporter
