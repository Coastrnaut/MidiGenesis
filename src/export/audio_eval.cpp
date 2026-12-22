// MG-2313: per-track render report and labelled loudness-matched A/B (see audio_eval.h).
#include "midigenesis/export/audio_eval.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace mg::audio {
namespace {

std::string db1(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", v);
    return buf;
}

std::string names(const std::vector<TrackRenderLine>& lines, const char* status) {
    std::string s;
    for (const auto& l : lines)
        if (l.status == status) s += (s.empty() ? "" : ", ") + l.name;
    return s.empty() ? "none" : s;
}

}  // namespace

Result<std::vector<TrackRenderLine>> trackRenderReport(const Composition& song, const RenderOptions& opt) {
    std::vector<TrackRenderLine> out;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        TrackRenderLine line{t.id, t.name, "ok"};
        if (t.muted) {
            line.status = "muted";
            out.push_back(line);
            continue;
        }
        if (t.notes.empty()) {
            line.status = "silent";
            out.push_back(line);
            continue;
        }
        Composition alone = song;  // this track only: every other track muted, no solo
        for (std::size_t k = 0; k < alone.tracks.size(); ++k) {
            alone.tracks[k].solo = false;
            alone.tracks[k].muted = k != i;
        }
        RenderOptions o = opt;
        o.respectMute = true;
        auto buf = render(alone, o);
        if (!buf) return buf.error();
        const Descriptors d = describe(buf.value());
        line.peakDbfs = d.peakDbfs;
        line.rmsDbfs = d.rmsDbfs;
        line.clippedSamples = d.clippedSamples;
        if (d.peakDbfs <= kSilentDbfs) line.status = "silent";  // silent is checked before clipped
        else if (d.clippedSamples > 0) line.status = "clipped";
        out.push_back(line);
    }
    return out;
}

std::vector<std::string> trackRenderReportText(const std::vector<TrackRenderLine>& lines) {
    std::vector<std::string> v;
    for (const auto& l : lines) {
        std::string s = l.name + ": " + l.status;
        if (l.status != "muted")
            s += " (peak " + db1(l.peakDbfs) + " dBFS, RMS " + db1(l.rmsDbfs) + " dBFS" +
                 (l.clippedSamples > 0 ? ", " + std::to_string(l.clippedSamples) + " clipped samples" : std::string()) + ")";
        v.push_back(s);
    }
    v.push_back("silent: " + names(lines, "silent") + "; clipped: " + names(lines, "clipped"));
    return v;
}

Result<LabelledAB> matchLoudnessAB(const Buffer& a, const std::string& labelA, const Buffer& b, const std::string& labelB) {
    using R = Result<LabelledAB>;
    if (labelA.empty() || labelB.empty() || labelA == labelB) return R::fail("ab.bad_label", "both sides need a label, and the labels must differ");
    if (a.sampleRate != b.sampleRate || a.channels != b.channels)
        return R::fail("ab.format_mismatch", "the two renders differ in sample rate or channels");
    const double ra = describe(a).rmsDbfs, rb = describe(b).rmsDbfs;
    if (ra <= kSilentDbfs) return R::fail("ab.silent", "side '" + labelA + "' is silent");
    if (rb <= kSilentDbfs) return R::fail("ab.silent", "side '" + labelB + "' is silent");
    LabelledAB ab;
    ab.a = {labelA, 0.0, ra, ra, a};
    ab.b = {labelB, 0.0, rb, rb, b};
    AbSide& louder = ra > rb ? ab.a : ab.b;
    const double target = std::min(ra, rb);
    louder.gainDb = target - louder.rmsBeforeDbfs;  // <= 0
    if (louder.gainDb < 0) {
        const float g = static_cast<float>(std::pow(10.0, louder.gainDb / 20.0));
        for (auto& x : louder.audio.samples) x *= g;
        louder.rmsAfterDbfs = describe(louder.audio).rmsDbfs;
    }
    ab.matchedRmsDbfs = target;
    ab.text.push_back(kAbNotice);
    for (const AbSide* s : {&ab.a, &ab.b})
        ab.text.push_back(s->label + ": gain " + db1(s->gainDb) + " dB, RMS " + db1(s->rmsBeforeDbfs) + " -> " + db1(s->rmsAfterDbfs) + " dBFS");
    return ab;
}

}  // namespace mg::audio
