// MG-1063 kick/bass accent relationship (see rhythm_relationship.h).
#include "midigenesis/analysis/rhythm_relationship.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mg::analysis {

namespace {

// The lower-case words (letters and digits) of a name.
std::vector<std::string> words(const std::string& text) {
    std::vector<std::string> out;
    std::string w;
    for (const char ch : text) {
        const auto u = static_cast<unsigned char>(ch);
        if ((u >= 'a' && u <= 'z') || (u >= '0' && u <= '9')) w += ch;
        else if (u >= 'A' && u <= 'Z') w += static_cast<char>(u - 'A' + 'a');
        else if (!w.empty()) { out.push_back(w); w.clear(); }
    }
    if (!w.empty()) out.push_back(w);
    return out;
}

template <class IsKick>
KickBassRelationship relationship(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd, IsKick isKick) {
    KickBassRelationship r;
    const auto n = static_cast<int>(c.tracks.size());
    if (kickTrack < 0 || kickTrack >= n || bassTrack < 0 || bassTrack >= n) return r;
    std::map<Tick, int> kick;  // tick -> loudest velocity
    for (const auto& x : c.tracks[static_cast<std::size_t>(kickTrack)].notes)
        if (isKick(x) && x.start >= spanStart && x.start < spanEnd) {
            auto [it, fresh] = kick.emplace(x.start, x.velocity);
            if (!fresh) it->second = std::max(it->second, x.velocity);
        }
    std::map<Tick, std::vector<StableId>> bass;
    for (const auto& x : c.tracks[static_cast<std::size_t>(bassTrack)].notes)
        if (x.start >= spanStart && x.start < spanEnd) bass[x.start].push_back(x.id);
    r.kickOnsets = static_cast<int>(kick.size());
    r.bassOnsets = static_cast<int>(bass.size());
    std::set<Tick> kickSet, bassSet;
    for (const auto& [t, v] : kick) kickSet.insert(t);
    for (const auto& [t, ids] : bass) {
        bassSet.insert(t);
        if (kickSet.count(t)) ++r.shared;
        else ++r.complementary;
    }
    const auto& tm = c.timeMap;
    for (const auto& [t, v] : kick) {
        const auto pos = tm.tickToBar(t);
        const Tick beat = tm.ticksPerBeat(pos.bar);
        const bool accent = (beat > 0 && pos.tickInBar % beat == 0) || v >= 100;
        if (!accent) continue;
        ++r.kickAccents;
        if (bassSet.count(t) || bassSet.empty()) continue;
        auto it = bassSet.lower_bound(t);
        Tick best = -1;
        if (it != bassSet.end()) best = *it;
        if (it != bassSet.begin()) {
            const Tick before = *std::prev(it);
            if (best < 0 || t - before <= best - t) best = before;  // ties: the earlier onset
        }
        const Tick d = std::llabs(best - t);
        if (d < 1 || d > beat / 2 - 1) continue;
        Finding f;
        f.code = "rhythm.accent_displaced";
        f.severity = FindingSeverity::Hard;
        f.status = FindingStatus::Violated;
        f.requested = "bass onset on the kick accent at tick " + std::to_string(t);
        f.actual = "nearest bass onset at tick " + std::to_string(best);
        f.evidence = "notes";
        f.location = locateNotes(c, bassTrack, bass[best], std::min(t, best), std::max(t, best) + 1);
        f.message = "a kick accent has a bass onset " + std::to_string(d) + " tick(s) " + (best > t ? "late" : "early") + " and none on it";
        f.extra["distance_ticks"] = Json(static_cast<std::int64_t>(d));
        f.extra["kick_tick"] = Json(static_cast<std::int64_t>(t));
        r.findings.push_back(std::move(f));
    }
    r.identical = !kickSet.empty() && kickSet == bassSet;
    if (r.identical) {
        Finding f;
        f.code = "rhythm.identical_rhythm";
        f.severity = FindingSeverity::Advisory;
        f.status = FindingStatus::Violated;
        f.requested = "bass rhythm related to, not equal to, the kick rhythm";
        f.actual = "bass onsets equal the kick onsets";
        f.evidence = "notes";
        std::vector<StableId> ids;
        for (const auto& [t, v] : bass) ids.insert(ids.end(), v.begin(), v.end());
        f.location = locateNotes(c, bassTrack, ids, *bassSet.begin(), *bassSet.rbegin() + 1);
        f.message = "the bass plays exactly the kick rhythm (advice: add complementary onsets or leave space)";
        f.extra["onsets"] = Json(static_cast<std::int64_t>(bassSet.size()));
        r.findings.push_back(std::move(f));
    }
    return r;
}

}  // namespace

KickBassRelationship kickBassRelationship(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd) {
    return relationship(c, kickTrack, bassTrack, spanStart, spanEnd, [](const Note& x) { return x.pitch == 35 || x.pitch == 36; });
}

// MG-1687 kick rule.
KickRule kickRuleOf(const Composition& c) {
    KickRule r;
    const auto it = c.metadata.find("analysis.kick_keys");
    if (it == c.metadata.end()) return r;
    std::vector<int> keys;
    bool ok = true;
    std::string item;
    auto take = [&](std::string t) {
        while (!t.empty() && t.front() == ' ') t.erase(t.begin());
        while (!t.empty() && t.back() == ' ') t.pop_back();
        if (t.empty() || t.size() > 3 || t.find_first_not_of("0123456789") != std::string::npos) { ok = false; return; }
        const int k = std::stoi(t);
        if (k > 127) { ok = false; return; }
        if (std::find(keys.begin(), keys.end(), k) == keys.end()) keys.push_back(k);
    };
    for (const char ch : it->second) {
        if (ch == ',') { take(item); item.clear(); }
        else item += ch;
    }
    take(item);
    if (!ok) { r.invalid = true; return r; }
    std::stable_sort(keys.begin(), keys.end());  // the order is total either way (unspecified-order guard)
    r.declared = true;
    r.keys = std::move(keys);
    return r;
}

bool isKickNamedTrack(const Track& t) {
    for (const std::string* text : {&t.name, &t.group})
        for (const auto& w : words(*text))
            if (w == "kick" || w == "kicks") return true;
    return false;
}

bool isKickNote(const Track& t, const Note& n, const KickRule& rule) {
    if (isKickNamedTrack(t)) return true;
    if (rule.declared) return std::find(rule.keys.begin(), rule.keys.end(), n.pitch) != rule.keys.end();
    return n.pitch == 35 || n.pitch == 36;
}

std::string kickRuleText(const KickRule& rule) {
    if (rule.declared) {
        std::string k;
        for (const int x : rule.keys) k += (k.empty() ? "" : ",") + std::to_string(x);
        return "declared keys " + k;
    }
    return rule.invalid ? "GM 35/36; analysis.kick_keys ignored (not a list of keys 0..127)" : "GM 35/36";
}

KickBassRelationship kickBassRelationshipV2(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd) {
    const KickRule rule = kickRuleOf(c);
    const auto n = static_cast<int>(c.tracks.size());
    if (kickTrack < 0 || kickTrack >= n) return {};
    const Track& kt = c.tracks[static_cast<std::size_t>(kickTrack)];
    auto r = relationship(c, kickTrack, bassTrack, spanStart, spanEnd, [&](const Note& x) { return isKickNote(kt, x, rule); });
    r.version = 2;
    return r;
}

std::vector<ArticulationViolation> articulationOracle(const std::vector<Note>& before, const std::vector<Note>& after, Tick spanStart,
                                                      Tick spanEnd) {
    std::vector<ArticulationViolation> v;
    std::map<StableId, const Note*> prior;
    for (const auto& n : before) prior[n.id] = &n;
    std::set<StableId> seen;
    for (const auto& n : after) {
        seen.insert(n.id);
        if (n.duration <= 0) v.push_back({"articulation.nonpositive_duration", n.id, n.start});
        auto it = prior.find(n.id);
        if (it == prior.end()) {
            v.push_back({"articulation.boundary_drift", n.id, n.start});
            continue;
        }
        const Note& b = *it->second;
        const bool inSpan = b.start >= spanStart && b.start < spanEnd;
        if (n.start != b.start || n.pitch != b.pitch)
            v.push_back({"articulation.boundary_drift", n.id, n.start});
        else if (!inSpan && (n.duration != b.duration || n.velocity != b.velocity))
            v.push_back({"articulation.boundary_drift", n.id, n.start});
        else if (inSpan && n.start + n.duration > spanEnd && b.start + b.duration <= spanEnd)
            v.push_back({"articulation.boundary_drift", n.id, n.start});
    }
    for (const auto& b : before)
        if (!seen.count(b.id)) v.push_back({"articulation.boundary_drift", b.id, b.start});
    // Same-pitch overlap sweep over the after state.
    std::map<int, std::vector<const Note*>> byPitch;
    for (const auto& n : after) byPitch[n.pitch].push_back(&n);
    for (auto& [pitch, list] : byPitch) {
        std::sort(list.begin(), list.end(), [](const Note* a, const Note* b) { return a->start != b->start ? a->start < b->start : a->id < b->id; });
        Tick reach = -1;
        for (const Note* n : list) {
            if (reach > n->start) v.push_back({"articulation.hanging_note", n->id, n->start});
            reach = std::max(reach, n->start + n->duration);
        }
    }
    return v;
}

}  // namespace mg::analysis
