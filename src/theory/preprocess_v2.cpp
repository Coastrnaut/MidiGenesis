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

std::vector<PassageVoice> separateSep1(const PassageVoice& voice) {
    const auto& ns = voice.notes;
    if (!hasOverlaps(ns)) return {voice};
    std::map<int, std::vector<VoiceNote>> lines;
    for (std::size_t i = 0; i < ns.size(); ++i) {
        std::vector<std::size_t> sounding;
        for (std::size_t j = 0; j < ns.size(); ++j)
            if (ns[j].onset <= ns[i].onset && ns[i].onset < ns[j].end()) sounding.push_back(j);
        std::stable_sort(sounding.begin(), sounding.end(),
                         [&](std::size_t a, std::size_t b) { return ns[a].pitch > ns[b].pitch; });
        const auto rank = std::find(sounding.begin(), sounding.end(), i) - sounding.begin();
        lines[static_cast<int>(rank) + 1].push_back(ns[i]);
    }
    std::vector<PassageVoice> out;
    for (auto& [k, line] : lines) {
        std::stable_sort(line.begin(), line.end(), [](const VoiceNote& a, const VoiceNote& b) {
            return std::tie(a.onset, a.duration, a.pitch) < std::tie(b.onset, b.duration, b.pitch);
        });
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            line[i].duration = std::min(line[i].duration, line[i + 1].onset - line[i].onset);
        PassageVoice v;
        v.name = voice.name + "." + std::to_string(k);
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
