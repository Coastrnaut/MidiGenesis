// MG-1440 style profile statistics (see include/midigenesis/analysis/style_profile.h). Qt-free.
#include "midigenesis/analysis/style_profile.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/chord_fit.h"

namespace mg::analysis {

namespace {

template <class T>
T lowerMedian(std::vector<T> v) {
    std::sort(v.begin(), v.end());
    return v[(v.size() - 1) / 2];
}

bool hasPitched(const Composition& c) {
    for (const auto& t : c.tracks)
        if (t.channel != 9 && !t.notes.empty()) return true;
    return false;
}

}  // namespace

StyleProfile deriveStyleProfile(const std::vector<StyleSource>& sources) {
    StyleProfile p;
    std::vector<int> tempos;
    std::vector<double> densities;
    std::vector<std::string> keyOrder;
    std::map<std::string, int> keyCount;
    std::map<int, long long> programNotes;
    for (const auto& s : sources) {
        p.sources.emplace_back(s.file, s.sha256);
        const Composition& c = *s.song;
        tempos.push_back(static_cast<int>(std::lround(c.timeMap.bpmAt(0))));
        Tick end = 0;
        long long notes = 0;
        for (const auto& t : c.tracks) {
            for (const auto& n : t.notes) end = std::max(end, n.end());
            notes += static_cast<long long>(t.notes.size());
            if (t.channel != 9 && !t.notes.empty()) programNotes[t.program] += static_cast<long long>(t.notes.size());
        }
        const int bars = notes == 0 ? 0 : c.timeMap.tickToBar(end > 0 ? end - 1 : 0).bar + 1;
        densities.push_back(bars > 0 ? double(notes) / bars : 0.0);
        if (hasPitched(c)) {
            Composition pitched = c;  // drum tracks (channel 10) are left out of the key estimate
            std::erase_if(pitched.tracks, [](const Track& t) { return t.channel == 9; });
            const std::string k = gen::keyText(estimateKey(pitched, KeyEvidence::NotesOnly).key);
            if (keyCount[k]++ == 0) keyOrder.push_back(k);
        }
    }
    p.tempoMin = *std::min_element(tempos.begin(), tempos.end());
    p.tempoMax = *std::max_element(tempos.begin(), tempos.end());
    p.tempo = lowerMedian(tempos);
    p.notesPerBar = std::round(lowerMedian(densities) * 100.0) / 100.0;
    for (const auto& k : keyOrder)  // the most frequent; ties: the key met first in name order
        if (!p.key || keyCount[k] > keyCount[*p.key]) p.key = k;
    std::vector<std::pair<int, long long>> prog(programNotes.begin(), programNotes.end());
    std::stable_sort(prog.begin(), prog.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    for (std::size_t i = 0; i < prog.size() && i < kMaxStylePrograms; ++i) p.programs.push_back(prog[i].first);
    return p;
}

Json styleProfileJson(const StyleProfile& p) {
    JsonArray sources, programs;
    for (const auto& [file, sha] : p.sources) sources.emplace_back(Json(JsonObject{{"file", Json(file)}, {"sha256", Json(sha)}}));
    for (int v : p.programs) programs.emplace_back(Json(v));
    JsonObject defaults{{"tempo_min", Json(p.tempoMin)},
                        {"tempo_max", Json(p.tempoMax)},
                        {"tempo", Json(p.tempo)},
                        {"notes_per_bar", Json(p.notesPerBar)},
                        {"programs", Json(std::move(programs))}};
    if (p.key) defaults["key"] = Json(*p.key);
    return Json(JsonObject{
        {"schema", Json(kStyleProfileSchema)},
        {"declaration", Json(kStyleDeclaration)},
        {"sources", Json(std::move(sources))},
        {"defaults", Json(std::move(defaults))},
        {"method", Json("Simple statistics of the listed files: tempo minimum, maximum and median (lower middle) of each file's "
                        "first tempo; the most frequent key estimated from the notes of each file (drum tracks left out); the median notes per bar; the "
                        "most used non-drum instrument programs by note count. No model is trained and no weights are stored. "
                        "generate --style-profile applies the tempo and key; density and programs are recorded only.")}});
}

Result<StyleDefaults> styleProfileDefaults(const Json& profile) {
    if (!profile.isObject() || profile["schema"].asString() != kStyleProfileSchema || !profile["defaults"].isObject())
        return Error{"style.profile.schema", "not a midigenesis.style_profile/1 file"};
    if (profile["declaration"].asString() != kStyleDeclaration)
        return Error{"style.profile.declaration", "the profile carries no ownership declaration"};
    const Json& d = profile["defaults"];
    StyleDefaults out;
    const auto t = d["tempo"].asIntExact();
    if (!t || t.value() < 20 || t.value() > 400) return Error{"style.profile.schema", "defaults.tempo is not a whole BPM 20..400"};
    out.tempo = static_cast<int>(t.value());
    if (d.contains("key")) {
        if (!d["key"].isString()) return Error{"style.profile.schema", "defaults.key is not text"};
        out.key = d["key"].asString();
    }
    return out;
}

}  // namespace mg::analysis
