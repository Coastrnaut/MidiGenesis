// MG-2517: critique rounds grouped by their shared fact, with one label per group (see critique_groups.h).
#include "midigenesis/orchestration/critique_groups.h"

#include <algorithm>
#include <cstdio>

namespace mg::orch {

namespace {

std::string number(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    if (s == "-0") s = "0";
    return s;
}

bool sameFact(const CritiqueFactGroup& g, const CritiqueCitation& c) {
    return g.metric == c.metric && g.kind == c.kind && g.track == c.track && g.bar == c.bar && g.bars == c.bars;
}

std::string label(const CritiqueFactGroup& g, const CritiqueCitation& first) {
    std::string s = g.metric;
    if (g.kind == "track" && !g.track.empty()) s += ", " + g.track + " track";
    else if (g.kind == "phrase") s += ", phrase";
    s += g.bars <= 1 ? ", bar " + std::to_string(g.bar)
                     : ", bars " + std::to_string(g.bar) + "-" + std::to_string(g.bar + g.bars - 1);
    s += " (first round: value " + number(first.value) + ", typical " + number(first.typical) + ")";
    s += g.rounds.size() == 1 ? ": round " : ": rounds ";
    for (std::size_t i = 0; i < g.rounds.size(); ++i) s += (i ? ", " : "") + std::to_string(g.rounds[i]);
    s += "; " + std::to_string(g.rounds.size()) + (g.rounds.size() == 1 ? " round, " : " rounds, ") +
         std::to_string(g.kept) + " kept; ";
    if (g.candidates.empty()) {
        s += "no candidate";
    } else {
        s += g.candidates.size() == 1 ? "candidate: " : "candidates: ";
        for (std::size_t i = 0; i < g.candidates.size(); ++i) s += (i ? ", " : "") + g.candidates[i];
    }
    return s;
}

}  // namespace

std::vector<CritiqueFactGroup> groupCritiqueRounds(const std::vector<CritiqueRoundRecord>& rounds) {
    std::vector<const CritiqueRoundRecord*> ordered;
    ordered.reserve(rounds.size());
    for (const CritiqueRoundRecord& r : rounds) ordered.push_back(&r);
    std::stable_sort(ordered.begin(), ordered.end(),
                     [](const CritiqueRoundRecord* a, const CritiqueRoundRecord* b) { return a->round < b->round; });
    std::vector<CritiqueFactGroup> groups;
    std::vector<CritiqueCitation> firsts;
    for (const CritiqueRoundRecord* r : ordered) {
        const CritiqueCitation& c = r->citation;
        const std::string track = c.kind == "track" ? c.track : std::string{};
        auto it = std::find_if(groups.begin(), groups.end(), [&](const CritiqueFactGroup& g) {
            CritiqueCitation key = c;
            key.track = track;
            return sameFact(g, key);
        });
        if (it == groups.end()) {
            CritiqueFactGroup g;
            g.metric = c.metric;
            g.kind = c.kind;
            g.track = track;
            g.bar = c.bar;
            g.bars = c.bars;
            groups.push_back(std::move(g));
            firsts.push_back(c);
            it = groups.end() - 1;
        }
        it->rounds.push_back(r->round);
        if (r->kept) {
            ++it->kept;
            it->candidates.push_back(r->candidateBranch && !r->candidateBranch->empty() ? *r->candidateBranch
                                                                                        : "candidate not stored");
        }
    }
    for (std::size_t i = 0; i < groups.size(); ++i) groups[i].label = label(groups[i], firsts[i]);
    return groups;
}

}  // namespace mg::orch
