// MG-743 (R6-219): near-duplicate representations (see similarity_representations.h). Lines come from the MG-687
// all-voices extraction (voiceLines); nothing here keeps its own voice split. Exact sets, no sketching.
#include "midigenesis/analysis/similarity_representations.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>

#include "midigenesis/analysis/motif_search.h"

namespace mg::analysis {

namespace {

bool pitchedTrack(const Track& t) {  // the MG-680/MG-687 rule
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

// MG-270 rhythm class of the step into note i (i >= 2): round(2 log2(IOI_i / IOI_(i-1))) clamped to -6..6.
int rhythmClass(const Note& a, const Note& b, const Note& c) {
    const double ratio = double(c.start - b.start) / double(b.start - a.start);
    return std::clamp(static_cast<int>(std::lround(2.0 * std::log2(ratio))), -6, 6);
}

int sign(int x) { return (x > 0) - (x < 0); }

void addLine(SimRepr repr, int n, const std::vector<Note>& line, std::set<std::vector<int>>& out, std::size_t& windows) {
    const std::size_t k = static_cast<std::size_t>(n);
    std::vector<int> steps;  // one symbol (interval: two ints) per step
    std::size_t width = 1;
    if (repr == SimRepr::Interval) {
        width = 2;
        for (std::size_t i = 2; i < line.size(); ++i) {
            steps.push_back(std::clamp(line[i].pitch - line[i - 1].pitch, -12, 12));
            steps.push_back(rhythmClass(line[i - 2], line[i - 1], line[i]));
        }
    } else {
        for (std::size_t i = 1; i < line.size(); ++i) steps.push_back(sign(line[i].pitch - line[i - 1].pitch));
    }
    const std::size_t count = steps.size() / width;
    for (std::size_t j = 0; j + k <= count; ++j) {
        out.emplace(steps.begin() + static_cast<std::ptrdiff_t>(j * width), steps.begin() + static_cast<std::ptrdiff_t>((j + k) * width));
        ++windows;
    }
}

void addOnsets(const Composition& c, int bars, Tick spanEnd, const std::vector<Tick>& onsets, std::set<std::vector<int>>& out,
               std::size_t& windows) {
    const int ppq = c.timeMap.ppq();
    for (std::size_t i = 0; i < onsets.size(); ++i) {
        const Tick t = onsets[i];
        const int bar = c.timeMap.tickToBar(t).bar;
        const Tick end = std::min(spanEnd, t + static_cast<Tick>(bars) * c.timeMap.ticksPerBar(bar));
        std::vector<int> shingle;
        for (std::size_t j = i; j < onsets.size() && onsets[j] < end; ++j)
            shingle.push_back(static_cast<int>((static_cast<std::int64_t>(onsets[j] - t) * kOnsetGrid) / ppq));
        out.insert(std::move(shingle));
        ++windows;
    }
}

Json ratio(double v) { return Json(v); }

}  // namespace

const char* simReprName(SimRepr r) {
    switch (r) {
        case SimRepr::Interval: return "interval";
        case SimRepr::Contour: return "contour";
        case SimRepr::Onset: return "onset";
    }
    return "interval";
}

std::optional<SimRepr> simReprFromName(std::string_view name) {
    if (name == "interval") return SimRepr::Interval;
    if (name == "contour") return SimRepr::Contour;
    if (name == "onset") return SimRepr::Onset;
    return std::nullopt;
}

const char* simReprUnit(SimRepr r) { return r == SimRepr::Onset ? "bars" : "steps"; }
int simReprDefaultN(SimRepr r) { return r == SimRepr::Onset ? 2 : 6; }
const char* simVoicesName(SimVoices v) { return v == SimVoices::Top ? "top" : "all"; }

Result<ReprSet> representation(const Composition& c, SimRepr repr, int n, const ReprSelection& sel) {
    if (n == 0) n = simReprDefaultN(repr);
    const bool bars = repr == SimRepr::Onset;
    if (bars ? (n < kSimReprMinBars || n > kSimReprMaxBars) : (n < kSimReprMinSteps || n > kSimReprMaxSteps))
        return Result<ReprSet>::fail("simrepr.bad_n", bars ? "onset width must be 1..8 bars" : "n must be 2..16 steps");
    if (sel.spanEnd <= sel.spanStart) return Result<ReprSet>::fail("simrepr.bad_span", "the span end must be after its start");
    if (sel.track >= static_cast<int>(c.tracks.size()) || sel.track < -1 ||
        (sel.track >= 0 && !pitchedTrack(c.tracks[static_cast<std::size_t>(sel.track)])))
        return Result<ReprSet>::fail("simrepr.bad_track", "track " + std::to_string(sel.track) + " is not a pitched track of the song");

    ReprSet s;
    s.repr = repr;
    s.n = n;
    s.voices = sel.voices;
    std::set<std::vector<int>> grams;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        if (sel.track >= 0 && static_cast<std::size_t>(sel.track) != ti) continue;
        const Track& src = c.tracks[ti];
        if (!pitchedTrack(src)) continue;
        Track t;
        t.name = src.name;
        t.role = src.role;
        t.channel = src.channel;
        for (const auto& note : src.notes)
            if (note.start >= sel.spanStart && note.start < sel.spanEnd) t.notes.push_back(note);
        if (t.notes.empty()) continue;
        std::vector<VoiceLine> lines = voiceLines(t);
        if (sel.voices == SimVoices::Top && !lines.empty()) lines.resize(1);  // top1 comes first
        if (repr == SimRepr::Onset) {
            std::set<Tick> onsets;
            for (const auto& l : lines)
                for (const auto& note : l.notes) onsets.insert(note.start);
            addOnsets(c, n, sel.spanEnd, std::vector<Tick>(onsets.begin(), onsets.end()), grams, s.windows);
        } else {
            for (const auto& l : lines) addLine(repr, n, l.notes, grams, s.windows);
        }
    }
    s.grams.assign(grams.begin(), grams.end());
    return s;
}

Result<ReprComparison> compareRepresentations(const ReprSet& a, const ReprSet& b) {
    if (a.repr != b.repr || a.n != b.n)
        return Result<ReprComparison>::fail("simrepr.mismatch", std::string("cannot compare ") + simReprName(a.repr) + "/" + std::to_string(a.n) +
                                                                    " with " + simReprName(b.repr) + "/" + std::to_string(b.n));
    ReprComparison r;
    r.repr = a.repr;
    r.n = a.n;
    r.sizeA = a.grams.size();
    r.sizeB = b.grams.size();
    std::size_t shared = 0;
    for (std::size_t i = 0, j = 0; i < a.grams.size() && j < b.grams.size();) {
        if (a.grams[i] < b.grams[j]) ++i;
        else if (b.grams[j] < a.grams[i]) ++j;
        else { ++shared; ++i; ++j; }
    }
    r.shared = shared;
    r.known = r.sizeA > 0 && r.sizeB > 0;
    if (r.known) {
        r.resemblance = double(shared) / double(r.sizeA + r.sizeB - shared);
        r.containmentAinB = double(shared) / double(r.sizeA);
        r.containmentBinA = double(shared) / double(r.sizeB);
    }
    return r;
}

Json reprSetJson(const ReprSet& s) {
    Json j = Json::object();
    j["representation"] = simReprName(s.repr);
    j["n"] = s.n;
    j["unit"] = simReprUnit(s.repr);
    j["version"] = kSimilarityReprVersion;
    j["voices"] = simVoicesName(s.voices);
    j["size"] = static_cast<std::int64_t>(s.grams.size());
    j["windows"] = static_cast<std::int64_t>(s.windows);
    return j;
}

Json reprComparisonJson(const ReprComparison& c) {
    Json j = Json::object();
    j["representation"] = simReprName(c.repr);
    j["n"] = c.n;
    j["unit"] = simReprUnit(c.repr);
    j["version"] = kSimilarityReprVersion;
    j["known"] = c.known;
    j["size_a"] = static_cast<std::int64_t>(c.sizeA);
    j["size_b"] = static_cast<std::int64_t>(c.sizeB);
    j["shared"] = static_cast<std::int64_t>(c.shared);
    if (c.known) {
        j["resemblance"] = ratio(c.resemblance);
        j["containment_a_in_b"] = ratio(c.containmentAinB);
        j["containment_b_in_a"] = ratio(c.containmentBinA);
    }
    return j;
}

}  // namespace mg::analysis
