// MG-1054 (Round 8 F13-a): finding record, location format and actual-event checks. See findings.h.
// Read-only, deterministic, offline, Qt-free.
#include "midigenesis/analysis/findings.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/theory/register_window.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

double round6(double v) { return std::round(v * 1e6) / 1e6; }

std::string numText(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", v);
    return buf;
}

std::string pitchText(int pitch) {  // 60 -> "60 (C4)"
    return std::to_string(pitch) + " (" + theory::spellPitchClass(theory::pc(pitch), false) + std::to_string(pitch / 12 - 1) + ")";
}

std::string meterText(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

// Tracks read by the register and pitch checks: not Drums/Percussion and not on the GM percussion channel.
bool pitchedTrack(const Track& t) { return theory::isPitchedTrack(t) && t.channel != kPercussionChannel; }

Tick songEnd(const Composition& c) {
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    return end;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

std::vector<int> scaleSet(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    if (!s.ok()) return {};
    auto pcs = theory::scalePitchClasses(k.tonic, s.value());
    for (auto& p : pcs) p = theory::pc(p);
    std::sort(pcs.begin(), pcs.end());
    pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
    return pcs;
}

Finding make(const std::string& code, FindingSeverity sev, FindingStatus st, std::string requested, std::string actual, std::string evidence,
             FindingLocation loc, std::string message) {
    Finding f;
    f.code = code;
    f.severity = sev;
    f.status = st;
    f.requested = std::move(requested);
    f.actual = std::move(actual);
    f.evidence = std::move(evidence);
    f.location = std::move(loc);
    f.message = std::move(message);
    return f;
}

FindingLocation noteLocation(const Composition& c, int track, const Note& n) { return locateNotes(c, track, {n.id}, n.start, n.end()); }

// Song-wide location of one tick span (event-map findings).
FindingLocation spanLocation(const Composition& c, Tick start, Tick end) { return locateNotes(c, -1, {}, start, std::max(start, end)); }

StableId firstId(const Finding& f) { return f.location.noteIds.empty() ? 0 : f.location.noteIds.front(); }

// FR-004: order inside one check (track, start tick, note id), then the per-code cap with one findings.truncated.
void finishCheck(const Composition& c, std::vector<Finding>& check, std::vector<Finding>& out) {
    std::stable_sort(check.begin(), check.end(), [](const Finding& a, const Finding& b) {
        if (a.location.track != b.location.track) return a.location.track < b.location.track;
        if (a.location.startTick != b.location.startTick) return a.location.startTick < b.location.startTick;
        return firstId(a) < firstId(b);
    });
    std::map<std::string, std::size_t> seen;
    std::vector<std::string> order;  // codes in first-seen order
    for (auto& f : check) {
        if (seen[f.code]++ == 0) order.push_back(f.code);
        if (seen[f.code] <= kMaxFindingsPerCode) out.push_back(std::move(f));
    }
    for (const auto& code : order) {
        if (seen[code] <= kMaxFindingsPerCode) continue;
        const std::size_t left = seen[code] - kMaxFindingsPerCode;
        Finding t = make("findings.truncated", FindingSeverity::Advisory, FindingStatus::Violated, code, std::to_string(left) + " more",
                         "notes", songLocation(c),
                         code + ": " + std::to_string(left) + " further findings left out after the first " + std::to_string(kMaxFindingsPerCode));
        t.extra["truncated_code"] = Json(code);
        t.extra["count"] = Json(static_cast<std::int64_t>(left));
        out.push_back(std::move(t));
    }
}

// An empty song: one not_estimable record for a note-based check whose input the brief states.
Finding emptyRecord(const Composition& c, const std::string& code, const std::string& requested) {
    Finding f = make(code, FindingSeverity::Advisory, FindingStatus::NotEstimable, requested, "no notes", "notes", songLocation(c),
                     code + ": not estimable, the song has no notes");
    f.extra["reason"] = Json("empty");
    return f;
}

// ---- key ----
void keyCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    const std::string declared = c.keyDeclared ? adherenceKeyText(c.key) : std::string();
    if (!q.key) {
        // FR-010: unstated -> not_stated with the estimated value; never hard.
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        const auto est = estimateKeyWith(c, o);
        const bool defined = est.ok() && est.value().defined && est.value().key;
        Finding f = make("key.mismatch", FindingSeverity::Advisory, FindingStatus::NotStated, "", defined ? adherenceKeyText(*est.value().key) : "not estimable",
                         "notes", songLocation(c), "key not stated by the brief; the notes-only estimate is shown");
        f.extra["label"] = Json("estimated");
        if (defined) f.confidence = round6(*est.value().score);
        check.push_back(std::move(f));
        finishCheck(c, check, out);
        return;
    }
    const KeyVerdict v = keyVerdictNotesOnly(*q.key, c);
    FindingStatus st = v.status == "met" ? FindingStatus::Met
                       : v.status == "violated" ? FindingStatus::Violated
                       : v.status == "ambiguous" ? FindingStatus::Ambiguous
                                                 : FindingStatus::NotEstimable;
    const std::string requested = adherenceKeyText(*q.key);
    const std::string actual = v.realisedText.empty() ? std::string("not estimable") : v.realisedText;
    std::string msg = "key from the notes: " + actual + " (requested " + requested + ", " + v.status + (v.reason.empty() ? "" : ", " + v.reason) + ")";
    if (v.reason == kKeyModeNotJudged) msg = "requested " + requested + ": " + keyModeNotJudgedText(actual);  // MG-4920
    if (!declared.empty() && declared != actual) msg += "; declared key " + declared + " does not count";
    Finding f = make("key.mismatch", FindingSeverity::Hard, st, requested, actual, "notes", songLocation(c), msg);
    if (v.score) f.confidence = round6(*v.score);
    f.extra["declared"] = declared.empty() ? Json() : Json(declared);
    f.extra["reason"] = Json(v.reason);
    f.extra["rule"] = Json(v.rule);
    f.extra["third_share"] = Json(round6(v.thirdShare));
    f.extra["margin"] = v.margin ? Json(round6(*v.margin)) : Json();
    JsonArray tied;
    for (const auto& k : v.tiedKeys) tied.emplace_back(adherenceKeyText(k));
    f.extra["tied_keys"] = Json(std::move(tied));
    if (v.reason == "tie") f.extra["target_in_tie"] = Json(v.targetInTie);
    if (v.reason == "third_poor") f.extra["mode"] = Json("undecided");
    check.push_back(std::move(f));
    finishCheck(c, check, out);
}

// ---- tempo ----
void tempoCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    const Tick end = songEnd(c);
    // Realised events: the last event at a tick wins (time-map rule); none means the default 120 at tick 0.
    std::vector<std::pair<Tick, double>> events;
    for (const auto& t : c.timeMap.tempos()) {
        if (!events.empty() && events.back().first == t.tick) events.back().second = t.bpm();
        else events.emplace_back(t.tick, t.bpm());
    }
    const bool noEvent = events.empty();
    if (noEvent) events.emplace_back(0, 120.0);
    auto evidenceAt = [&](Tick tick) { return (noEvent || (!c.tempoDeclared && tick == 0)) ? std::string("default") : std::string("event_map"); };
    auto valueText = [&](Tick tick, double bpm) {
        const double r = std::round(bpm * 1000.0) / 1000.0;
        return evidenceAt(tick) == "default" ? "default " + numText(r) : numText(r);
    };
    if (!q.tempo) {
        Finding f = make("tempo.mismatch", FindingSeverity::Advisory, FindingStatus::NotStated, "", valueText(events[0].first, events[0].second),
                         evidenceAt(events[0].first), spanLocation(c, 0, end), "tempo not stated by the brief; the realised tempo is shown");
        f.extra["label"] = Json(evidenceAt(events[0].first) == "default" ? "default" : "event_map");
        check.push_back(std::move(f));
        finishCheck(c, check, out);
        return;
    }
    bool any = false;
    for (std::size_t i = 0; i < events.size(); ++i) {
        const auto [tick, bpm] = events[i];
        if (std::fabs(bpm - *q.tempo) <= 0.5) continue;
        any = true;
        const Tick next = i + 1 < events.size() ? events[i + 1].first : std::max(end, tick);
        Finding f = make("tempo.mismatch", FindingSeverity::Hard, FindingStatus::Violated, numText(*q.tempo), valueText(tick, bpm), evidenceAt(tick),
                         spanLocation(c, tick, next),
                         "tempo " + numText(std::round(bpm * 1000.0) / 1000.0) + " BPM from this event, requested " + numText(*q.tempo) + " (within 0.5)");
        f.extra["margin"] = Json(round6(bpm - *q.tempo));
        check.push_back(std::move(f));
    }
    if (!any)
        check.push_back(make("tempo.mismatch", FindingSeverity::Hard, FindingStatus::Met, numText(*q.tempo), valueText(events[0].first, events[0].second),
                             evidenceAt(events[0].first), spanLocation(c, 0, end), "every tempo event lies within 0.5 BPM of the request"));
    finishCheck(c, check, out);
}

// ---- metre ----
void metreCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    const Tick end = songEnd(c);
    std::vector<MeterChange> changes;
    for (const auto& m : c.timeMap.meters()) {
        if (!changes.empty() && changes.back().bar == m.bar) changes.back() = m;
        else changes.push_back(m);
    }
    const bool noEvent = changes.empty();
    if (noEvent) changes.push_back(MeterChange{0, 4, 4});
    const std::string evidence = noEvent ? "default" : "event_map";
    if (!q.metre) {
        Finding f = make("metre.mismatch", FindingSeverity::Advisory, FindingStatus::NotStated, "",
                         (noEvent ? "default " : "") + meterText(changes[0].numerator, changes[0].denominator), evidence, spanLocation(c, 0, end),
                         "metre not stated by the brief; the realised metre is shown");
        f.extra["label"] = Json(noEvent ? "default" : "event_map");
        check.push_back(std::move(f));
        finishCheck(c, check, out);
        return;
    }
    const std::string want = meterText(q.metre->first, q.metre->second);
    bool any = false;
    for (std::size_t i = 0; i < changes.size(); ++i) {
        const auto& m = changes[i];
        if (m.numerator == q.metre->first && m.denominator == q.metre->second) continue;
        any = true;
        const Tick tick = c.timeMap.barToTick(m.bar);
        const Tick next = i + 1 < changes.size() ? c.timeMap.barToTick(changes[i + 1].bar) : std::max(end, tick);
        Finding f = make("metre.mismatch", FindingSeverity::Hard, FindingStatus::Violated, want, meterText(m.numerator, m.denominator), evidence,
                         spanLocation(c, tick, next), "metre " + meterText(m.numerator, m.denominator) + " from bar " + std::to_string(m.bar + 1) + ", requested " + want);
        f.extra["bar"] = Json(m.bar + 1);
        check.push_back(std::move(f));
    }
    if (!any)
        check.push_back(make("metre.mismatch", FindingSeverity::Hard, FindingStatus::Met, want, want, evidence, spanLocation(c, 0, end),
                             "every metre event equals the request"));
    finishCheck(c, check, out);
}

std::vector<TrackRole> allRequiredRoles(const FindingRequest& q) {
    std::vector<TrackRole> roles = q.requiredRoles;
    for (const auto& s : q.sections) roles.insert(roles.end(), s.requiredRoles.begin(), s.requiredRoles.end());
    return roles;
}

bool hasRole(const std::vector<TrackRole>& v, TrackRole r) { return std::find(v.begin(), v.end(), r) != v.end(); }

// ---- register / role ----
void registerRoleCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    const std::vector<TrackRole> required = allRequiredRoles(q);
    if (noteCount(c) == 0) {
        if (!q.roleRanges.empty() || !q.requiredRoles.empty()) check.push_back(emptyRecord(c, "role.missing", "notes of the requested roles"));
        finishCheck(c, check, out);
        return;
    }
    const bool needPercussion = hasRole(required, TrackRole::Drums) || hasRole(required, TrackRole::Percussion);
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        const int track = static_cast<int>(ti);
        const RoleRange* range = nullptr;
        for (const auto& r : q.roleRanges)
            if (r.role == t.role) {
                range = &r;
                break;
            }
        if (range) {
            const std::string want = std::to_string(range->low) + ".." + std::to_string(range->high);
            // MG-1054 amendment 001 (CX013-0021): one advisory summary per ranged track with notes: the actual lowest and
            // highest pitch and the share of sounding time (note ticks) inside the requested range. The per-note hard
            // findings below still decide the failure.
            if (!t.notes.empty()) {
                int lowest = 127, highest = 0, inside = 0;
                Tick s = t.notes.front().start, e = 0;
                std::int64_t ticks = 0, ticksIn = 0;
                for (const auto& n : t.notes) {
                    lowest = std::min(lowest, n.pitch);
                    highest = std::max(highest, n.pitch);
                    s = std::min(s, n.start);
                    e = std::max(e, n.end());
                    ticks += n.duration;
                    const bool in = n.pitch >= range->low && n.pitch <= range->high;
                    inside += in ? 1 : 0;
                    ticksIn += in ? n.duration : 0;
                }
                const bool all = inside == static_cast<int>(t.notes.size());
                const double share = ticks > 0 ? static_cast<double>(ticksIn) / static_cast<double>(ticks) : (all ? 1.0 : 0.0);
                Finding sum = make("register.range_summary", FindingSeverity::Advisory, all ? FindingStatus::Met : FindingStatus::Violated, want,
                                   std::to_string(lowest) + ".." + std::to_string(highest), "notes", locateNotes(c, track, {}, s, e),
                                   roleName(t.role) + " actual range " + pitchText(lowest) + " to " + pitchText(highest) + ", " +
                                       numText(round6(share * 100.0)) + "% of note time inside the requested range " + want);
                sum.extra["low"] = Json(lowest);
                sum.extra["high"] = Json(highest);
                sum.extra["notes"] = Json(static_cast<std::int64_t>(t.notes.size()));
                sum.extra["notes_in_range"] = Json(inside);
                sum.extra["ticks"] = Json(ticks);
                sum.extra["ticks_in_range"] = Json(ticksIn);
                sum.extra["time_in_range"] = Json(round6(share));
                check.push_back(std::move(sum));
            }
            for (const auto& n : t.notes) {
                if (n.pitch >= range->low && n.pitch <= range->high) continue;
                check.push_back(make("register.out_of_range", FindingSeverity::Hard, FindingStatus::Violated, want, pitchText(n.pitch), "notes",
                                     noteLocation(c, track, n), roleName(t.role) + " note " + pitchText(n.pitch) + " outside the requested range " + want));
            }
        } else if (pitchedTrack(t)) {
            const theory::RegisterBand w = theory::roleWindow(t.role);
            if (w.valid()) {
                const std::string want = theory::bandText(w);
                for (const auto& n : t.notes) {
                    if (n.pitch >= w.low && n.pitch <= w.high) continue;
                    check.push_back(make("register.outside_default", FindingSeverity::Advisory, FindingStatus::Violated, want, pitchText(n.pitch), "notes",
                                         noteLocation(c, track, n),
                                         roleName(t.role) + " note " + pitchText(n.pitch) + " outside the role's default register " + want + " (advice)"));
                }
            }
        }
        if (needPercussion && (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) && t.channel != kPercussionChannel) {
            Tick s = 0, e = 0;
            std::vector<StableId> ids;
            if (!t.notes.empty()) {
                s = t.notes.front().start;
                for (const auto& n : t.notes) {
                    s = std::min(s, n.start);
                    e = std::max(e, n.end());
                }
            }
            check.push_back(make("role.channel", FindingSeverity::Hard, FindingStatus::Violated, "channel 10", "channel " + std::to_string(t.channel + 1),
                                 "metadata", locateNotes(c, track, ids, s, e),
                                 roleName(t.role) + " track '" + t.name + "' is on channel " + std::to_string(t.channel + 1) + ", not the GM percussion channel 10"));
        }
    }
    std::set<TrackRole> done;
    for (TrackRole r : q.requiredRoles) {
        if (!done.insert(r).second) continue;
        bool sounding = false;
        for (const auto& t : c.tracks) sounding = sounding || (t.role == r && !t.notes.empty());
        if (sounding) continue;
        check.push_back(make("role.missing", FindingSeverity::Hard, FindingStatus::Violated, roleName(r), "no note", "notes", songLocation(c),
                             "required role " + roleName(r) + " has no track holding a note"));
    }
    finishCheck(c, check, out);
}

// ---- form ----
void formCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    if (noteCount(c) == 0) {
        if (q.lengthBars) check.push_back(emptyRecord(c, "form.truncated", std::to_string(*q.lengthBars) + " bars"));
        finishCheck(c, check, out);
        return;
    }
    const Tick end = songEnd(c);
    if (q.lengthBars) {
        const int want = *q.lengthBars;
        const auto pos = c.timeMap.tickToBar(end);
        const int actual = pos.bar + (pos.tickInBar > 0 ? 1 : 0);
        const Tick wantEnd = c.timeMap.barToTick(want);
        if (actual < want - 1) {
            // Located at the last sounding event: among the notes ending at the song end, the latest start (then the
            // lowest track index, then the lowest note id).
            int bt = -1;
            const Note* best = nullptr;
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
                for (const auto& n : c.tracks[ti].notes) {
                    if (n.end() != end) continue;
                    const bool better = !best || n.start > best->start || (n.start == best->start && static_cast<int>(ti) == bt && n.id < best->id);
                    if (!better) continue;
                    best = &n;
                    bt = static_cast<int>(ti);
                }
            Finding f = make("form.truncated", FindingSeverity::Hard, FindingStatus::Violated, std::to_string(want) + " bars", std::to_string(actual) + " bars",
                             "notes", noteLocation(c, bt, *best),
                             "the notes end in bar " + std::to_string(actual) + ", requested " + std::to_string(want) + " bars");
            f.extra["requested_bars"] = Json(want);
            f.extra["actual_bars"] = Json(actual);
            check.push_back(std::move(f));
        }
        int ft = -1;
        const Note* first = nullptr;
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
            for (const auto& n : c.tracks[ti].notes)
                if (n.start >= wantEnd && (!first || n.start < first->start || (n.start == first->start && static_cast<int>(ti) == ft && n.id < first->id))) {
                    first = &n;
                    ft = static_cast<int>(ti);
                }
        if (first) {
            Finding f = make("form.extra_bars", FindingSeverity::Hard, FindingStatus::Violated, std::to_string(want) + " bars", std::to_string(actual) + " bars",
                             "notes", noteLocation(c, ft, *first),
                             "a note starts in bar " + std::to_string(c.timeMap.tickToBar(first->start).bar + 1) + ", after the requested " +
                                 std::to_string(want) + " bars");
            f.extra["requested_bars"] = Json(want);
            f.extra["actual_bars"] = Json(actual);
            check.push_back(std::move(f));
        } else {
            // MG-4163: a note that starts in time but rings past the requested end by more than one bar (the bar after the
            // end: a held last chord or cymbal is a natural ring-out). Located at the note that ends last (ties: lower track
            // index, then lower note id).
            int lt = -1;
            const Note* last = nullptr;
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
                for (const auto& n : c.tracks[ti].notes)
                    if (!last || n.end() > last->end() || (n.end() == last->end() && static_cast<int>(ti) == lt && n.id < last->id)) {
                        last = &n;
                        lt = static_cast<int>(ti);
                    }
            if (last && last->end() > c.timeMap.barToTick(want + 1)) {
                const auto endPos = c.timeMap.tickToBar(last->end());
                const int endBar = endPos.bar + (endPos.tickInBar > 0 ? 1 : 0);
                Finding f = make("form.extra_bars", FindingSeverity::Hard, FindingStatus::Violated, std::to_string(want) + " bars", std::to_string(actual) + " bars",
                                 "notes", noteLocation(c, lt, *last),
                                 "a note from bar " + std::to_string(c.timeMap.tickToBar(last->start).bar + 1) + " rings to bar " + std::to_string(endBar) +
                                     ", past the requested " + std::to_string(want) + " bars and the one-bar ring-out");
                f.extra["requested_bars"] = Json(want);
                f.extra["actual_bars"] = Json(actual);
                check.push_back(std::move(f));
            }
        }
    }
    // Sections laid out by the brief's own bar counts, in order; a section without bars ends the layout.
    int bar = 0;
    for (const auto& s : q.sections) {
        if (s.bars <= 0) break;
        const Tick st = c.timeMap.barToTick(bar), en = c.timeMap.barToTick(bar + s.bars);
        if (!s.silent) {
            std::set<TrackRole> done;
            for (TrackRole r : s.requiredRoles) {
                if (!done.insert(r).second) continue;
                bool found = false;
                for (const auto& t : c.tracks) {
                    if (t.role != r) continue;
                    for (const auto& n : t.notes) found = found || (n.start >= st && n.start < en);
                }
                if (found) continue;
                FindingLocation loc = spanLocation(c, st, en);
                loc.section = s.label;
                check.push_back(make("form.required_role_missing", FindingSeverity::Hard, FindingStatus::Violated, roleName(r), "no note", "notes", std::move(loc),
                                     "section '" + s.label + "' (bars " + std::to_string(bar + 1) + ".." + std::to_string(bar + s.bars) + ") has no " +
                                         roleName(r) + " note"));
            }
        }
        bar += s.bars;
    }
    finishCheck(c, check, out);
}

// ---- pitch ----
void pitchCheck(const FindingRequest& q, const Composition& c, std::vector<Finding>& out) {
    std::vector<Finding> check;
    if (noteCount(c) == 0) {
        if (q.key || !q.excludedPitchClasses.empty()) check.push_back(emptyRecord(c, "pitch.out_of_key", q.key ? adherenceKeyText(*q.key) : "pitch classes"));
        finishCheck(c, check, out);
        return;
    }
    const std::vector<int> inKey = q.key ? scaleSet(*q.key) : std::vector<int>{};
    auto isIn = [&](int pitch) { return std::binary_search(inKey.begin(), inKey.end(), theory::pc(pitch)); };
    auto excluded = [&](int pitch) { return std::find(q.excludedPitchClasses.begin(), q.excludedPitchClasses.end(), theory::pc(pitch)) != q.excludedPitchClasses.end(); };
    std::vector<StableId> counted;
    Tick cs = 0, ce = 0;
    bool anyCounted = false;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (!pitchedTrack(t)) continue;
        const int track = static_cast<int>(ti);
        std::vector<const Note*> notes;
        for (const auto& n : t.notes) notes.push_back(&n);
        std::stable_sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) {
            if (a->start != b->start) return a->start < b->start;
            if (a->pitch != b->pitch) return a->pitch < b->pitch;
            return a->id < b->id;
        });
        for (std::size_t i = 0; i < notes.size(); ++i) {
            const Note& n = *notes[i];
            if (excluded(n.pitch)) {
                check.push_back(make("pitch.excluded_class", FindingSeverity::Hard, FindingStatus::Violated, "no pitch class " + std::to_string(theory::pc(n.pitch)),
                                     pitchText(n.pitch), "notes", noteLocation(c, track, n),
                                     "note " + pitchText(n.pitch) + " uses the excluded pitch class " + std::to_string(theory::pc(n.pitch))));
                continue;
            }
            if (inKey.empty() || isIn(n.pitch)) continue;
            bool passing = false;
            if (i > 0 && i + 1 < notes.size()) {
                const int a = std::abs(n.pitch - notes[i - 1]->pitch), b = std::abs(notes[i + 1]->pitch - n.pitch);
                const Tick beat = c.timeMap.ticksPerBeat(c.timeMap.tickToBar(n.start).bar);
                passing = isIn(notes[i - 1]->pitch) && isIn(notes[i + 1]->pitch) && a >= 1 && a <= 2 && b >= 1 && b <= 2 && n.duration <= beat;
            }
            if (q.chromaticism == "free" || (q.chromaticism == "passing" && passing)) {
                if (!anyCounted) {
                    cs = n.start;
                    ce = n.end();
                }
                anyCounted = true;
                cs = std::min(cs, n.start);
                ce = std::max(ce, n.end());
                counted.push_back(n.id);
                continue;
            }
            Finding f = make("pitch.out_of_key", FindingSeverity::Advisory, FindingStatus::Violated, adherenceKeyText(*q.key), pitchText(n.pitch), "notes",
                             noteLocation(c, track, n), "note " + pitchText(n.pitch) + " lies outside " + adherenceKeyText(*q.key) + " (advice)");
            f.extra["passing"] = Json(passing);
            check.push_back(std::move(f));
        }
    }
    if (anyCounted) {
        const std::size_t count = counted.size();
        Finding f = make("pitch.chromatic_passing", FindingSeverity::Advisory, FindingStatus::Met, "chromaticism " + q.chromaticism,
                         std::to_string(count) + (q.chromaticism == "free" ? " out-of-key notes" : " chromatic passing notes"), "notes",
                         locateNotes(c, -1, std::move(counted), cs, ce),
                         std::to_string(count) + " out-of-key notes allowed by chromaticism " + q.chromaticism);
        f.extra["count"] = Json(static_cast<std::int64_t>(count));
        check.push_back(std::move(f));
    }
    finishCheck(c, check, out);
}

}  // namespace

std::string findingSeverityName(FindingSeverity s) { return s == FindingSeverity::Hard ? "hard" : "advisory"; }

std::string findingStatusName(FindingStatus s) {
    switch (s) {
        case FindingStatus::Met: return "met";
        case FindingStatus::Violated: return "violated";
        case FindingStatus::Ambiguous: return "ambiguous";
        case FindingStatus::NotEstimable: return "not_estimable";
        case FindingStatus::NotStated: return "not_stated";
    }
    return "violated";
}

std::string locationText(const FindingLocation& l) {
    return (l.track < 0 ? std::string("song") : "T" + std::to_string(l.track)) + ":" + l.position + " [" + std::to_string(l.startTick) + "," +
           std::to_string(l.endTick) + ")";
}

FindingLocation locateNotes(const Composition& c, int track, std::vector<StableId> ids, Tick start, Tick end) {
    FindingLocation l;
    l.track = track >= 0 && static_cast<std::size_t>(track) < c.tracks.size() ? track : -1;
    if (l.track >= 0) {
        l.trackName = c.tracks[static_cast<std::size_t>(l.track)].name;
        l.role = roleName(c.tracks[static_cast<std::size_t>(l.track)].role);
    }
    l.startTick = std::max<Tick>(0, start);
    l.endTick = std::max(l.startTick, end);
    l.position = formatPosition(c.timeMap.positionAt(l.startTick));
    for (const auto& s : c.sections) {
        if (s.bars <= 0) continue;
        if (l.startTick >= c.timeMap.barToTick(s.startBar) && l.startTick < c.timeMap.barToTick(s.startBar + s.bars)) {
            l.section = s.label;
            break;
        }
    }
    std::sort(ids.begin(), ids.end());
    l.noteIds = std::move(ids);
    return l;
}

FindingLocation songLocation(const Composition& c) { return locateNotes(c, -1, {}, 0, songEnd(c)); }

FindingRequest findingRequestFromBrief(const AdherenceBrief& b) {
    FindingRequest q;
    if (b.prompt) {
        q.key = b.prompt->key;
        q.tempo = b.prompt->tempo;
        q.metre = b.prompt->meter;
        q.requiredRoles = b.prompt->instruments;
    }
    if (b.structure) {
        int total = 0;
        bool allBars = !b.structure->sections.empty();
        for (const auto& s : b.structure->sections) {
            FindingSection fs;
            fs.label = s.label;
            fs.bars = s.bars.value_or(0);
            fs.silent = s.silent;
            fs.requiredRoles = s.requiredRoles;
            fs.excludedRoles = s.excludedRoles;
            q.sections.push_back(std::move(fs));
            if (s.bars) total += *s.bars;
            else allBars = false;
        }
        if (allBars) q.lengthBars = total;
        q.requiredRoles.insert(q.requiredRoles.end(), b.structure->requiredRoles.begin(), b.structure->requiredRoles.end());
        q.excludedPitchClasses = b.structure->excludedPitchClasses;
    }
    q.roleRanges = b.roleRanges;
    q.chromaticism = b.chromaticism;
    return q;
}

std::vector<Finding> actualEventFindings(const FindingRequest& request, const Composition& c) {
    std::vector<Finding> out;
    keyCheck(request, c, out);
    tempoCheck(request, c, out);
    metreCheck(request, c, out);
    registerRoleCheck(request, c, out);
    formCheck(request, c, out);
    pitchCheck(request, c, out);
    return out;
}

Json findingJson(const Finding& f) {
    Json o = Json::object();
    if (f.extra.isObject())
        for (const auto& [k, v] : f.extra.asObject()) o[k] = v;
    o["code"] = Json(f.code);
    o["severity"] = Json(findingSeverityName(f.severity));
    o["status"] = Json(findingStatusName(f.status));
    o["requested"] = Json(f.requested);
    o["actual"] = Json(f.actual);
    o["evidence"] = Json(f.evidence);
    if (f.confidence) o["confidence"] = Json(*f.confidence);
    JsonArray ids;
    for (auto id : f.location.noteIds) ids.emplace_back(static_cast<std::int64_t>(id));
    o["location"] = Json(JsonObject{{"track", Json(f.location.track)},
                                    {"track_name", Json(f.location.trackName)},
                                    {"role", Json(f.location.role)},
                                    {"position", Json(f.location.position)},
                                    {"start_tick", Json(static_cast<std::int64_t>(f.location.startTick))},
                                    {"end_tick", Json(static_cast<std::int64_t>(f.location.endTick))},
                                    {"section", Json(f.location.section)},
                                    {"note_ids", Json(std::move(ids))},
                                    {"text", Json(locationText(f.location))}});
    o["message"] = Json(f.message);
    return o;
}

Json findingsJson(const std::vector<Finding>& findings) {
    std::map<std::string, std::int64_t> counts{{"hard", 0}, {"advisory", 0}, {"met", 0}, {"violated", 0}, {"ambiguous", 0}, {"not_estimable", 0}, {"not_stated", 0}};
    JsonArray arr;
    for (const auto& f : findings) {
        ++counts[findingSeverityName(f.severity)];
        ++counts[findingStatusName(f.status)];
        arr.push_back(findingJson(f));
    }
    JsonObject cj;
    for (const auto& [k, v] : counts) cj[k] = Json(v);
    Json out = Json::object();
    out["schema"] = Json(kFindingsSchema);
    out["counts"] = Json(std::move(cj));
    out["findings"] = Json(std::move(arr));
    return out;
}

}  // namespace mg::analysis
