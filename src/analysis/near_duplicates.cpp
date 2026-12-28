// MG-2701: see include/midigenesis/analysis/near_duplicates.h.
#include "midigenesis/analysis/near_duplicates.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <tuple>

#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

const Composition* musicOf(const std::vector<NamedComposition>& music, const std::string& id) {
    for (const auto& m : music)
        if (m.first == id) return &m.second;
    return nullptr;
}

std::string three(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

bool isVerse(const Section& s) {
    auto lower = [](std::string t) {
        for (auto& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        return t;
    };
    return lower(s.type) == "verse" || lower(s.label).rfind("verse", 0) == 0;
}

}  // namespace

std::string noteFingerprint(const Composition& song) {
    std::string key;
    for (const auto& t : song.tracks) {
        std::vector<std::tuple<Tick, int, Tick, int>> notes;
        for (const auto& n : t.notes) notes.emplace_back(n.start, n.pitch, n.duration, n.velocity);
        std::sort(notes.begin(), notes.end());
        key += "T";
        for (const auto& [s, p, d, v] : notes) key += std::to_string(s) + "," + std::to_string(p) + "," + std::to_string(d) + "," + std::to_string(v) + ";";
        key += "\n";
    }
    return sha256Hex(key);
}

std::vector<FingerprintGroup> groupIdenticalCandidates(const RankingResult& ranking, const std::vector<NamedComposition>& music) {
    std::vector<FingerprintGroup> groups;
    std::map<std::string, std::size_t> byPrint;
    for (const auto& r : ranking.ranked) {
        const auto* song = musicOf(music, r.id);
        if (!song) {
            groups.push_back({r.id, {r.id}, false});
            continue;
        }
        const auto print = noteFingerprint(*song);
        const auto it = byPrint.find(print);
        if (it == byPrint.end()) {
            byPrint[print] = groups.size();
            groups.push_back({r.id, {r.id}, true});
        } else {
            groups[it->second].members.push_back(r.id);
        }
    }
    return groups;
}

Json fingerprintGroupsJson(const std::vector<FingerprintGroup>& groups) {
    Json j = Json::object();
    Json a = Json::array();
    for (const auto& g : groups) {
        Json o = Json::object();
        o["name"] = Json(g.name);
        Json m = Json::array();
        for (const auto& id : g.members) m.push(Json(id));
        o["members"] = m;
        o["fingerprint_known"] = Json(g.fingerprintKnown);
        a.push(o);
    }
    j["groups"] = a;
    j["version"] = Json(kNearDuplicatesVersion);
    return j;
}

Result<Suppression> suppressNearDuplicates(const RankingResult& ranking, const std::vector<NamedComposition>& music, const SuppressionOptions& options) {
    using R = Result<Suppression>;
    if (!(options.threshold > 0 && options.threshold <= 1)) return R::fail("originality.bad_options", "the threshold must be above 0 and at most 1");
    Suppression out;
    out.options = options;
    out.n = options.n == 0 ? simReprDefaultN(options.repr) : options.n;
    std::vector<std::pair<std::string, std::optional<ReprSet>>> kept;  // id, its set (none without music)
    for (const auto& r : ranking.ranked) {
        SuppressionEntry e;
        e.id = r.id;
        std::optional<ReprSet> set;
        if (const auto* song = musicOf(music, r.id)) {
            auto s = representation(*song, options.repr, out.n);
            if (!s) return R(s.error());
            set = s.value();
        }
        e.compared = !kept.empty();
        if (set && !kept.empty()) {
            for (const auto& [kid, kset] : kept) {
                if (!kset) continue;
                auto cmp = compareRepresentations(*set, *kset);
                if (!cmp) return R(cmp.error());
                if (!cmp->known) continue;
                if (!e.resemblance || cmp->resemblance > *e.resemblance) e.resemblance = cmp->resemblance;
                if (cmp->resemblance >= options.threshold) {
                    e.kept = false;
                    e.nearDuplicateOf = kid;
                    e.resemblance = cmp->resemblance;
                    break;
                }
            }
        }
        if (e.kept) kept.emplace_back(r.id, set);
        out.entries.push_back(std::move(e));
    }
    return out;
}

Json suppressionJson(const Suppression& s) {
    Json j = Json::object();
    j["representation"] = Json(simReprName(s.options.repr));
    j["n"] = Json(s.n);
    j["threshold"] = Json(s.options.threshold);
    Json a = Json::array();
    for (const auto& e : s.entries) {
        Json o = Json::object();
        o["id"] = Json(e.id);
        o["decision"] = Json(e.kept ? "kept" : "dropped");
        if (!e.kept) o["near_duplicate_of"] = Json(e.nearDuplicateOf);
        if (e.compared) o["resemblance"] = e.resemblance ? Json(*e.resemblance) : Json("unknown");
        a.push(o);
    }
    j["entries"] = a;
    j["version"] = Json(kNearDuplicatesVersion);
    return j;
}

Result<std::vector<FlagRateRow>> flagRates(const std::vector<AlteredSong>& songs, const std::vector<std::pair<std::string, int>>& leftOut, double threshold) {
    using R = Result<std::vector<FlagRateRow>>;
    if (!(threshold > 0 && threshold <= 1)) return R::fail("originality.bad_options", "the threshold must be above 0 and at most 1");
    const SimRepr reprs[] = {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset};
    std::vector<FlagRateRow> rows;
    auto rowsOf = [&](const std::string& type) {  // the index of the type's first row, its three rows made when new
        for (std::size_t i = 0; i < rows.size(); i += 3)
            if (rows[i].type == type) return i;
        for (SimRepr r : reprs) {
            FlagRateRow row;
            row.type = type;
            row.repr = r;
            row.n = simReprDefaultN(r);
            row.threshold = threshold;
            rows.push_back(row);
        }
        return rows.size() - 3;
    };
    for (const auto& s : songs) {
        const std::size_t at = rowsOf(s.type);
        for (std::size_t k = 0; k < 3; ++k) {
            auto a = representation(s.source, reprs[k]), b = representation(s.altered, reprs[k]);
            if (!a) return R(a.error());
            if (!b) return R(b.error());
            auto cmp = compareRepresentations(a.value(), b.value());
            if (!cmp) return R(cmp.error());
            FlagRateRow& row = rows[at + k];
            ++row.copies;
            if (!cmp->known) ++row.unknown;
            else if (cmp->resemblance >= threshold) ++row.flagged;
        }
    }
    for (const auto& [type, count] : leftOut) {
        const std::size_t at = rowsOf(type);
        for (std::size_t k = 0; k < 3; ++k) rows[at + k].leftOut += count;
    }
    return rows;
}

std::string flagRatesText(const std::vector<FlagRateRow>& rows) {
    std::string out;
    for (const auto& r : rows) {
        char t[16];
        std::snprintf(t, sizeof t, "%g", r.threshold);
        out += r.type + " " + simReprName(r.repr) + " n=" + std::to_string(r.n) + " threshold " + t + ": " + std::to_string(r.flagged) + "/" +
               std::to_string(r.copies) + " flagged (" + three(r.rate()) + ")";
        if (r.unknown > 0) out += ", " + std::to_string(r.unknown) + " unknown";
        if (r.leftOut > 0) out += ", " + std::to_string(r.leftOut) + " left out";
        out += "\n";
    }
    return out;
}

Result<SectionPairs> similarSections(const Composition& song, double verseThreshold) {
    using R = Result<SectionPairs>;
    if (!(verseThreshold > 0 && verseThreshold <= 1)) return R::fail("originality.bad_options", "the threshold must be above 0 and at most 1");
    SectionPairs out;
    out.threshold = verseThreshold;
    std::vector<std::size_t> order(song.sections.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return song.sections[a].startBar < song.sections[b].startBar; });
    auto setOf = [&](const Section& s, SimRepr r) -> std::optional<ReprSet> {
        ReprSelection sel;
        sel.spanStart = song.timeMap.barToTick(s.startBar);
        sel.spanEnd = song.timeMap.barToTick(s.startBar + s.bars);
        if (sel.spanEnd <= sel.spanStart) return std::nullopt;
        auto set = representation(song, r, 0, sel);
        if (!set || set->empty()) return std::nullopt;
        return set.value();
    };
    auto name = [](const Section& s) { return s.label + " (bar " + std::to_string(s.startBar + 1) + ")"; };
    for (std::size_t i = 0; i < order.size(); ++i)
        for (std::size_t j = i + 1; j < order.size(); ++j) {
            const auto& a = song.sections[order[i]];
            const auto& b = song.sections[order[j]];
            SectionPair p;
            p.a = name(a);
            p.b = name(b);
            for (SimRepr r : {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset}) {
                const auto x = setOf(a, r), y = setOf(b, r);
                std::optional<double> v;
                if (x && y)
                    if (auto cmp = compareRepresentations(*x, *y); cmp && cmp->known) v = cmp->resemblance;
                (r == SimRepr::Interval ? p.interval : r == SimRepr::Contour ? p.contour : p.onset) = v;
            }
            p.verseRepeat = isVerse(a) && isVerse(b) && p.interval && *p.interval >= verseThreshold;
            out.pairs.push_back(std::move(p));
        }
    return out;
}

std::string similarSectionsText(const Composition& song, const SectionPairs& pairs) {
    if (song.sections.empty()) return "no declared sections\n";
    auto num = [](const std::optional<double>& v) { return v ? three(*v) : std::string("unknown"); };
    std::string out;
    for (const auto& p : pairs.pairs) {
        out += p.a + " ~ " + p.b + ": interval " + num(p.interval) + ", contour " + num(p.contour) + ", onset " + num(p.onset);
        if (p.verseRepeat) {
            char t[16];
            std::snprintf(t, sizeof t, "%g", pairs.threshold);
            out += std::string(" -- verse repeat (threshold ") + t + ")";
        }
        out += "\n";
    }
    return out;
}

}  // namespace mg::analysis
