// MG-3003: see include/midigenesis/analysis/motif_reference.h.
#include "midigenesis/analysis/motif_reference.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "midigenesis/analysis/analysis.h"

namespace mg::analysis {

namespace {

// Unit costs, as the development metrics count them (metric_development.cpp).
int editDistance(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> prev(b.size() + 1), cur(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        cur[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= b.size(); ++j) cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] != b[j - 1] ? 1 : 0)});
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

bool isIntro(const Section& s) {
    auto lower = [](std::string t) {
        for (auto& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return t;
    };
    return lower(s.type) == "intro" || lower(s.label).rfind("intro", 0) == 0;
}

std::vector<int> cell(const std::vector<int>& iv, std::size_t from) { return {iv.begin() + static_cast<std::ptrdiff_t>(from), iv.begin() + static_cast<std::ptrdiff_t>(from + 4)}; }

}  // namespace

MotifReference motifReference(const Composition& song) {
    MotifReference r;
    r.tracks = melodySource(song).tracks;
    const auto notes = melodyNotes(song);
    std::vector<int> iv;
    for (std::size_t i = 1; i < notes.size(); ++i) iv.push_back(notes[i].pitch - notes[i - 1].pitch);
    // Leading intro sections: those before the first section that is not an intro, in bar order.
    std::vector<Section> sections = song.sections;
    std::stable_sort(sections.begin(), sections.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    int introEnd = -1;
    for (const auto& s : sections) {
        if (!isIntro(s)) break;
        introEnd = std::max(introEnd, s.startBar + s.bars);
    }
    if (introEnd >= 0) r.introEndBar = introEnd + 1;
    auto barOf = [&](std::size_t note) { return song.timeMap.tickToBar(notes[note].start).bar + 1; };
    if (iv.size() < 4) {
        r.referenceReason = "no full cell";
        r.themeReason = "no full cell";
        return r;
    }
    r.referenceBar = barOf(0);
    const Tick introEndTick = introEnd >= 0 ? song.timeMap.barToTick(introEnd) : 0;
    r.referenceInIntro = introEnd >= 0 && notes[0].start < introEndTick;
    std::size_t from = 0;
    if (r.referenceInIntro) {
        while (from < notes.size() && notes[from].start < introEndTick) ++from;
        if (from + 4 > iv.size()) {
            r.themeReason = "no full cell after the intro";
            return r;
        }
    }
    r.themeBar = barOf(from);
    r.themeIsReference = from == 0;
    const auto theme = cell(iv, from);
    double sum = 0;
    for (std::size_t at = from + 4; at + 4 <= iv.size(); at += 4) {
        const auto later = cell(iv, at);
        sum += editDistance(later, theme);
        r.exactRepeats += later == theme ? 1 : 0;
        ++r.laterCells;
    }
    if (r.laterCells > 0) r.meanDistance = std::round(sum / r.laterCells * 1e4) / 1e4;
    return r;
}

Json motifReferenceToJson(const MotifReference& report) {
    Json j = Json::object();
    Json tracks = Json::array();
    for (const auto& t : report.tracks) tracks.push(Json(t));
    j["tracks"] = tracks;
    Json ref = Json::object();
    ref["bar"] = report.referenceBar ? Json(*report.referenceBar) : Json();
    if (report.referenceBar) ref["inIntro"] = Json(report.referenceInIntro);
    else ref["reason"] = Json(report.referenceReason);
    j["reference"] = ref;
    j["introEndBar"] = report.introEndBar ? Json(*report.introEndBar) : Json();
    Json theme = Json::object();
    theme["bar"] = report.themeBar ? Json(*report.themeBar) : Json();
    if (report.themeBar) theme["isReference"] = Json(report.themeIsReference);
    else theme["reason"] = Json(report.themeReason);
    theme["laterCells"] = Json(report.laterCells);
    theme["meanDistance"] = report.meanDistance ? Json(*report.meanDistance) : Json();
    theme["exactRepeats"] = Json(report.exactRepeats);
    j["theme"] = theme;
    j["note"] = Json("Report only, not a metric: the registered development metrics still measure against the opening cell; making them "
                     "skip an intro needs a research or owner ruling.");
    return j;
}

}  // namespace mg::analysis
