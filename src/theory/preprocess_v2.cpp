// MG-877 theory definitions version 2 preprocessing: sep/1 (V7) and pre/1 (V13). Written from
// docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md V7 and V13.
#include "midigenesis/theory/preprocess_v2.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <tuple>

#include "midigenesis/theory/checkers_harmony.h"

namespace mg::theory {

bool hasOverlaps(const std::vector<VoiceNote>& notes) {
    for (std::size_t i = 1; i < notes.size(); ++i)
        if (notes[i].onset < notes[i - 1].end()) return true;
    return false;
}

// One shared sep/1 rule (MG-890 FR-020): the line assignment is sep1Lines of the cadence checker (checkers_harmony.h).
std::vector<PassageVoice> separateSep1(const PassageVoice& voice) {
    const auto& ns = voice.notes;
    if (!hasOverlaps(ns)) return {voice};
    Track t;
    for (const auto& n : ns) {
        Note m;
        m.start = n.onset;
        m.duration = n.duration;
        m.pitch = n.pitch;
        t.notes.push_back(m);
    }
    std::vector<PassageVoice> out;
    std::vector<int> ranks;
    const auto lines = sep1Lines(t, &ranks);
    for (std::size_t k = 0; k < lines.size(); ++k) {
        std::vector<VoiceNote> line;
        for (auto i : lines[k]) line.push_back(ns[i]);
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            line[i].duration = std::min(line[i].duration, line[i + 1].onset - line[i].onset);
        PassageVoice v;
        v.name = voice.name + "." + std::to_string(ranks[k]);
        v.track = voice.track;
        v.low = voice.low;
        v.high = voice.high;
        v.notes = std::move(line);
        out.push_back(std::move(v));
    }
    return out;
}

Pre1Result applyPre1(const std::vector<VoiceNote>& notes, int ppq) {
    const Tick q4 = ppq / 4, q6 = ppq / 6, window = ppq / 16;
    auto snap = [&](Tick t) { return snapOnsetPre1(t, ppq).value_or(t); };
    auto onGrid = [&](Tick t) { return (q4 > 0 && t % q4 == 0) || (q6 > 0 && t % q6 == 0); };
    std::vector<std::pair<Tick, Tick>> se;  // start, end
    for (const auto& n : notes) {
        const Tick s = snap(n.onset);
        const Tick minLen = (q4 > 0 && s % q4 == 0) ? q4 : q6;
        se.emplace_back(s, std::max(snap(n.end()), s + minLen));
    }
    for (std::size_t i = 0; i + 1 < se.size(); ++i) {
        auto& a = se[i];
        const Tick b = se[i + 1].first;
        if ((a.second < b && b - a.second < q4) || (a.second > b && a.second - b <= window)) a.second = b;
    }
    Pre1Result r;
    std::set<Tick> bad;
    for (std::size_t i = 0; i < se.size(); ++i) {
        r.notes.push_back({se[i].first, se[i].second - se[i].first, notes[i].pitch});
        if (!onGrid(se[i].first) || !onGrid(se[i].second)) bad.insert(se[i].first);
    }
    r.offGridOnsets.assign(bad.begin(), bad.end());
    return r;
}

}  // namespace mg::theory
