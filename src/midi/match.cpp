// MG-3676: the versioned note matcher mg.match/1 (see match.h).
#include "midigenesis/midi/match.h"

#include <algorithm>
#include <charconv>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace mg::midi {
namespace {

constexpr const char* kHookLabel = "lead/hook replaced";

// Python's repr of a float (shortest round trip; a whole number gets ".0"), as the review scripts print bar and beat.
std::string pyFloat(double v) {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v);
    std::string s(buf, r.ptr);
    if (s.find_first_of(".eEn") == std::string::npos) s += ".0";
    return s;
}
std::string pyValue(const Json& v) {
    if (v.isNull()) return "None";
    if (v.isString()) return v.asString();
    if (v.isNumber() && v.type() == Json::Type::Double) return pyFloat(v.asDouble());
    if (v.isNumber()) return std::to_string(v.asInt());
    return v.dump();
}
std::string pyKeys(const std::vector<std::optional<int>>& keys) {
    std::string s = "[";
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i) s += ", ";
        s += keys[i] ? std::to_string(*keys[i]) : "None";
    }
    return s + "]";
}
std::string pyIntList(const Json& list) {
    std::string s = "[";
    bool first = true;
    if (list.isArray())
        for (const auto& x : list.asArray()) {
            if (!first) s += ", ";
            first = false;
            s += pyValue(x);
        }
    return s + "]";
}

}  // namespace

Result<Matcher> matcherOf(std::string_view mode, int version) {
    if (version != 1) return Error{"match.mode", "mg.match/1 knows version 1 only, not " + std::to_string(version)};
    Matcher m;
    if (mode == "identity") {
        m.mode = MatchMode::Identity;
        m.tolerance = 0;
    } else if (mode == "edit-2tick") {
        m.mode = MatchMode::Edit2Tick;
        m.tolerance = 2;
    } else if (mode == "hook-legacy-ppq8") {
        m.mode = MatchMode::HookLegacyPpq8;
        m.tolerance = 0;
    } else {
        return Error{"match.mode", "unknown matcher mode '" + std::string(mode) + "' (identity, edit-2tick, hook-legacy-ppq8)"};
    }
    return m;
}

std::string modeName(MatchMode mode) {
    switch (mode) {
        case MatchMode::Identity: return "identity";
        case MatchMode::Edit2Tick: return "edit-2tick";
        case MatchMode::HookLegacyPpq8: return "hook-legacy-ppq8";
    }
    return "edit-2tick";
}

Json describe(const Matcher& m) {
    Json d = Json::object();
    d["schema"] = kMatchSchema;
    d["mode"] = modeName(m.mode);
    d["version"] = static_cast<std::int64_t>(m.version);
    if (m.mode == MatchMode::HookLegacyPpq8) {
        d["window"] = "ppq/8";
    } else {
        d["tolerance_ticks"] = static_cast<std::int64_t>(m.tolerance);
        if (m.toleranceOverride) d["tolerance_override"] = true;
    }
    return d;
}

Matching matchEvents(const std::vector<NoteEvent>& a, const std::vector<NoteEvent>& b, const Matcher& m) {
    Matching out;
    if (m.mode == MatchMode::Edit2Tick) {
        out.pairing = pairEvents(a, b, m.tolerance);
    } else {  // identity: exact ids only, the first stage of pairEvents
        std::vector<bool> usedA(a.size()), usedB(b.size());
        std::map<std::pair<std::string, std::string>, std::size_t> ids;
        for (std::size_t i = 0; i < a.size(); ++i) ids.emplace(std::make_pair(a[i].trackName, a[i].id), i);
        for (std::size_t j = 0; j < b.size(); ++j)
            if (auto it = ids.find({b[j].trackName, b[j].id}); it != ids.end() && !usedA[it->second]) {
                const std::size_t i = it->second;
                usedA[i] = usedB[j] = true;
                out.pairing.pairs.push_back({i, j, "exact", a[i].velocity != b[j].velocity,
                                             a[i].end - a[i].onset != b[j].end - b[j].onset});
            }
        for (std::size_t i = 0; i < a.size(); ++i) if (!usedA[i]) out.pairing.unresolvedA.push_back(i);
        for (std::size_t j = 0; j < b.size(); ++j) if (!usedB[j]) out.pairing.unresolvedB.push_back(j);
    }
    // Groups: per track, the leftover notes' onsets joined into runs whose neighbouring onsets lie within the tolerance.
    struct Side { std::vector<std::size_t> a, b; };
    std::map<std::string, std::map<Tick, Side>> byTrack;
    for (auto i : out.pairing.unresolvedA) byTrack[a[i].trackName][a[i].onset].a.push_back(i);
    for (auto j : out.pairing.unresolvedB) byTrack[b[j].trackName][b[j].onset].b.push_back(j);
    for (const auto& [track, onsets] : byTrack) {
        // A plain group plus an open flag (not std::optional): GCC 15 -Werror=maybe-uninitialized misreads
        // copy-assignment into an optional holding vectors.
        MatchGroup run;
        bool open = false;
        Tick prev = 0;
        auto close = [&] {
            if (open && !run.a.empty() && !run.b.empty()) {
                run.ambiguous = run.a.size() > 1 || run.b.size() > 1;
                if (run.ambiguous) {
                    out.ambiguousA += run.a.size();
                    out.ambiguousB += run.b.size();
                }
                out.groups.push_back(std::move(run));
            }
            run = MatchGroup{};
            open = false;
        };
        for (const auto& [onset, side] : onsets) {
            if (open && onset - prev > m.tolerance) close();
            if (!open) {
                open = true;
                run.track = track;
                run.firstOnset = onset;
            }
            run.lastOnset = onset;
            run.a.insert(run.a.end(), side.a.begin(), side.a.end());
            run.b.insert(run.b.end(), side.b.begin(), side.b.end());
            prev = onset;
        }
        close();
    }
    for (auto& g : out.groups) {
        std::stable_sort(g.a.begin(), g.a.end());
        std::stable_sort(g.b.begin(), g.b.end());
    }
    return out;
}

Result<Json> hookSurvival(const Json& m, const std::vector<std::uint8_t>& midi, std::string_view oMidiSha256) {
    Matcher hook;
    hook.mode = MatchMode::HookLegacyPpq8;
    hook.tolerance = 0;
    Json out = Json::object();
    out["id"] = m.contains("id") ? m["id"] : Json();
    out["status"] = m.contains("status") ? m["status"] : Json();
    out["lead_track"] = m.contains("lead_track") ? m["lead_track"] : Json();
    out["occurrences"] = static_cast<std::int64_t>(0);
    out["exact"] = static_cast<std::int64_t>(0);
    out["transposed"] = static_cast<std::int64_t>(0);
    out["lost"] = static_cast<std::int64_t>(0);
    out["lost_at"] = Json(JsonArray{});
    out["lost_lines"] = Json(JsonArray{});
    out["survival"] = Json();
    out["label"] = Json();
    out["matcher"] = describe(hook);
    const Json oSha = m.contains("o_midi_sha256") ? m["o_midi_sha256"] : Json();
    if (!oSha.isString() || oSha.asString() != oMidiSha256) {
        out["status"] = "map_mismatch";
        out["reason"] = "the hook map is for another O MIDI";
        return out;
    }
    if (!m.contains("status") || !m["status"].isString() || m["status"].asString() != "mapped") {
        const bool hasReason = m.contains("reason") && m["reason"].isString() && !m["reason"].asString().empty();
        out["reason"] = hasReason ? m["reason"].asString() : std::string("title not mapped");
        return out;
    }
    const Json occ = m.contains("occurrences") && m["occurrences"].isArray() ? m["occurrences"] : Json(JsonArray{});
    if (occ.asArray().empty()) {
        out["reason"] = "the map has no hook occurrence";
        return out;
    }
    if (midi.size() < 14) return Error{"match.hook", "not a MIDI file (no header division)"};
    auto ev = noteEvents(midi);
    if (!ev) return Error{"match.hook", ev.error().message};
    const std::string lead = m.contains("lead_track") && m["lead_track"].isString() ? m["lead_track"].asString() : "";
    std::map<Tick, int> top;  // the lead's highest key per onset, drum channel 10 left out
    for (const auto& e : ev.value())
        if (e.trackName == lead && e.channel != 9) {
            auto [it, fresh] = top.emplace(e.onset, e.pitch);
            if (!fresh) it->second = std::max(it->second, e.pitch);
        }
    std::vector<std::pair<Tick, int>> line(top.begin(), top.end());
    const Tick tol = static_cast<Tick>(((midi[12] << 8) | midi[13]) / 8);
    std::vector<int> intervals;
    if (m.contains("hook_intervals") && m["hook_intervals"].isArray())
        for (const auto& x : m["hook_intervals"].asArray()) intervals.push_back(static_cast<int>(x.asInt()));
    std::int64_t exact = 0, transposed = 0, lost = 0;
    JsonArray lostLines;
    for (const auto& oc : occ.asArray()) {
        std::vector<std::optional<int>> keys;
        if (oc["ticks"].isArray())
            for (const auto& tv : oc["ticks"].asArray()) {
                const Tick t = static_cast<Tick>(tv.asInt());
                auto it = std::lower_bound(line.begin(), line.end(), t - tol,
                                           [](const std::pair<Tick, int>& p, Tick v) { return p.first < v; });
                keys.push_back(it != line.end() && it->first <= t + tol ? std::optional<int>(it->second) : std::nullopt);
            }
        bool same = oc["keys"].isArray() && oc["keys"].asArray().size() == keys.size();
        if (same)
            for (std::size_t i = 0; i < keys.size(); ++i) {
                const Json& want = oc["keys"].asArray()[i];
                if (!keys[i] || !want.isNumber() || want.asInt() != *keys[i]) { same = false; break; }
            }
        bool shifted = !same && std::all_of(keys.begin(), keys.end(), [](const auto& k) { return k.has_value(); });
        if (shifted) {
            std::vector<int> d;
            for (std::size_t i = 1; i < keys.size(); ++i) d.push_back(*keys[i] - *keys[i - 1]);
            shifted = d == intervals;
        }
        if (same) ++exact;
        else if (shifted) ++transposed;
        else {
            ++lost;
            lostLines.push_back("bar " + pyValue(oc.contains("bar") ? oc["bar"] : Json()) + " beat " +
                                pyValue(oc.contains("beat") ? oc["beat"] : Json()) + ": " + pyIntList(oc["keys"]) + " -> " +
                                pyKeys(keys));
        }
    }
    const auto n = static_cast<std::int64_t>(occ.asArray().size());
    out["occurrences"] = n;
    out["exact"] = exact;
    out["transposed"] = transposed;
    out["lost"] = lost;
    out["lost_at"] = Json(JsonArray(lostLines.begin(), lostLines.begin() + std::min<std::size_t>(5, lostLines.size())));
    out["lost_lines"] = Json(lostLines);
    const double survival = static_cast<double>(exact + transposed) / static_cast<double>(n);
    out["survival"] = survival;
    out["label"] = survival == 0 ? Json(kHookLabel) : Json();
    return out;
}

}  // namespace mg::midi
