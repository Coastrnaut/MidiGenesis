// NE5' Q10 rebuild, origin assignment and multiset matching (MG-1149 T014, T015, T020; q10-rule-v2 §2-§4).
// Origins come only from raw records (accepted answers, selected delivered tool results, engine output records);
// the sidecar is never read here. The merged-score log only places a difference before or after export (its flag).
#include <algorithm>
#include <deque>

#include "../fileformat/sha256.h"
#include "../fileformat/smf.h"
#include "../fileformat/tuples.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

const std::set<std::string> kWhitelist = {"repeat", "loop", "pattern", "merge", "tickconv", "clamp_end"};

std::string tupleText(const Tuple& t) {
    const auto& [role, ch, track, on, off, pitch, vel] = t;
    return role + "/" + std::to_string(ch) + "/" + track + "/" + std::to_string(on) + "/" + std::to_string(off) + "/" +
           std::to_string(pitch) + "/" + std::to_string(vel);
}

std::int64_t roundTick(std::int64_t t, std::int64_t step) {
    if (step <= 1) return t;
    const std::int64_t q = t / step, r = t % step;
    return (q + (2 * r >= step ? 1 : 0)) * step;
}

// Export rules (§4(2)): tick rounding, declared clamp at the song end E, role to track and channel.
bool exportItem(const Song& s, Item& it, Tuple& t) {
    it.note.on = roundTick(it.note.on, s.tickRounding);
    it.note.off = roundTick(it.note.off, s.tickRounding);
    if (it.clamp && s.endTick > 0) {
        if (it.note.on >= s.endTick) return false;
        if (it.note.off > s.endTick) {
            it.note.off = s.endTick;
            it.chain.push_back("clamp_end");
            it.origin = "deterministic_expansion";
        }
    }
    bool mapped = false;
    t = toTuple(s, it.note, mapped);
    return mapped;
}

// Native flag per engine-output kind (q10-cases-v2 flag column, data-model.md vocabulary).
std::string nativeFlag(const Native& n) {
    if (n.kind == "offline_window" || n.kind == "critique_revision") return "route_configuration_defect";
    if (n.kind == "fallback") return n.announced ? "" : "product_defect_silent_fallback";
    return "product_defect";  // skeleton, native_fill, unselected_suggestion
}

// A note on its exported track; `chain` takes the names of the changes, when someone wants them.
struct Placed {
    Tuple* t;
    std::vector<std::string>* chain;
};

// The export's rule for overlapping notes of one pitch on one track (MG-1038 FR-001, research.md R6): the earlier note
// ends one tick before the next start, but lasts at least one tick; a next note that starts at or before that new end
// starts one tick after it and keeps its own end, but lasts at least one tick. Notes in order of start, then as they were added.
void resolveOverlaps(std::vector<Placed> notes) {
    auto key = [](const Placed& p) {
        return std::make_tuple(std::get<2>(*p.t), std::get<1>(*p.t), std::get<5>(*p.t), std::get<3>(*p.t));
    };
    std::stable_sort(notes.begin(), notes.end(), [&](const Placed& a, const Placed& b) { return key(a) < key(b); });
    for (std::size_t i = 1; i < notes.size(); ++i) {
        Tuple& a = *notes[i - 1].t;
        Tuple& b = *notes[i].t;
        if (std::get<1>(a) != std::get<1>(b) || std::get<2>(a) != std::get<2>(b) || std::get<5>(a) != std::get<5>(b)) continue;
        if (std::get<4>(a) <= std::get<3>(b)) continue;
        const std::int64_t end = std::max(std::get<3>(a) + 1, std::get<3>(b) - 1);
        if (end != std::get<4>(a)) {
            std::get<4>(a) = end;
            if (notes[i - 1].chain) notes[i - 1].chain->push_back("smf_overlap_trim");
        }
        if (end >= std::get<3>(b)) {
            std::get<3>(b) = end + 1;
            std::get<4>(b) = std::max(std::get<4>(b), std::get<3>(b) + 1);
            if (notes[i].chain) notes[i].chain->push_back("smf_overlap_shift");
        }
    }
}

}  // namespace

int windowOf(const Song& s, const std::string& role, std::int64_t tick) {
    for (const Window& w : s.windows)
        if (tick >= w.start && tick < w.end && (w.role.empty() || w.role == role)) return w.index;
    return -1;
}

SongResult evaluate(const Case& c) {
    const Song& s = c.song;
    SongResult r;
    r.songId = s.id;
    r.arm = s.arm;
    std::set<int> setAside;
    r.failures = recordCheck(c, setAside);
    const bool allAside = setAside.count(-1) > 0;
    auto aside = [&](const std::string& role, std::int64_t tick) {
        return allAside || setAside.count(windowOf(s, role, tick)) > 0;
    };

    // 1. Rebuild from the accepted answers of windows whose records passed.
    std::vector<Entry> entries;
    bool roleResults = false;
    std::map<Tuple, std::deque<std::string>> rejectedCandidates;  // invalid selected tool results -> reason
    std::set<Tuple> rejectedDrafts, superseded;
    std::set<std::string> referenced;
    std::set<std::string> supersededIds;
    for (const Supersede& x : c.supersedes) supersededIds.insert(x.noteId);
    for (const Answer& a : c.answers) {
        auto bytes = c.answerBytes.find(a.bytesFile);
        if (bytes == c.answerBytes.end() || !bytes->second.first) continue;
        if (a.accepted && (allAside || setAside.count(a.window))) continue;
        ReadResult rr;
        if (readRoleResult(bytes->second.second, a, s, c.receipts, rr)) roleResults = true;
        else rr = readAnswer(bytes->second.second, a.requestId, s, c.receipts);
        for (Item& it : rr.items) {
            Tuple t;
            referenced.insert(it.causeRef);  // a tool result the answer names is never an unselected suggestion
            if (!exportItem(s, it, t)) continue;
            if (!a.accepted) {
                rejectedDrafts.insert(t);
                continue;
            }
            if (!it.rejected.empty()) {
                rejectedCandidates[t].push_back(it.rejected);
                continue;
            }
            if (supersededIds.count(it.noteId)) {
                superseded.insert(t);
                continue;
            }
            if (aside(it.note.role, std::get<3>(t))) continue;
            entries.push_back(Entry{t, it.origin, it.causeRef, it.noteId, it.chain, windowOf(s, it.note.role, std::get<3>(t))});
        }
    }

    // 2. The exported SMF as a multiset (independent reader, MG-1037 reporting pairing, as MG-1148).
    std::map<Tuple, int> smf;
    std::vector<Tuple> asideNotes;  // exported notes of set-aside windows: neighbours for the overlap rule only
    std::map<std::string, std::string> trackRole;
    for (const auto& [role, out] : s.roles) trackRole[out.track] = role;
    if (c.smfPresent) {
        try {
            const oracle::SmfFile f = oracle::parseSmf(c.smfBytes);
            for (std::size_t ti = 0; ti < f.tracks.size(); ++ti) {
                std::string name = "#" + std::to_string(ti);
                for (const oracle::Event& e : f.tracks[ti])
                    if (e.kind == oracle::EvKind::Meta && e.type == 3) {
                        name = e.data;
                        break;
                    }
                const auto it = trackRole.find(name);
                const std::string role = it == trackRole.end() ? "unmapped" : it->second;
                for (const oracle::PairedNote& n : oracle::pairNotes(f.tracks[ti], static_cast<int>(ti)).notes) {
                    if (n.closedAtEnd) continue;
                    const Tuple t{role, n.ch, name, n.on, n.off, n.key, n.vel};
                    if (aside(role, n.on)) asideNotes.push_back(t);
                    else ++smf[t];
                }
            }
        } catch (const oracle::SmfError& e) {
            r.failures.push_back(Failure{"rebuild", "multiset_differs", -1, "", std::string("smf refused: ") + e.what(),
                                         "model", "product_defect_exporter"});
        }
    }

    // 3. Supporting records for the extras: engine output, unselected delivered tool results, the merged score. For a
    // role-result folder the export's overlap rule runs over everything that stood on the exported tracks (MG-5365).
    std::vector<std::pair<Tuple, const Native*>> nativeNotes;
    for (const Native& n : c.natives)
        for (const Note& note : n.notes) {
            bool mapped = false;
            nativeNotes.emplace_back(toTuple(s, note, mapped), &n);
        }
    if (roleResults) {
        std::vector<Placed> track;
        for (Entry& e : entries) track.push_back(Placed{&e.t, &e.chain});
        for (auto& [t, n] : nativeNotes)
            if (n->kind == "offline_window") track.push_back(Placed{&t, nullptr});
        for (Tuple& t : asideNotes) track.push_back(Placed{&t, nullptr});
        resolveOverlaps(std::move(track));
    }
    std::map<Tuple, std::vector<Entry>> rebuild;
    for (const Entry& e : entries) rebuild[e.t].push_back(e);
    std::map<Tuple, std::deque<const Native*>> natives;
    for (const auto& [t, n] : nativeNotes) natives[t].push_back(n);
    std::map<Tuple, int> unselected;
    if (s.arm != "P+")
        for (const Receipt& rc : c.receipts)
            if (!referenced.count(rc.resultId) && rc.deliveredBefore && rc.songId == s.id && rc.arm == s.arm)
                for (const Note& note : rc.notes) {
                    bool mapped = false;
                    ++unselected[toTuple(s, note, mapped)];
                }
    std::map<Tuple, int> merged;
    std::set<Tuple> undeclaredTransform;
    std::vector<Tuple> mergedNotes;
    for (const Merged& m : c.merged) {
        bool mapped = false;
        mergedNotes.push_back(toTuple(s, m.note, mapped));
    }
    if (roleResults) {
        std::vector<Placed> track;
        for (Tuple& t : mergedNotes) track.push_back(Placed{&t, nullptr});
        resolveOverlaps(std::move(track));
    }
    for (std::size_t i = 0; i < c.merged.size(); ++i) {
        const Merged& m = c.merged[i];
        const Tuple& t = mergedNotes[i];
        if (aside(m.note.role, std::get<3>(t))) continue;
        ++merged[t];
        for (const std::string& k : m.transforms)
            if (!kWhitelist.count(k)) undeclaredTransform.insert(t);
    }
    const bool crash = std::find(c.run.events.begin(), c.run.events.end(), "crash_merge_export") != c.run.events.end();

    // 4. Compare with multiplicity; label every exported note.
    std::set<Tuple> all;
    for (const auto& kv : rebuild) all.insert(kv.first);
    for (const auto& kv : smf) all.insert(kv.first);
    std::vector<std::pair<Entry, int>> exported;
    std::set<int> rebuildFailed;
    for (const Tuple& t : all) {
        const auto rbIt = rebuild.find(t);
        const int rb = rbIt == rebuild.end() ? 0 : static_cast<int>(rbIt->second.size());
        const int sm = smf.count(t) ? smf[t] : 0;
        const int mg = merged.count(t) ? merged[t] : 0;
        const int w = windowOf(s, std::get<0>(t), std::get<3>(t));
        for (int k = 0; k < std::min(rb, sm); ++k) {
            exported.emplace_back(rbIt->second[static_cast<std::size_t>(k)], k);
            ++r.originCounts[rbIt->second[static_cast<std::size_t>(k)].origin];
        }
        for (int k = sm; k < rb; ++k) {
            const std::string fl = mg >= rb ? (crash ? "product_defect_partial_export" : "product_defect_exporter")
                                            : "product_defect";
            r.failures.push_back(Failure{"rebuild", "multiset_differs", w, tupleText(t), "in the rebuild, not in the SMF",
                                         "model", fl});
            rebuildFailed.insert(w);
        }
        for (int k = rb; k < sm; ++k) {
            std::string origin, reason, fl;
            if (natives.count(t) && !natives[t].empty()) {
                const Native* n = natives[t].front();
                natives[t].pop_front();
                origin = (n->kind == "fallback" && !n->announced) ? "silent_fallback" : "native_autonomous";
                fl = nativeFlag(*n);
            } else if (unselected[t] > 0) {
                --unselected[t];
                origin = "native_autonomous";
                fl = "product_defect";
            } else if (rejectedCandidates.count(t) && !rejectedCandidates[t].empty()) {
                reason = rejectedCandidates[t].front();
                rejectedCandidates[t].pop_front();
            } else if (mg > rb) {
                fl = "product_defect";
                reason = rejectedDrafts.count(t) ? "rejected_draft"
                         : undeclaredTransform.count(t) ? "undeclared_transform"
                         : superseded.count(t) ? "superseded_draft"
                         : rb > 0 ? "multiplicity_exhausted"
                                  : "no_match";
            } else {
                fl = "product_defect_exporter";
                reason = rb > 0 ? "multiplicity_exhausted" : "no_match";
            }
            if (origin.empty()) {
                ++r.unattributed;
                ++r.unattributedReasons[reason];
                ++r.originCounts["unattributed"];
            } else {
                ++r.originCounts[origin];
            }
            r.failures.push_back(Failure{"rebuild", "non_qualifying_origin", w, tupleText(t),
                                         origin.empty() ? "unattributed:" + reason : origin, "model", fl});
            rebuildFailed.insert(w);
        }
    }

    // 5. Sidecar check only for windows whose records and rebuild passed (research.md R6).
    std::set<int> checked;
    if (!allAside)
        for (const Window& win : s.windows)
            if (!setAside.count(win.index) && !rebuildFailed.count(win.index)) checked.insert(win.index);
    auto side = sidecarCheck(c, exported, checked);
    r.failures.insert(r.failures.end(), side.begin(), side.end());
    std::sort(r.failures.begin(), r.failures.end());
    classify(r);
    return r;
}

}  // namespace ne5::q10
