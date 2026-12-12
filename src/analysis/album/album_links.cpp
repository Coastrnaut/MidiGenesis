// MG-1234 album link rate with a chance baseline (see album_links.h).
#include "midigenesis/analysis/album_links.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/core/portable_math.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

constexpr std::size_t kFigureSteps = 4;

// A step (interval -12..12, timing class -6..6, the rule of FingerprintStep) as one small number, and a figure as its
// four steps side by side, so that figures can be sorted and compared quickly in every draw.
using StepCode = std::uint16_t;
using Figure = std::uint64_t;
constexpr int kIntervalBound = 12, kRhythmBound = 6, kRhythmValues = 2 * kRhythmBound + 1;
constexpr int kStepBits = 16;

StepCode stepCode(int interval, int rhythm) {
    return static_cast<StepCode>((interval + kIntervalBound) * kRhythmValues + rhythm + kRhythmBound);
}
FingerprintStep stepOf(StepCode code) { return {code / kRhythmValues - kIntervalBound, code % kRhythmValues - kRhythmBound}; }

Figure figureAt(const std::vector<StepCode>& steps, std::size_t i) {
    Figure f = 0;
    for (std::size_t k = 0; k < kFigureSteps; ++k) f = (f << kStepBits) | steps[i + k];
    return f;
}
std::vector<StepCode> stepsOf(Figure f) {
    std::vector<StepCode> steps(kFigureSteps);
    for (std::size_t k = kFigureSteps; k-- > 0; f >>= kStepBits) steps[k] = static_cast<StepCode>(f & 0xFFFFu);
    return steps;
}

// The steps into the third and later notes of a line with one note per onset.
std::vector<StepCode> lineSteps(const std::vector<Note>& line) {
    std::vector<StepCode> steps;
    for (std::size_t i = 2; i < line.size(); ++i) {
        const double ratio = static_cast<double>(line[i].start - line[i - 1].start) / static_cast<double>(line[i - 1].start - line[i - 2].start);
        const int rhythm = static_cast<int>(std::lround(2.0 * pmath::log2(ratio)));
        steps.push_back(stepCode(std::clamp(line[i].pitch - line[i - 1].pitch, -kIntervalBound, kIntervalBound),
                                 std::clamp(rhythm, -kRhythmBound, kRhythmBound)));
    }
    return steps;
}

bool contains(const std::vector<StepCode>& whole, const std::vector<StepCode>& part) {
    return std::search(whole.begin(), whole.end(), part.begin(), part.end()) != whole.end();
}

// Figures of declared motifs: inside a motif, or holding a whole one.
class HeldOut {
public:
    void add(std::vector<StepCode> motif) { motifs_.push_back(std::move(motif)); }
    bool operator()(Figure f) const {
        if (motifs_.empty()) return false;
        const auto steps = stepsOf(f);
        return std::any_of(motifs_.begin(), motifs_.end(), [&](const auto& m) { return contains(m, steps) || contains(steps, m); });
    }

private:
    std::vector<std::vector<StepCode>> motifs_;
};

struct SongLines {
    std::size_t song = 0;                      // index into the input
    std::vector<std::vector<StepCode>> lines;  // every voice line with at least one figure
};

void sortUnique(std::vector<Figure>& v) {
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
}

// The different figures of one song that are not held out, ascending.
std::vector<Figure> songFigures(const std::vector<std::vector<StepCode>>& lines, const HeldOut& heldOut, std::size_t* heldOutCount) {
    std::vector<Figure> figures;
    for (const auto& steps : lines)
        for (std::size_t i = 0; i + kFigureSteps <= steps.size(); ++i) figures.push_back(figureAt(steps, i));
    sortUnique(figures);
    const std::size_t all = figures.size();
    figures.erase(std::remove_if(figures.begin(), figures.end(), [&](Figure f) { return heldOut(f); }), figures.end());
    if (heldOutCount) *heldOutCount = all - figures.size();
    return figures;
}

// Figures that two or more songs hold, with the number of songs.
std::map<Figure, std::size_t> sharedFigures(const std::vector<std::vector<Figure>>& songs) {
    std::vector<Figure> all;
    for (const auto& s : songs) all.insert(all.end(), s.begin(), s.end());
    std::sort(all.begin(), all.end());
    std::map<Figure, std::size_t> shared;
    for (std::size_t i = 0; i < all.size();) {
        const std::size_t from = i;
        while (i < all.size() && all[i] == all[from]) ++i;
        if (i - from >= 2) shared[all[from]] = i - from;
    }
    return shared;
}

struct Count {
    std::size_t figures = 0;
    std::size_t linked = 0;
    double rate() const { return figures ? static_cast<double>(linked) / static_cast<double>(figures) : 0.0; }
};
Count countLinks(const std::vector<std::vector<Figure>>& songs, const std::map<Figure, std::size_t>& shared) {
    Count n;
    for (const auto& s : songs) n.figures += s.size();
    for (const auto& entry : shared) n.linked += entry.second;
    return n;
}

double nearestRank(const std::vector<double>& sorted, int perMille) {
    const std::size_t rank = (sorted.size() * static_cast<std::size_t>(perMille) + 999) / 1000;
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

std::vector<VoiceLine> readLines(const Track& t, bool topLineOnly) {
    if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) return {};  // the fingerprint's rule
    auto lines = voiceLines(t);
    if (topLineOnly && lines.size() > 1) lines.resize(1);  // top1 comes first
    return lines;
}

// Where each wanted figure first starts in a song.
std::map<Figure, AlbumLinkPlace> firstPlaces(const AlbumSongInput& song, bool topLineOnly, const std::map<Figure, std::size_t>& wanted) {
    std::map<Figure, AlbumLinkPlace> places;
    const Composition& c = *song.song;
    for (std::size_t t = 0; t < c.tracks.size(); ++t)
        for (const auto& line : readLines(c.tracks[t], topLineOnly)) {
            const auto steps = lineSteps(line.notes);
            for (std::size_t i = 0; i + kFigureSteps <= steps.size(); ++i) {
                const Figure f = figureAt(steps, i);
                if (!wanted.count(f)) continue;
                const Tick start = line.notes[i].start;
                const auto it = places.find(f);
                if (it != places.end() && it->second.start <= start) continue;
                places[f] = {song.id, static_cast<int>(t), c.tracks[t].name, line.label, c.timeMap.tickToBar(start).bar, start};
            }
        }
    return places;
}

}  // namespace

AlbumLinkReport albumLinks(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& motifs, const AlbumLinkOptions& options) {
    AlbumLinkReport report;
    report.options = options;
    report.options.draws = std::max(1, options.draws);
    HeldOut heldOut;
    for (const auto& m : motifs) {
        const auto steps = lineSteps(m.notes);
        const bool usable = steps.size() >= 2;  // four notes
        report.motifs.push_back({m.name, usable});
        if (usable) heldOut.add(steps);
    }

    std::vector<SongLines> read;
    std::vector<std::vector<Figure>> observed;  // beside `read`
    for (std::size_t i = 0; i < songs.size(); ++i) {
        AlbumLinkSong s;
        s.song = songs[i].id;
        if (!songs[i].song) {
            s.reason = "no song version";
            report.songs.push_back(std::move(s));
            continue;
        }
        SongLines lines;
        lines.song = i;
        for (const auto& t : songs[i].song->tracks)
            for (const auto& line : readLines(t, options.topLineOnly)) {
                auto steps = lineSteps(line.notes);
                if (steps.size() >= kFigureSteps) lines.lines.push_back(std::move(steps));
            }
        auto figures = songFigures(lines.lines, heldOut, &s.heldOut);
        s.figures = figures.size();
        s.measured = !figures.empty();
        if (s.measured) {
            read.push_back(std::move(lines));
            observed.push_back(std::move(figures));
        } else {
            s.reason = s.heldOut ? "every figure belongs to a declared motif" : "no voice line of six notes";
        }
        report.songs.push_back(std::move(s));
    }
    if (read.size() < 2) {
        report.reason = "fewer than two songs with a figure to compare";
        return report;
    }
    report.measured = true;

    const auto shared = sharedFigures(observed);
    const Count found = countLinks(observed, shared);
    report.figures = found.figures;
    report.linked = found.linked;
    report.rate = found.rate();
    for (std::size_t k = 0; k < read.size(); ++k)
        report.songs[read[k].song].linked = static_cast<std::size_t>(
            std::count_if(observed[k].begin(), observed[k].end(), [&](Figure f) { return shared.count(f) > 0; }));

    const RandomStream random(report.options.seed);
    std::vector<double> rates;
    double figures = 0.0;
    for (int d = 0; d < report.options.draws; ++d) {
        RandomStream draw = random.substream("draw-" + std::to_string(d));
        std::vector<std::vector<Figure>> shuffled;
        for (const auto& s : read) {
            auto lines = s.lines;
            for (auto& steps : lines) draw.shuffle(steps);
            shuffled.push_back(songFigures(lines, heldOut, nullptr));
        }
        const Count n = countLinks(shuffled, sharedFigures(shuffled));
        rates.push_back(n.rate());
        figures += static_cast<double>(n.figures);
    }
    const double draws = static_cast<double>(rates.size());
    for (double r : rates) report.chanceMean += r;
    report.chanceMean /= draws;
    report.chanceFiguresMean = figures / draws;
    std::sort(rates.begin(), rates.end());
    report.chanceLow = nearestRank(rates, 25);
    report.chanceHigh = nearestRank(rates, 975);
    report.verdict = report.rate > report.chanceHigh ? "above_chance" : report.rate < report.chanceLow ? "below_chance" : "within_chance";

    report.linkCount = shared.size();
    std::vector<std::pair<Figure, std::size_t>> ordered(shared.begin(), shared.end());  // by figure
    std::stable_sort(ordered.begin(), ordered.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    if (ordered.size() > kMaxListedAlbumLinks) ordered.resize(kMaxListedAlbumLinks);
    const std::map<Figure, std::size_t> listed(ordered.begin(), ordered.end());
    std::vector<std::map<Figure, AlbumLinkPlace>> places;
    for (const auto& s : read) places.push_back(firstPlaces(songs[s.song], options.topLineOnly, listed));
    for (const auto& entry : ordered) {
        AlbumLink link;
        for (StepCode code : stepsOf(entry.first)) link.steps.push_back(stepOf(code));
        for (const auto& p : places)
            if (const auto it = p.find(entry.first); it != p.end()) link.places.push_back(it->second);
        report.links.push_back(std::move(link));
    }
    return report;
}

Json albumLinksJson(const AlbumLinkReport& r) {
    auto count = [](std::size_t n) { return Json(static_cast<std::uint64_t>(n)); };
    Json j = Json::object();
    j["schema"] = kAlbumLinksSchema;
    j["figure"] = "six notes of one voice line as four steps of interval and relative timing; transposition and tempo do not matter";
    j["voices"] = fingerprintVoicesName(r.options.topLineOnly ? FingerprintVoices::Top : FingerprintVoices::All);
    j["null_model"] = "the steps of every voice line in random order, the same motifs held out";
    j["draws"] = Json(r.options.draws);
    j["seed"] = Json(r.options.seed);
    j["figures"] = r.measured ? count(r.figures) : Json();
    j["linked"] = r.measured ? count(r.linked) : Json();
    j["chance_low"] = r.measured ? Json(r.chanceLow) : Json();
    j["chance_high"] = r.measured ? Json(r.chanceHigh) : Json();
    j["chance_figures_mean"] = r.measured ? Json(r.chanceFiguresMean) : Json();
    Json songs = Json::array();
    for (const auto& s : r.songs) {
        Json o = Json::object();
        o["song"] = s.song;
        o["measured"] = Json(s.measured);
        if (!s.reason.empty()) o["reason"] = s.reason;
        o["figures"] = s.measured ? count(s.figures) : Json();
        o["held_out"] = s.measured ? count(s.heldOut) : Json();
        o["linked"] = s.measured && r.measured ? count(s.linked) : Json();
        songs.push(o);
    }
    j["songs"] = songs;
    Json motifs = Json::array();
    for (const auto& m : r.motifs) {
        Json o = Json::object();
        o["name"] = m.name;
        o["held_out"] = Json(m.heldOut);
        if (!m.heldOut) o["reason"] = "fewer than four notes, too short to compare";
        motifs.push(o);
    }
    j["motifs"] = motifs;
    j["link_count"] = r.measured ? count(r.linkCount) : Json();
    Json links = Json::array();
    for (const auto& l : r.links) {
        Json o = Json::object();
        Json steps = Json::array();
        for (const auto& s : l.steps) steps.push(Json(JsonArray{Json(s.interval), Json(s.rhythm)}));
        o["steps"] = steps;
        Json places = Json::array();
        for (const auto& p : l.places) {
            Json place = Json::object();
            place["song"] = p.song;
            place["track"] = Json(p.track);
            place["track_name"] = p.trackName;
            place["voice"] = p.voice;
            place["bar"] = Json(p.bar + 1);
            place["start"] = Json(p.start);
            places.push(place);
        }
        o["places"] = places;
        links.push(o);
    }
    j["links"] = links;
    return j;
}

}  // namespace mg::analysis
