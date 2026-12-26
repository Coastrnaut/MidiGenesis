// MG-295 MIDI production export (see include/midigenesis/export/production_midi.h). Qt-free; no network.
#include "midigenesis/export/production_midi.h"

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/midi/plan_marks.h"
#include "midigenesis/export/daw_warnings.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <set>
#include <sstream>
#include <system_error>
#include <thread>

#include "midigenesis/core/file_names.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/song_marks.h"

namespace mg::exporter {
namespace fs = std::filesystem;

ProductionOptions defaultProductionOptions(const std::string& name, int ppq) {
    ProductionOptions opt;
    opt.name = name;
    if (auto none = builtinArticulationMap("none", ppq)) opt.articulation = none.value();
    return opt;
}

namespace {

Tick defaultLead(int ppq) { return std::max<Tick>(1, ppq / 16); }

bool idOk(const std::string& s) {
    if (s.empty() || s.size() > 64) return false;
    for (char ch : s)
        if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '.' || ch == '-')) return false;
    return true;
}
bool intIn(const Json& j, std::int64_t lo, std::int64_t hi) { return j.isInt() && j.asInt() >= lo && j.asInt() <= hi; }

std::string displayName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }

// Integer round-half-away-from-zero of num/den (den > 0).
std::int64_t roundDiv(std::int64_t num, std::int64_t den) {
    std::int64_t a = num < 0 ? -num : num;
    std::int64_t q = a / den, r = a % den;
    if (2 * r >= den) ++q;
    return num < 0 ? -q : q;
}

midi::RawEvent chanEvent(Tick t, int kind, int ch, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.tick = t;
    e.status = static_cast<std::uint8_t>(kind | (ch & 0x0F));
    e.data = std::move(data);
    return e;
}

bool sameTarget(const ControlEvent& ce, const ControllerLane& l) {
    switch (l.target) {
        case LaneTarget::Controller: return ce.type == ControlType::ControlChange && ce.a == l.controller;
        case LaneTarget::PitchBend: return ce.type == ControlType::PitchBend;
        case LaneTarget::ChannelPressure: return ce.type == ControlType::ChannelPressure;
    }
    return false;
}
ControlEvent laneControl(const ControllerLane& l, const LanePoint& p) {
    switch (l.target) {
        case LaneTarget::Controller: return {p.tick, ControlType::ControlChange, l.controller, p.value};
        case LaneTarget::PitchBend: return {p.tick, ControlType::PitchBend, 0, p.value};
        case LaneTarget::ChannelPressure: return {p.tick, ControlType::ChannelPressure, 0, p.value};
    }
    return {};
}
}  // namespace

bool ArticulationMap::isNone() const {
    for (const auto& e : entries)
        if (e.mode != ArticulationMode::None) return false;
    return true;
}

std::vector<std::string> builtinArticulationProfiles() { return {"none", "keyswitch-basic", "cc-basic"}; }

bool isReservedController(int c) { return c == 0 || c == 32 || c == 6 || c == 38 || (c >= 96 && c <= 101) || c >= 120; }

Result<ArticulationMap> builtinArticulationMap(const std::string& name, int ppq) {
    ArticulationMap m;
    m.id = name;
    m.leadTicks = m.lengthTicks = defaultLead(ppq);
    m.velocity = 100;
    if (name == "none") return m;
    if (name == "keyswitch-basic") {
        for (int i = 0; i < kArticulationCount; ++i) m.entries[i] = {ArticulationMode::Keyswitch, 24 + i, 0, 0};
        return m;
    }
    if (name == "cc-basic") {
        for (int i = 0; i < kArticulationCount; ++i) m.entries[i] = {ArticulationMode::Controller, 0, 20, 20 * i};
        return m;
    }
    return Result<ArticulationMap>::fail("artmap.unknown_profile", "unknown articulation profile '" + name + "' (none, keyswitch-basic, cc-basic or a map file)");
}

Result<ArticulationMap> parseArticulationMap(const std::string& text, int ppq) {
    using R = Result<ArticulationMap>;
    if (text.size() > kMaxProductionJsonBytes) return R::fail("artmap.too_large", "articulation map exceeds 1 MiB");
    auto j = Json::parse(text);
    if (!j || !j.value().isObject()) return R::fail("artmap.parse", "articulation map is not a JSON object");
    const Json& d = j.value();
    if (d["format"].asString() != "mg.articulation_map") return R::fail("artmap.format", "format must be mg.articulation_map");
    if (!d["version"].isInt() || d["version"].asInt() != 1) return R::fail("artmap.version", "unsupported articulation map version (expected 1)");
    ArticulationMap m;
    m.id = d["id"].asString();
    if (!idOk(m.id)) return R::fail("artmap.range", "id must be 1..64 characters [A-Za-z0-9_.-]");
    const std::int64_t maxTicks = static_cast<std::int64_t>(ppq) * 4;
    m.leadTicks = m.lengthTicks = defaultLead(ppq);
    if (d.contains("lead_ticks")) {
        if (!intIn(d["lead_ticks"], 0, maxTicks)) return R::fail("artmap.range", "lead_ticks must be 0..4 beats");
        if (d["lead_ticks"].asInt() > 0) m.leadTicks = d["lead_ticks"].asInt();
    }
    m.lengthTicks = m.leadTicks;
    if (d.contains("length_ticks")) {
        if (!intIn(d["length_ticks"], 0, maxTicks)) return R::fail("artmap.range", "length_ticks must be 0..4 beats");
        if (d["length_ticks"].asInt() > 0) m.lengthTicks = d["length_ticks"].asInt();
    }
    if (d.contains("velocity")) {
        if (!intIn(d["velocity"], 1, 127)) return R::fail("artmap.range", "velocity must be 1..127");
        m.velocity = static_cast<int>(d["velocity"].asInt());
    }
    if (!d["articulations"].isObject()) return R::fail("artmap.format", "articulations must be an object");
    std::set<int> pitches;
    for (const auto& [key, v] : d["articulations"].asObject()) {
        int idx = -1;
        for (int i = 0; i < kArticulationCount; ++i)
            if (key == kArticulationNames[i]) idx = i;
        if (idx < 0) return R::fail("artmap.unknown_articulation", "unknown articulation '" + key + "'");
        if (!v.isObject()) return R::fail("artmap.format", "mapping for '" + key + "' must be an object");
        std::string mode = v["mode"].asString();
        ArticulationMapping e;
        if (mode == "none") {
        } else if (mode == "keyswitch") {
            if (!intIn(v["pitch"], 0, 127)) return R::fail("artmap.range", "keyswitch pitch for '" + key + "' must be 0..127");
            e = {ArticulationMode::Keyswitch, static_cast<int>(v["pitch"].asInt()), 0, 0};
            if (!pitches.insert(e.pitch).second) return R::fail("artmap.duplicate_pitch", "keyswitch pitch " + std::to_string(e.pitch) + " used twice");
        } else if (mode == "cc") {
            if (intIn(v["controller"], 0, 127) && isReservedController(static_cast<int>(v["controller"].asInt())))
                return R::fail("artmap.reserved_controller", "controller " + std::to_string(v["controller"].asInt()) + " is reserved (bank select, data entry, RPN/NRPN or channel mode)");
            if (!intIn(v["controller"], 0, 119) || !intIn(v["value"], 0, 127))
                return R::fail("artmap.range", "controller for '" + key + "' must be 0..119 with value 0..127");
            e = {ArticulationMode::Controller, 0, static_cast<int>(v["controller"].asInt()), static_cast<int>(v["value"].asInt())};
        } else {
            return R::fail("artmap.bad_mode", "mode for '" + key + "' must be none, keyswitch or cc");
        }
        m.entries[idx] = e;
    }
    return m;
}

std::string ControllerLane::targetName() const {
    switch (target) {
        case LaneTarget::Controller: return "cc:" + std::to_string(controller);
        case LaneTarget::PitchBend: return "pitch_bend";
        case LaneTarget::ChannelPressure: return "channel_pressure";
    }
    return "";
}

std::vector<LanePoint> renderLane(const ControllerLane& l) {
    std::vector<LanePoint> out;
    auto push = [&](Tick t, int v) { if (out.empty() || out.back().value != v) out.push_back({t, v}); };
    if (l.points.empty()) return out;
    if (l.interpolation == LaneInterpolation::Linear) {
        const Tick r = std::max<Tick>(1, l.resolutionTicks);
        for (std::size_t i = 0; i + 1 < l.points.size(); ++i) {
            const auto& a = l.points[i];
            const auto& b = l.points[i + 1];
            for (Tick t = a.tick; t < b.tick; t += r)
                push(t, a.value + static_cast<int>(roundDiv(static_cast<std::int64_t>(b.value - a.value) * (t - a.tick), b.tick - a.tick)));
        }
        push(l.points.back().tick, l.points.back().value);
    } else {
        for (const auto& p : l.points) push(p.tick, p.value);
    }
    return out;
}

Result<std::vector<ControllerLane>> parseControllerLanes(const std::string& text, const Composition& c) {
    using R = Result<std::vector<ControllerLane>>;
    if (text.size() > kMaxProductionJsonBytes) return R::fail("lanes.too_large", "lanes file exceeds 1 MiB");
    auto j = Json::parse(text);
    if (!j || !j.value().isObject()) return R::fail("lanes.parse", "lanes file is not a JSON object");
    const Json& d = j.value();
    if (d["format"].asString() != "mg.controller_lanes") return R::fail("lanes.format", "format must be mg.controller_lanes");
    if (!d["version"].isInt() || d["version"].asInt() != 1) return R::fail("lanes.version", "unsupported lanes version (expected 1)");
    if (!d["lanes"].isArray()) return R::fail("lanes.format", "lanes must be an array");
    const auto& arr = d["lanes"].asArray();
    if (arr.size() > kMaxLanes) return R::fail("lanes.too_many", "at most 64 lanes");
    const int ppq = c.timeMap.ppq();
    const Tick end = c.endTick();
    std::vector<ControllerLane> lanes;
    std::size_t events = 0;
    for (std::size_t li = 0; li < arr.size(); ++li) {
        const Json& v = arr[li];
        const std::string where = "lane " + std::to_string(li + 1);
        if (!v.isObject()) return R::fail("lanes.format", where + " must be an object");
        ControllerLane l;
        const Json& tr = v["track"];
        if (tr.isInt()) {
            if (tr.asInt() < 1 || tr.asInt() > static_cast<std::int64_t>(c.tracks.size())) return R::fail("lanes.unknown_track", where + ": no track " + std::to_string(tr.asInt()));
            l.trackIndex = static_cast<std::size_t>(tr.asInt() - 1);
        } else if (tr.isString()) {
            int found = 0;
            for (std::size_t i = 0; i < c.tracks.size(); ++i)
                if (displayName(c.tracks[i]) == tr.asString()) { l.trackIndex = i; ++found; }
            if (found == 0) return R::fail("lanes.unknown_track", where + ": no track named '" + tr.asString() + "'");
            if (found > 1) return R::fail("lanes.ambiguous_track", where + ": several tracks named '" + tr.asString() + "'");
        } else {
            return R::fail("lanes.unknown_track", where + ": track must be a 1-based index or a name");
        }
        const std::string target = v["target"].asString();
        int lo = 0, hi = 127;
        if (target == "pitch_bend") { l.target = LaneTarget::PitchBend; lo = -8192; hi = 8191; }
        else if (target == "channel_pressure") l.target = LaneTarget::ChannelPressure;
        else if (target.rfind("cc:", 0) == 0 && target.size() > 3 && target.size() <= 6 && target.find_first_not_of("0123456789", 3) == std::string::npos) {
            l.target = LaneTarget::Controller;
            l.controller = std::stoi(target.substr(3));
            if (l.controller > 127) return R::fail("lanes.bad_target", where + ": controller must be 0..119");
            if (isReservedController(l.controller)) return R::fail("lanes.reserved_controller", where + ": controller " + std::to_string(l.controller) + " is reserved (bank select, data entry, RPN/NRPN or channel mode)");
        } else {
            return R::fail("lanes.bad_target", where + ": target must be cc:N, pitch_bend or channel_pressure");
        }
        const std::string interp = v.contains("interpolation") ? v["interpolation"].asString() : "step";
        if (interp == "step") l.interpolation = LaneInterpolation::Step;
        else if (interp == "linear") l.interpolation = LaneInterpolation::Linear;
        else return R::fail("lanes.bad_interpolation", where + ": interpolation must be step or linear");
        l.resolutionTicks = std::max(1, ppq / 8);
        if (v.contains("resolution_ticks")) {
            if (!intIn(v["resolution_ticks"], 1, static_cast<std::int64_t>(ppq) * 16)) return R::fail("lanes.bad_resolution", where + ": resolution_ticks must be 1..16 beats");
            l.resolutionTicks = v["resolution_ticks"].asInt();
        }
        l.replace = v["replace"].asBool(false);
        if (!v["points"].isArray() || v["points"].asArray().empty()) return R::fail("lanes.no_points", where + ": at least one point required");
        for (const auto& p : v["points"].asArray()) {
            LanePoint lp;
            if (p["tick"].isInt()) lp.tick = p["tick"].asInt();
            else if (p["bar"].isInt() && p["bar"].asInt() >= 1 && p["bar"].asInt() <= 100000) lp.tick = c.timeMap.barToTick(static_cast<int>(p["bar"].asInt() - 1));
            else return R::fail("lanes.range", where + ": each point needs an integer tick or a 1-based bar");
            if (lp.tick < 0 || lp.tick > end) return R::fail("lanes.range", where + ": point at tick " + std::to_string(lp.tick) + " is outside the song (0.." + std::to_string(end) + ")");
            if (!intIn(p["value"], lo, hi)) return R::fail("lanes.range", where + ": value must be " + std::to_string(lo) + ".." + std::to_string(hi));
            lp.value = static_cast<int>(p["value"].asInt());
            if (!l.points.empty() && lp.tick <= l.points.back().tick) return R::fail("lanes.order", where + ": points must be strictly increasing in time");
            l.points.push_back(lp);
        }
        // Count rendered events without materialising very large lanes.
        if (l.interpolation == LaneInterpolation::Linear) {
            for (std::size_t i = 0; i + 1 < l.points.size(); ++i)
                events += static_cast<std::size_t>((l.points[i + 1].tick - l.points[i].tick + l.resolutionTicks - 1) / l.resolutionTicks);
            events += 1;
        } else {
            events += l.points.size();
        }
        if (events > kMaxLaneEvents) return R::fail("lanes.too_many_events", "lanes would render more than 200000 events");
        lanes.push_back(std::move(l));
    }
    return lanes;
}

// ---------------- build ----------------
Result<ProductionSmf> buildProductionSmf(const Composition& src, const ProductionOptions& opt) {
    using R = Result<ProductionSmf>;
    Composition c = src;  // export-time copy; the project is never modified
    const ArticulationMap& map = opt.articulation;
    const Tick lead = std::max<Tick>(1, map.leadTicks);
    const Tick length = std::max<Tick>(1, map.lengthTicks);
    std::set<int> ksPitches;
    for (const auto& e : map.entries)
        if (e.mode == ArticulationMode::Keyswitch) ksPitches.insert(e.pitch);

    ProductionSmf out;
    out.stems.resize(c.tracks.size());
    // Lanes: validate overlaps and conflicts, then merge into the copy's controls.
    for (std::size_t i = 0; i < opt.lanes.size(); ++i) {
        const auto& l = opt.lanes[i];
        if (l.trackIndex >= c.tracks.size() || l.points.empty()) return R::fail("lanes.unknown_track", "lane " + std::to_string(i + 1) + " has no valid track");
        const Tick a0 = l.points.front().tick, a1 = l.points.back().tick;
        for (std::size_t k = 0; k < i; ++k) {
            const auto& o = opt.lanes[k];
            if (o.trackIndex == l.trackIndex && o.targetName() == l.targetName() && !(o.points.back().tick < a0 || a1 < o.points.front().tick))
                return R::fail("lanes.duplicate_target", "lanes " + std::to_string(k + 1) + " and " + std::to_string(i + 1) + " overlap on " + l.targetName());
        }
        if (l.target == LaneTarget::Controller) {
            for (const auto& e : map.entries)
                if (e.mode == ArticulationMode::Controller && e.controller == l.controller && c.tracks[l.trackIndex].channel != kPercussionChannel)
                    return R::fail("lanes.conflict", "lane " + std::to_string(i + 1) + " uses controller " + std::to_string(l.controller) + ", which the articulation map also writes");
        }
        auto& controls = c.tracks[l.trackIndex].controls;
        auto inRange = [&](const ControlEvent& ce) { return sameTarget(ce, l) && ce.tick >= a0 && ce.tick <= a1; };
        if (std::any_of(controls.begin(), controls.end(), inRange)) {
            if (!l.replace)
                return R::fail("lanes.conflict", "lane " + std::to_string(i + 1) + " (" + l.targetName() + ") overlaps existing events on track '" + displayName(c.tracks[l.trackIndex]) + "'; set replace to true");
            controls.erase(std::remove_if(controls.begin(), controls.end(), inRange), controls.end());
        }
    }
    for (const auto& l : opt.lanes) {
        auto pts = renderLane(l);
        auto& st = out.stems[l.trackIndex].laneEvents;
        st.emplace_back(l.targetName(), static_cast<int>(pts.size()));
        out.laneEvents += static_cast<int>(pts.size());
        for (const auto& p : pts) c.tracks[l.trackIndex].controls.push_back(laneControl(l, p));
    }
    // Articulations: collisions and controller conflicts first; controller events go into the copy's controls.
    struct Ks { Tick on, off; int pitch; };
    std::vector<std::vector<Ks>> keyswitches(c.tracks.size());
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        auto& t = c.tracks[ti];
        auto& s = out.stems[ti];
        s.trackIndex = ti;
        if (map.isNone()) { s.articulation = "none"; continue; }
        if ((t.channel & 0x0F) == kPercussionChannel) { s.articulation = "skipped_percussion"; continue; }
        s.articulation = "applied";
        for (const auto& n : t.notes)
            if (ksPitches.count(n.pitch))
                return R::fail("articulation.keyswitch_collision", "track '" + displayName(t) + "' plays pitch " + std::to_string(n.pitch) + ", which is a keyswitch of map '" + map.id + "'");
        for (const auto& e : map.entries)
            if (e.mode == ArticulationMode::Controller)
                for (const auto& ce : t.controls)
                    if (ce.type == ControlType::ControlChange && ce.a == e.controller)
                        return R::fail("articulation.controller_conflict", "track '" + displayName(t) + "' already uses controller " + std::to_string(e.controller) + " written by map '" + map.id + "'");
        std::vector<const Note*> notes;
        for (const auto& n : t.notes) notes.push_back(&n);
        std::stable_sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) {
            return a->start != b->start ? a->start < b->start : (a->pitch != b->pitch ? a->pitch < b->pitch : a->id < b->id);
        });
        bool haveState = false;
        Articulation state = Articulation::Normal;
        std::map<int, Tick> lastEnd;
        std::vector<ControlEvent> artControls;
        for (std::size_t i = 0; i < notes.size();) {
            std::size_t j = i;
            const Tick start = notes[i]->start;
            const Articulation art = notes[i]->articulation;
            bool mixed = false;
            while (j < notes.size() && notes[j]->start == start) { mixed = mixed || notes[j]->articulation != art; ++j; }
            if (mixed) ++s.mixedChords;
            i = j;
            if (haveState && art == state) continue;
            haveState = true;
            state = art;
            const auto& m = map.at(art);
            if (m.mode == ArticulationMode::Keyswitch) {
                Ks k{0, 0, m.pitch};
                if (start == 0) {
                    k = {0, length, m.pitch};
                    ++s.keyswitchClamped;
                } else {
                    auto it = lastEnd.find(m.pitch);
                    Tick on = std::max<Tick>({0, start - lead, it == lastEnd.end() ? Tick(0) : it->second});
                    if (on != start - lead) ++s.keyswitchClamped;
                    k = {on, start, m.pitch};
                }
                lastEnd[m.pitch] = k.off;
                keyswitches[ti].push_back(k);
                s.added.push_back({art, m.mode, m.pitch, std::clamp(map.velocity, 1, 127), k.on, k.off});
                ++s.keyswitchCount;
            } else if (m.mode == ArticulationMode::Controller) {
                artControls.push_back({start, ControlType::ControlChange, m.controller, m.value});
                s.added.push_back({art, m.mode, m.controller, m.value, start, start});
                ++s.articulationEvents;
            }
        }
        t.controls.insert(t.controls.end(), artControls.begin(), artControls.end());
        out.keyswitches += s.keyswitchCount;
    }
    // MG-1532: a score stores program changes before controllers of the same time, but a bank select only counts for the
    // program change that follows it.
    if (!map.isNone()) {
        const auto rank = [](const ControlEvent& e) {
            if (e.type == ControlType::ControlChange && (e.a == 0 || e.a == 32)) return 0;
            return e.type == ControlType::ProgramChange ? 1 : 2;
        };
        for (auto& t : c.tracks)
            std::stable_sort(t.controls.begin(), t.controls.end(), [&](const ControlEvent& a, const ControlEvent& b) {
                return a.tick != b.tick ? a.tick < b.tick : rank(a) < rank(b);
            });
    }
    // MG-2112: a track whose last pitch bend is not centre gets a bend back to centre at its end (the later of its last
    // note end and its last bend), so a player is not left detuned. Song file, stems and clips are built from this copy.
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        auto& t = c.tracks[ti];
        const ControlEvent* last = nullptr;
        for (const auto& ce : t.controls)
            if (ce.type == ControlType::PitchBend && (!last || ce.tick >= last->tick)) last = &ce;
        if (!last || last->b == 0) continue;
        Tick at = last->tick;
        for (const auto& n : t.notes) at = std::max(at, n.end());
        t.controls.push_back({at, ControlType::PitchBend, 0, 0});
        out.bendsCentred.push_back("track " + std::to_string(ti + 1) + " \"" + displayName(t) + "\": pitch bend back to centre at tick " + std::to_string(at));
    }
    out.song = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &out.midiReport);
    // MG-2112: a locked track or note reaches the song file unchanged; when the writer would change it, refuse and name it.
    {
        std::size_t locked = 0;
        const midi::SmfOverlapRewrite* first = nullptr;
        for (const auto& rw : out.midiReport.rewrites) {
            if (rw.track < 0 || static_cast<std::size_t>(rw.track) >= c.tracks.size()) continue;
            const auto& t = c.tracks[static_cast<std::size_t>(rw.track)];
            bool hit = t.locked;
            for (const auto& n : t.notes)
                if (n.locked && (n.id == rw.earlierId || n.id == rw.laterId)) hit = true;
            if (!hit) continue;
            if (!first) first = &rw;
            ++locked;
        }
        if (first) {
            const auto& t = c.tracks[static_cast<std::size_t>(first->track)];
            const Tick at = first->laterStart;  // where the second note starts inside the first
            std::string msg = "track " + std::to_string(first->track + 1) + " \"" + displayName(t) + "\" is locked: the MIDI writer would change key " +
                              std::to_string(first->pitch) + " at tick " + std::to_string(at) + " (two overlapping notes of the same key on one channel)";
            if (locked > 1) msg += " (and " + std::to_string(locked - 1) + " more changes on locked tracks or notes)";
            return R::fail("production.locked_track", msg + "; unlock it or remove the overlap");
        }
    }
    // Keyswitch notes go before the first note event of each track so that, at equal ticks, the keyswitch note-on
    // precedes the musical note-on (the writer's ordering is stable within a rank).
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        if (keyswitches[ti].empty()) continue;
        auto& ev = out.song.tracks[ti + 1].events;
        auto firstNote = std::find_if(ev.begin(), ev.end(), [](const midi::RawEvent& e) { return !e.isMeta() && !e.isSysEx() && (e.kind() == 0x90 || e.kind() == 0x80); });
        std::vector<midi::RawEvent> ins;
        std::set<int> channels;  // one, except for a tuned part (MG-1424): its notes are on several
        for (const auto& e : ev)
            if (!e.isMeta() && !e.isSysEx() && e.kind() == 0x90) channels.insert(e.channel());
        if (channels.empty()) channels.insert(c.tracks[ti].channel & 0x0F);
        for (const auto& k : keyswitches[ti])
            for (const int ch : channels) {
                ins.push_back(chanEvent(k.on, 0x90, ch, {static_cast<std::uint8_t>(k.pitch), static_cast<std::uint8_t>(std::clamp(map.velocity, 1, 127))}));
                ins.push_back(chanEvent(k.off, 0x80, ch, {static_cast<std::uint8_t>(k.pitch), 64}));
            }
        ev.insert(firstNote, ins.begin(), ins.end());
    }
    if (!opt.programChanges)
        for (auto& t : out.song.tracks)
            std::erase_if(t.events, [](const midi::RawEvent& e) {
                if (e.isMeta() || e.isSysEx()) return false;
                return e.kind() == 0xC0 || (e.kind() == 0xB0 && !e.data.empty() && (e.data[0] == 0 || e.data[0] == 32));
            });
    if (opt.songMarks) midi::addSongMarks(src, out.song);
    if (opt.planMarks) midi::addPlanMarks(src, out.song);  // MG-2723: the song file only
    out.endTick = 0;
    for (const auto& e : out.song.tracks[0].events) out.endTick = std::max(out.endTick, e.tick);
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        auto& s = out.stems[ti];
        const auto& t = src.tracks[ti];
        s.noteCount = static_cast<int>(t.notes.size());
        for (const auto& n : t.notes) {
            s.pitchMin = s.pitchMin < 0 ? n.pitch : std::min(s.pitchMin, n.pitch);
            s.pitchMax = std::max(s.pitchMax, n.pitch);
        }
        for (const auto& e : out.song.tracks[ti + 1].events) {
            if (e.isMeta() || e.isSysEx()) continue;
            s.firstTick = s.firstTick < 0 ? e.tick : std::min(s.firstTick, e.tick);
            s.lastTick = std::max(s.lastTick, e.tick);
        }
        // MG-1390: the option decides first, so every track it leaves out of the song file carries the reason "muted".
        if (opt.excludeMuted && t.muted) s.excluded = "muted";
        else if (t.notes.empty() && t.controls.empty()) s.excluded = "empty";
    }
    return out;
}

midi::SmfFile songFileSmf(const ProductionSmf& p, const ProductionOptions& opt) {
    if (!opt.excludeMuted) return p.song;
    midi::SmfFile f = p.song;
    f.tracks.resize(1);  // the conductor track keeps the project's end
    for (std::size_t ti = 0; ti < p.stems.size(); ++ti)
        if (p.stems[ti].excluded != "muted") f.tracks.push_back(p.song.tracks[ti + 1]);
    return f;
}

midi::SmfExportReport songFileReport(const ProductionSmf& p, const ProductionOptions& opt) {
    if (!opt.excludeMuted) return p.midiReport;
    std::vector<int> place(p.stems.size(), -1);  // project track -> track of the written file, both counted from 0
    int next = 0;
    for (std::size_t ti = 0; ti < p.stems.size(); ++ti)
        if (p.stems[ti].excluded != "muted") place[ti] = next++;
    midi::SmfExportReport r;
    r.keyApprox = p.midiReport.keyApprox;
    for (auto w : p.midiReport.rewrites) {
        const auto ti = static_cast<std::size_t>(w.track);
        if (w.track < 0 || ti >= place.size() || place[ti] < 0) continue;
        w.track = place[ti];
        r.rewrites.push_back(std::move(w));
    }
    for (auto g : p.midiReport.tuningGaps) {  // MG-1424
        if (g.track >= 0 && place[static_cast<std::size_t>(g.track)] < 0) continue;
        if (g.track >= 0) g.track = place[static_cast<std::size_t>(g.track)];
        r.tuningGaps.push_back(std::move(g));
    }
    for (auto l : p.midiReport.limited) {  // MG-4193: limited values of the written tracks, numbered as written
        const auto ti = static_cast<std::size_t>(l.track);
        if (l.track < 0 || ti >= place.size() || place[ti] < 0) continue;
        l.track = place[ti];
        r.limited.push_back(std::move(l));
    }
    for (auto g : p.midiReport.lyricsLeftOut) {  // MG-4123: left-out syllables of the written tracks, numbered as written
        const auto ti = static_cast<std::size_t>(g.track);
        if (g.track < 0 || ti >= place.size() || place[ti] < 0) continue;
        g.track = place[ti];
        r.lyricsLeftOut.push_back(std::move(g));
    }
    return r;
}

midi::SmfFile stemSmf(const ProductionSmf& p, std::size_t trackIndex) {
    midi::SmfFile f;
    f.format = 1;
    f.division = p.song.division;
    f.tracks = {p.song.tracks[0], p.song.tracks[trackIndex + 1]};
    midi::namePartFile(f);  // SMF export version 2: the stem's part name is the first track name a DAW sees
    return f;
}

namespace {
// MG-3540: one lane alone. It starts at bar 1, ends with the song and holds no tempo, metre, key or marker.
midi::SmfFile laneSmf(const ProductionSmf& p, std::size_t trackIndex) {
    midi::SmfFile f = p.song;
    f.tracks = {p.song.tracks[trackIndex + 1]};
    return f;
}

// MG-3540: the song's tempo, metre, key and markers, and one very quiet note over the whole song, because a DAW may read
// the tempo map only as far as a track has notes.
midi::SmfFile tempoSmf(const ProductionSmf& p) {
    const auto meta = [](Tick tick, std::uint8_t type, const std::string& text) {
        midi::RawEvent e;
        e.tick = tick;
        e.status = 0xFF;
        e.metaType = type;
        e.data.assign(text.begin(), text.end());
        return e;
    };
    midi::SmfFile f = p.song;
    midi::RawTrack carrier;
    carrier.events = {meta(0, 0x03, "Tempo carrier (mute this track)"), chanEvent(0, 0x90, 0, {0, 1}), chanEvent(p.endTick, 0x80, 0, {0, 64}), meta(p.endTick, 0x2F, "")};
    f.tracks = {p.song.tracks[0], carrier};
    return f;
}
}  // namespace

// MG-1040 (R8F12-AC02): clip file of one track over the half-open region [rec.startTick, rec.endTick).
bool clipSmf(const ProductionSmf& p, std::size_t trackIndex, ClipRecord& rec, midi::SmfFile& out) {
    const Tick s = rec.startTick, e = rec.endTick, len = e - s;
    auto isOn = [](const midi::RawEvent& x) { return !x.isMeta() && !x.isSysEx() && x.kind() == 0x90 && x.data.size() > 1 && x.data[1] > 0; };
    auto isOff = [](const midi::RawEvent& x) {
        return !x.isMeta() && !x.isSysEx() && (x.kind() == 0x80 || (x.kind() == 0x90 && x.data.size() > 1 && x.data[1] == 0));
    };
    auto byTick = [&](std::vector<midi::RawEvent> v) {  // note-offs before note-ons at one tick, as the writer orders them
        std::stable_sort(v.begin(), v.end(), [&](const midi::RawEvent& a, const midi::RawEvent& b) {
            if (a.tick != b.tick) return a.tick < b.tick;
            return isOff(a) && isOn(b);
        });
        return v;
    };
    auto at = [](midi::RawEvent x, Tick t) { x.tick = t; return x; };
    auto eot = [&] { midi::RawEvent x; x.tick = len; x.status = 0xFF; x.metaType = 0x2F; return x; };

    // Conductor: track name, the tempo, meter and key in force at the start (at local 0), changes inside the region.
    midi::RawTrack cond;
    {
        const auto ev = byTick(p.song.tracks[0].events);
        const midi::RawEvent* state[3] = {nullptr, nullptr, nullptr};  // tempo, meter, key
        auto slot = [](const midi::RawEvent& x) { return x.metaType == 0x51 ? 0 : x.metaType == 0x58 ? 1 : x.metaType == 0x59 ? 2 : -1; };
        bool named = false;
        for (const auto& x : ev) {
            if (x.isMeta() && x.metaType == 0x03 && x.tick == 0 && !named) { cond.events.push_back(x); named = true; }
            if (x.isMeta() && slot(x) >= 0 && x.tick <= s) state[slot(x)] = &x;
        }
        for (const auto* x : state)
            if (x) cond.events.push_back(at(*x, 0));
        for (const auto& x : ev) {
            if (x.isMeta() && (x.metaType == 0x2F || (x.metaType == 0x03 && x.tick == 0))) continue;
            if (x.isMeta() && slot(x) >= 0 && x.tick <= s) continue;
            if (x.tick >= s && x.tick < e) cond.events.push_back(at(x, x.tick - s));
        }
        cond.events.push_back(eot());
    }

    // Track: pair notes first in, first out per (channel, key).
    const auto ev = byTick(p.song.tracks[trackIndex + 1].events);
    std::vector<std::ptrdiff_t> offOf(ev.size(), -1);
    {
        std::map<std::pair<int, int>, std::vector<std::size_t>> open;
        for (std::size_t i = 0; i < ev.size(); ++i) {
            if (isOn(ev[i])) open[{ev[i].channel(), ev[i].data[0]}].push_back(i);
            else if (isOff(ev[i])) {
                auto& q = open[{ev[i].channel(), ev[i].data[0]}];
                if (!q.empty()) { offOf[q.front()] = static_cast<std::ptrdiff_t>(i); q.erase(q.begin()); }
            }
        }
    }
    const std::size_t tr = trackIndex + 1;
    midi::RawTrack track;
    std::vector<midi::RawEvent> body;
    std::vector<bool> used(ev.size(), false);
    bool content = false, named = false;
    const midi::RawEvent* program = nullptr;
    std::map<int, int> ccState;  // controller -> value in force before the start
    int bend = 0, pressure = 0;  // in force before the start, -8192..8191 and 0..127
    bool ownBend = false, ownPressure = false;  // the song sets a new value on the clip's first tick
    int sustainAtEnd = 0;
    for (std::size_t i = 0; i < ev.size(); ++i) {
        const auto& x = ev[i];
        if (isOn(x)) {
            const Tick off = offOf[i] >= 0 ? ev[static_cast<std::size_t>(offOf[i])].tick : x.tick;
            if (x.tick >= s && x.tick < e) {
                content = true;
                body.push_back(at(x, x.tick - s));
                if (offOf[i] >= 0) {
                    used[static_cast<std::size_t>(offOf[i])] = true;
                    body.push_back(at(ev[static_cast<std::size_t>(offOf[i])], std::min(off, e) - s));
                }
                if (off > e) rec.tails.push_back({tr, x.data[0], x.tick, off, e});
            } else if (x.tick < s && off > s) {
                if (offOf[i] >= 0) used[static_cast<std::size_t>(offOf[i])] = true;
                rec.pickups.push_back({tr, x.data[0], x.tick, off, 0});
            } else if (offOf[i] >= 0) {
                used[static_cast<std::size_t>(offOf[i])] = true;
            }
            continue;
        }
        if (isOff(x) || used[i]) continue;
        if (x.isMeta()) {
            if (x.metaType == 0x2F) continue;
            if (x.metaType == 0x03 && !named && x.tick <= s) { track.events.push_back(at(x, 0)); named = true; continue; }
            if (x.tick >= s && x.tick < e) body.push_back(at(x, x.tick - s));
            continue;
        }
        if (x.tick < s) {
            if (x.kind() == 0xC0) program = &x;
            if (x.kind() == 0xB0 && x.data.size() > 1) ccState[x.data[0]] = x.data[1];
            if (x.kind() == 0xE0 && x.data.size() > 1) bend = (x.data[0] | (x.data[1] << 7)) - 8192;
            if (x.kind() == 0xD0 && !x.data.empty()) pressure = x.data[0];
            continue;
        }
        if (x.tick >= e) continue;
        ownBend = ownBend || (x.kind() == 0xE0 && x.tick == s);
        ownPressure = ownPressure || (x.kind() == 0xD0 && x.tick == s);
        content = true;
        body.push_back(at(x, x.tick - s));
    }
    if (!content) return false;
    const int ch = [&] {
        for (const auto& x : ev)
            if (!x.isMeta() && !x.isSysEx()) return x.channel();
        return 0;
    }();
    if (program) track.events.push_back(at(*program, 0));
    if (auto it = ccState.find(64); it != ccState.end() && it->second > 0) {
        track.events.push_back(chanEvent(0, 0xB0, ch, {64, static_cast<std::uint8_t>(it->second)}));
        rec.sustain.push_back({tr, "start", 0});
    }
    for (const auto& [ctl, v] : ccState)
        if (ctl != 64) rec.controllerState.push_back({tr, ctl, v});
    if (bend != 0 && !ownBend) {  // MG-3481
        const int raw = bend + 8192;
        track.events.push_back(chanEvent(0, 0xE0, ch, {static_cast<std::uint8_t>(raw & 0x7F), static_cast<std::uint8_t>(raw >> 7)}));
        rec.startState.push_back({tr, LaneTarget::PitchBend, bend});
    }
    if (pressure != 0 && !ownPressure) {
        track.events.push_back(chanEvent(0, 0xD0, ch, {static_cast<std::uint8_t>(pressure)}));
        rec.startState.push_back({tr, LaneTarget::ChannelPressure, pressure});
    }
    sustainAtEnd = ccState.count(64) ? ccState[64] : 0;
    for (const auto& x : body) {
        if (!x.isMeta() && !x.isSysEx() && x.kind() == 0xB0 && x.data.size() > 1 && x.data[0] == 64) sustainAtEnd = x.data[1];
        track.events.push_back(x);
    }
    if (sustainAtEnd > 0) {
        track.events.push_back(chanEvent(len - 1, 0xB0, ch, {64, 0}));
        rec.sustain.push_back({tr, "end", len - 1});
    }
    track.events.push_back(eot());
    out = midi::SmfFile{};
    out.format = 1;
    out.division = p.song.division;
    out.bankSelectFirst = p.song.bankSelectFirst;
    out.tracks = {cond, track};
    midi::namePartFile(out);
    return true;
}

// ---------------- names ----------------
std::string gmProgramName(int program) {
    static const char* const kNames[128] = {
        "Acoustic Grand Piano", "Bright Acoustic Piano", "Electric Grand Piano", "Honky-tonk Piano", "Electric Piano 1", "Electric Piano 2", "Harpsichord", "Clavi",
        "Celesta", "Glockenspiel", "Music Box", "Vibraphone", "Marimba", "Xylophone", "Tubular Bells", "Dulcimer",
        "Drawbar Organ", "Percussive Organ", "Rock Organ", "Church Organ", "Reed Organ", "Accordion", "Harmonica", "Tango Accordion",
        "Acoustic Guitar (nylon)", "Acoustic Guitar (steel)", "Electric Guitar (jazz)", "Electric Guitar (clean)", "Electric Guitar (muted)", "Overdriven Guitar", "Distortion Guitar", "Guitar harmonics",
        "Acoustic Bass", "Electric Bass (finger)", "Electric Bass (pick)", "Fretless Bass", "Slap Bass 1", "Slap Bass 2", "Synth Bass 1", "Synth Bass 2",
        "Violin", "Viola", "Cello", "Contrabass", "Tremolo Strings", "Pizzicato Strings", "Orchestral Harp", "Timpani",
        "String Ensemble 1", "String Ensemble 2", "SynthStrings 1", "SynthStrings 2", "Choir Aahs", "Voice Oohs", "Synth Voice", "Orchestra Hit",
        "Trumpet", "Trombone", "Tuba", "Muted Trumpet", "French Horn", "Brass Section", "SynthBrass 1", "SynthBrass 2",
        "Soprano Sax", "Alto Sax", "Tenor Sax", "Baritone Sax", "Oboe", "English Horn", "Bassoon", "Clarinet",
        "Piccolo", "Flute", "Recorder", "Pan Flute", "Blown Bottle", "Shakuhachi", "Whistle", "Ocarina",
        "Lead 1 (square)", "Lead 2 (sawtooth)", "Lead 3 (calliope)", "Lead 4 (chiff)", "Lead 5 (charang)", "Lead 6 (voice)", "Lead 7 (fifths)", "Lead 8 (bass + lead)",
        "Pad 1 (new age)", "Pad 2 (warm)", "Pad 3 (polysynth)", "Pad 4 (choir)", "Pad 5 (bowed)", "Pad 6 (metallic)", "Pad 7 (halo)", "Pad 8 (sweep)",
        "FX 1 (rain)", "FX 2 (soundtrack)", "FX 3 (crystal)", "FX 4 (atmosphere)", "FX 5 (brightness)", "FX 6 (goblins)", "FX 7 (echoes)", "FX 8 (sci-fi)",
        "Sitar", "Banjo", "Shamisen", "Koto", "Kalimba", "Bag pipe", "Fiddle", "Shanai",
        "Tinkle Bell", "Agogo", "Steel Drums", "Woodblock", "Taiko Drum", "Melodic Tom", "Synth Drum", "Reverse Cymbal",
        "Guitar Fret Noise", "Breath Noise", "Seashore", "Bird Tweet", "Telephone Ring", "Helicopter", "Applause", "Gunshot"};
    return program >= 0 && program < 128 ? kNames[program] : "unknown";
}

// ---------------- metadata, checklist, export ----------------
namespace {
Json mapJson(const ArticulationMap& m) {
    Json j = Json::object();
    j["id"] = m.id;
    j["lead_ticks"] = static_cast<std::int64_t>(std::max<Tick>(1, m.leadTicks));
    j["length_ticks"] = static_cast<std::int64_t>(std::max<Tick>(1, m.lengthTicks));
    j["velocity"] = m.velocity;
    Json entries = Json::object();
    for (int i = 0; i < kArticulationCount; ++i) {
        const auto& e = m.entries[i];
        Json x = Json::object();
        if (e.mode == ArticulationMode::None) x["mode"] = "none";
        else if (e.mode == ArticulationMode::Keyswitch) { x["mode"] = "keyswitch"; x["pitch"] = e.pitch; }
        else { x["mode"] = "cc"; x["controller"] = e.controller; x["value"] = e.value; }
        entries[kArticulationNames[i]] = x;
    }
    j["entries"] = entries;
    return j;
}
std::string fmtSeconds(double s) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", s);
    return b;
}
std::string fmtBpm(double bpm) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", bpm);
    std::string s = b;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
}  // namespace

// The facts of the REAPER row in docs/guides/professional.md.
DawImportRecord recordedDawImport() {
    return {"REAPER", "7.86", "2026-12-01", "automated script import, no person", 41, 2,
            {"track names", "notes", "programs", "controller lanes", "tempo and time signatures", "markers"}};
}

DawQualified qualifiedDawHosts() {
    return {3, {}};  // mg:daw-qualified (checked by daw.support against tests/daw/evidence/)
}

std::string dawImportChecklist(const Json& m) {
    std::ostringstream o;
    o << "# DAW import checklist: " << m["title"].asString() << "\n\n"
      << "Generated by MidiGenesis (MG-295) from stems.json. Status of the real DAW import: **pending human validation**\n"
      << "(fill in the result in your own notes or the evidence record; this file never records a pass).\n\n"
      << "Procedure: see docs/guides/professional.md#export. Open this export folder in your DAW's own MIDI file import "
         "and import `" << m["song"]["file"].asString() << "` (or the files in `stems/`).\n\n";
    // MG-1091 (FR-006): the export version and the compiled-in qualified hosts; every other host is "not run".
    const DawQualified q = qualifiedDawHosts();
    o << "Qualified DAW hosts for SMF export version " << q.smfExportVersion << ": ";
    if (q.hosts.empty()) {
        o << "none; every DAW is not run at this version.\n\n";
    } else {
        for (std::size_t i = 0; i < q.hosts.size(); ++i) o << (i ? ", " : "") << q.hosts[i];
        o << "; every other DAW is not run at this version.\n\n";
    }
    const DawImportRecord rec = recordedDawImport();
    o << "Recorded import of other MidiGenesis files (not of this export):\n\n"
      << "- DAW: " << rec.daw << " " << rec.version << "\n"
      << "- Date: " << rec.date << "\n"
      << "- How: " << rec.method << "\n"
      << "- Files: " << rec.files << ", SMF export version " << rec.smfExportVersion << " (this export has version "
      << m["smf_export_version"].asInt() << ")\n"
      << "- Checks that agreed: ";
    for (std::size_t i = 0; i < rec.checks.size(); ++i) o << (i ? "; " : "") << rec.checks[i];
    o << "\n\nNothing is recorded for any other DAW. Every box below is still pending for this export.\n\n"
      << "## Song\n\n"
      << "- [ ] Resolution " << m["ppq"].asInt() << " ticks per quarter note; " << m["bars"].asInt() << " bars; end at tick " << m["end_tick"].asInt()
      << " (" << fmtSeconds(m["duration_seconds"].asDouble()) << " s)\n";
    for (const auto& t : m["tempos"].asArray())
        o << "- [ ] Tempo " << fmtBpm(t["bpm"].asDouble()) << " BPM at tick " << t["tick"].asInt() << " (bar " << t["bar"].asInt() << ")\n";
    for (const auto& t : m["meters"].asArray())
        o << "- [ ] Time signature " << t["numerator"].asInt() << "/" << t["denominator"].asInt() << " at tick " << t["tick"].asInt()
          << (t["bar"].isInt() ? " (bar " + std::to_string(t["bar"].asInt()) + ")" : std::string()) << "\n";
    o << "- [ ] Song file `" << m["song"]["file"].asString() << "` imports as " << (m["song"]["tracks"].asInt() - 1)
      << " MIDI tracks (plus the tempo/marker track) in the order below\n";
    auto leftOut = [](const Json& stem) { return stem["excluded"].isString() && stem["excluded"].asString() == "muted"; };
    const auto& stems = m["stems"].asArray();
    if (std::any_of(stems.begin(), stems.end(), leftOut))
        o << "- Tracks marked `excluded: muted` in the table below are in neither the song file nor the stems (`--exclude-muted`).\n";
    if (m["options"].contains("program_changes") && m["lane_layout"].isNull())  // MG-2246
        o << "- The MIDI files hold no program changes and no bank selects (`options.program_changes` is `false`): choose the sound of each track in the DAW.\n";
    o << "- [ ] Every stem file starts at bar 1 and ends at the same time as the song\n";
    const bool lanePack = !m["lane_layout"].isNull();
    if (lanePack)
        o << "- The files in `stems/` hold no tempo and no time signature. Take both from one source only: the song file, or `" << m["tempo_file"].asString()
          << "`, whose only track is a tempo carrier to mute. Whether every tempo change survives the import is untested in Ableton Live; compare "
             "the last tempo below with the set (pending human validation).\n\n";
    else  // MG-1039 (R8F12-AC03): host behavior with stems that carry tempo changes is documented, never claimed.
        o << "- Tempo and time-signature changes are written to the song file and to the conductor track of every stem. Whether a DAW "
             "applies them when only a stem is imported depends on the DAW; import the song file first to set the project tempo map "
             "(pending human validation).\n\n";
    o << "## Tracks\n\n| # | File | Name | Channel | Program | Notes | Pitch range | Keyswitches | Lanes |\n|---|---|---|---|---|---|---|---|---|\n";
    for (const auto& s : stems) {
        std::string range = s["pitch_min"].isNull() ? std::string("-") : keyName(static_cast<int>(s["pitch_min"].asInt()), 4) + ".." + keyName(static_cast<int>(s["pitch_max"].asInt()), 4);
        std::string lanes;
        for (const auto& l : s["lanes"].asArray()) lanes += (lanes.empty() ? "" : ", ") + l["target"].asString() + " (" + std::to_string(l["events"].asInt()) + ")";
        o << "| " << s["index"].asInt() << " | " << (s["file"].isNull() ? "excluded: " + s["excluded"].asString() : "`" + s["file"].asString() + "`") << " | "
          << s["name"].asString() << " | " << s["channel"].asInt() << " | " << s["program"].asInt() << " " << s["gm_name"].asString() << " | "
          << s["note_count"].asInt() << " | " << range << " | " << s["keyswitch_count"].asInt() << " | " << (lanes.empty() ? "-" : lanes) << " |\n";
    }
    // MG-1040 (FR-010): each clip with its bars and length, and the crossing-note policy; only when clips were asked for.
    if (m["clips"].isArray() && !m["clips"].asArray().empty()) {
        o << "\n## Clips\n\n"
          << "Crossing-note policy: a note that starts inside a clip and ends after it is cut at the clip end (listed as a tail); "
             "a note that starts before a clip and sounds into it is left out (listed as a pickup); no note is created, moved or "
             "lengthened. A sustain pedal held across a clip edge is written down at the clip start and released one tick "
             "before the clip end.\n\n";
        for (const auto& k : m["clips"].asArray()) {
            const auto first = k["start_bar"].asInt(), n = k["bars"].asInt();
            o << "- [ ] Clip `" << k["name"].asString() << "` (`clips/" << k["folder"].asString() << "/`): bars " << first << "-"
              << (first + n - 1) << " (" << n << " bars, " << k["length_ticks"].asInt() << " ticks from tick " << k["start_tick"].asInt()
              << "), " << k["files"].asArray().size() << " files, " << k["pickups"].asArray().size() << " pickups, "
              << k["tails"].asArray().size() << " tails; loops at the clip length\n";
        }
    }
    const Json& am = m["options"]["articulation_map"];
    o << "\n## Articulation map `" << am["id"].asString() << "`\n\n";
    bool any = false;
    for (const auto& [name, e] : am["entries"].asObject()) {
        if (e["mode"].asString() == "keyswitch") {
            const int p = static_cast<int>(e["pitch"].asInt());
            o << "- [ ] " << name << ": keyswitch key " << p << " = " << keyName(p, 4) << " (middle C = C4) = " << keyName(p, 3)
              << " in Ableton Live (middle C = C3), velocity " << am["velocity"].asInt() << ", " << am["lead_ticks"].asInt() << " ticks before the note\n";
            any = true;
        } else if (e["mode"].asString() == "cc") {
            o << "- [ ] " << name << ": controller " << e["controller"].asInt() << " value " << e["value"].asInt() << " at the note start\n";
            any = true;
        }
    }
    if (!any) o << "- No articulation events are written (profile `none`).\n";
    o << "- Percussion-channel tracks never receive articulation events.\n\n## Controller lanes\n\n";
    if (m["options"]["lanes"].asArray().empty()) o << "- No controller lanes.\n";
    for (const auto& l : m["options"]["lanes"].asArray()) {
        const auto ti = static_cast<std::size_t>(l["track"].asInt() - 1);
        if (ti < stems.size() && leftOut(stems[ti])) {
            o << "- Track " << l["track"].asInt() << ": " << l["target"].asString() << " was not exported (the track is muted and left out)\n";
            continue;
        }
        o << "- [ ] Track " << l["track"].asInt() << ": " << l["target"].asString() << " (" << l["interpolation"].asString() << ", " << l["events"].asInt()
          << " events) visible as an envelope / automation lane on the clip\n";
    }
    o << "\n## Known limits\n\n";  // MG-2120: what a MIDI file cannot carry (no box: nothing to check)
    for (const auto& n : exportNotices()) o << "- " << n.code << ": " << n.text << "\n";
    o << "\n## Result\n\n- DAW and version:\n- Date and person:\n- Observed differences:\n- Result (passed / failed): pending\n";
    return o.str();
}

namespace {
// MG-1520: the folders this export had to make. They are removed again, deepest first and only while empty, unless `keep`.
struct MadeFolders {
    std::vector<fs::path> made;  // outermost first
    bool keep = false;
    MadeFolders() = default;
    MadeFolders(const MadeFolders&) = delete;
    MadeFolders& operator=(const MadeFolders&) = delete;
    ~MadeFolders() {
        std::error_code ec;
        if (!keep)
            for (auto it = made.rbegin(); it != made.rend(); ++it) fs::remove(*it, ec);
    }
};

// The folders of `dir` that do not exist, outermost first. False when the nearest existing part is not a folder, or when
// nothing of the path exists (a missing drive).
bool missingFolders(const fs::path& dir, std::vector<fs::path>& missing) {
    std::error_code ec;
    fs::path at = fs::absolute(dir, ec).lexically_normal();
    if (ec) return false;
    if (!at.has_filename()) at = at.parent_path();  // a trailing separator
    while (!fs::exists(at, ec)) {
        missing.insert(missing.begin(), at);
        const fs::path up = at.parent_path();
        if (up == at || up.empty()) return false;
        at = up;
    }
    return fs::is_directory(at, ec);
}

Status hasMusic(const Composition& c, const ProductionOptions& opt) {
    bool anyEvents = false;
    bool anyMuted = false;  // a muted track with music that the option leaves out
    for (const auto& t : c.tracks) {
        const bool events = !t.notes.empty() || !t.controls.empty();
        if (opt.excludeMuted && t.muted) anyMuted = anyMuted || events;
        else anyEvents = anyEvents || events;
    }
    if (anyEvents) return okStatus();
    return Status::fail("production.empty", anyMuted ? "every track with notes or controller events is muted, and muted tracks are left out"
                                                     : "the composition has no notes or controller events");
}
}  // namespace

Result<std::string> articulationPreview(const Composition& c, const ProductionOptions& opt) {
    if (auto st = hasMusic(c, opt); !st) return st.error();
    const auto built = buildProductionSmf(c, opt);
    if (!built) return built.error();
    std::ostringstream o;
    o << "preview map=" << opt.articulation.id << " written=no\n";
    int switches = 0, controllers = 0;
    for (const auto& s : built.value().stems) {
        const std::string track = "track " + std::to_string(s.trackIndex + 1);
        o << track << " " << Json(displayName(c.tracks[s.trackIndex])).dump();
        if (!s.excluded.empty()) {
            o << " not exported (" << s.excluded << ")\n";
            continue;
        }
        o << " articulation=" << s.articulation << "\n";
        for (const auto& a : s.added) {
            const bool key = a.mode == ArticulationMode::Keyswitch;
            if (key) o << track << " keyswitch key=" << a.number << " name=" << keyName(a.number, 4);
            else o << track << " controller cc=" << a.number << " value=" << a.value;
            o << " articulation=" << articulationName(a.articulation) << " bar=" << c.timeMap.tickToBar(a.start).bar + 1 << " start=" << a.start;
            if (key) o << " end=" << a.end << " velocity=" << a.value;
            o << "\n";
            ++(key ? switches : controllers);
        }
        std::map<int, int> cc;
        int bends = 0, pressures = 0;
        for (const auto& e : built.value().song.tracks[s.trackIndex + 1].events) {
            if (e.isMeta() || e.isSysEx() || e.data.empty()) continue;
            if (e.kind() == 0xB0) ++cc[e.data[0]];
            bends += e.kind() == 0xE0 ? 1 : 0;
            pressures += e.kind() == 0xD0 ? 1 : 0;
        }
        if (cc.empty() && bends == 0 && pressures == 0) continue;
        o << track << " count";
        for (const auto& [number, n] : cc) o << " cc:" << number << "=" << n;
        if (bends > 0) o << " pitch_bend=" << bends;
        if (pressures > 0) o << " channel_pressure=" << pressures;
        o << "\n";
    }
    o << "total keyswitches=" << switches << " articulation_controllers=" << controllers << "\n";
    return o.str();
}

// ---------------- clips ----------------
namespace {
// Two clips whose folders have the same key would share a folder, also where a file system ignores capital letters.
std::string clipFolderKey(const std::string& name) {
    std::string key = safeFileName(name);
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return key;
}
std::string trimmed(const std::string& s) {
    const auto a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
// A bar number of at most six digits, or 0.
int barNumber(const std::string& s) {
    if (s.empty() || s.size() > 6 || s.find_first_not_of("0123456789") != std::string::npos) return 0;
    return std::stoi(s);
}
// Every requested clip with its bars, ticks and folder, or the first one that cannot be made.
Result<std::vector<ClipRecord>> resolveClips(const Composition& c, const ProductionOptions& opt) {
    using R = Result<std::vector<ClipRecord>>;
    std::vector<ClipRecord> clips;
    std::set<std::string> folders;
    const int lastBar = c.totalBars();
    for (const auto& q : opt.clips) {
        auto refuse = [&](const std::string& why) { return R::fail("production.clip_range", "clip '" + q.name + "': " + why); };
        if (q.name.empty()) return refuse("empty name");
        ClipRecord r;
        r.name = q.name;
        r.startBar = q.startBar;
        r.bars = q.bars;
        if (!q.section.empty()) {
            auto sec = std::find_if(c.sections.begin(), c.sections.end(), [&](const Section& x) { return x.label == q.section; });
            if (sec == c.sections.end()) return refuse("unknown section '" + q.section + "'");
            r.startBar = sec->startBar + 1;
            r.bars = sec->bars;
        }
        if (r.startBar < 1) return refuse("start bar " + std::to_string(r.startBar) + " is below 1");
        if (r.bars < 1) return refuse("bar count " + std::to_string(r.bars) + " is below 1");
        const int last = r.startBar + r.bars - 1;
        if (last > lastBar)
            return refuse("bars " + std::to_string(r.startBar) + "-" + std::to_string(last) + " end after the song's last bar " + std::to_string(lastBar));
        r.folder = safeFileName(q.name);
        if (!folders.insert(clipFolderKey(q.name)).second) return refuse("duplicate name");
        r.startTick = c.timeMap.barToTick(r.startBar - 1);
        r.endTick = c.timeMap.barToTick(r.startBar - 1 + r.bars);
        r.lengthTicks = r.endTick - r.startTick;
        clips.push_back(std::move(r));
    }
    return clips;
}
std::string clipFile(const ClipRecord& r, const Composition& c, std::size_t trackIndex) {
    char idx[24];
    std::snprintf(idx, sizeof idx, "%02zu", trackIndex + 1);
    return "clips/" + r.folder + "/" + std::string(idx) + "-" + safeFileName(displayName(c.tracks[trackIndex])) + ".mid";
}
// MG-3555: whether clipSmf makes a file for this track. A note counts when it starts inside the clip, any other event of
// the channel when it stands inside; names, tempo and the ends of notes do not count.
bool clipHasFile(const midi::RawTrack& track, const ClipRecord& r) {
    return std::any_of(track.events.begin(), track.events.end(), [&](const midi::RawEvent& x) {
        if (x.isMeta() || x.tick < r.startTick || x.tick >= r.endTick) return false;
        const bool noteEnd = !x.isSysEx() && (x.kind() == 0x80 || (x.kind() == 0x90 && x.data.size() > 1 && x.data[1] == 0));
        return !noteEnd;
    });
}
}  // namespace

std::vector<ClipRequest> sectionClips(const Composition& c) {
    const auto nameOf = [](const Section& s) { return s.label.empty() ? std::string("section") : s.label; };
    std::set<std::string> own, used;  // folder keys: of the sections' own names, and of the clips so far
    for (const auto& s : c.sections)
        if (s.bars > 0) own.insert(clipFolderKey(nameOf(s)));
    std::vector<ClipRequest> out;
    for (const auto& s : c.sections) {
        if (s.bars <= 0) continue;
        ClipRequest q;
        q.name = nameOf(s);
        q.startBar = s.startBar + 1;
        q.bars = s.bars;
        if (!used.insert(clipFolderKey(q.name)).second) {
            const std::string base = cutUtf8(q.name, 90);  // a folder name is cut at 100 bytes, and the number must stay
            for (int n = 2;; ++n) {
                q.name = base + " " + std::to_string(n);
                const std::string key = clipFolderKey(q.name);
                if (!own.count(key) && used.insert(key).second) break;
            }
        }
        out.push_back(std::move(q));
    }
    return out;
}

Result<std::vector<ClipRequest>> parseClips(const std::string& text, const Composition& c) {
    using R = Result<std::vector<ClipRequest>>;
    const auto sections = sectionClips(c);
    if (trimmed(text) == "all") {
        if (sections.empty()) return R::fail("production.clip_range", "the song has no sections; name the bars instead, for example verse=1-8");
        return sections;
    }
    std::vector<ClipRequest> out;
    for (std::size_t from = 0; from <= text.size();) {
        const std::size_t comma = std::min(text.find(',', from), text.size());
        const std::string item = trimmed(text.substr(from, comma - from));
        from = comma + 1;
        if (item.empty()) return R::fail("production.clip_text", "the list of clips is empty or has an empty item");
        const auto sec = std::find_if(sections.begin(), sections.end(), [&](const ClipRequest& q) { return trimmed(q.name) == item; });
        if (sec != sections.end()) {
            out.push_back(*sec);
            continue;
        }
        const auto equals = item.rfind('='), dash = item.rfind('-');
        ClipRequest q;
        int last = 0;
        if (equals != std::string::npos && dash != std::string::npos && dash > equals) {
            q.name = trimmed(item.substr(0, equals));
            q.startBar = barNumber(trimmed(item.substr(equals + 1, dash - equals - 1)));
            last = barNumber(trimmed(item.substr(dash + 1)));
        }
        if (q.name.empty() || q.startBar < 1 || last < 1) {
            std::string names;
            for (const auto& s : sections) names += (names.empty() ? "" : ", ") + s.name;
            return R::fail("production.clip_range", "clip '" + item + "' is neither a section nor a range of bars like verse=1-8; " +
                                                        (names.empty() ? std::string("the song has no sections") : "the sections are: " + names));
        }
        if (last < q.startBar)
            return R::fail("production.clip_range", "clip '" + q.name + "': bar " + std::to_string(last) + " comes before bar " + std::to_string(q.startBar));
        q.bars = last - q.startBar + 1;
        out.push_back(std::move(q));
    }
    return out;
}

Result<std::vector<ClipRecord>> productionClips(const Composition& c, const ProductionSmf& built, const ProductionOptions& opt) {
    auto clips = resolveClips(c, opt);
    if (!clips) return clips.error();
    auto out = std::move(clips).take();
    for (auto& r : out)
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            if (!built.stems[ti].excluded.empty()) continue;
            if (clipHasFile(built.song.tracks[ti + 1], r)) r.files.emplace_back(ti + 1, clipFile(r, c, ti));
            else r.empty.push_back(ti + 1);
        }
    return out;
}

Result<std::string> clipPreview(const Composition& c, const ProductionOptions& opt) {
    const auto built = buildProductionSmf(c, opt);
    if (!built) return built.error();
    const auto clips = productionClips(c, built.value(), opt);
    if (!clips) return clips.error();
    std::ostringstream o;
    for (const auto& r : clips.value())
        o << "clip " << Json(r.name).dump() << " bars=" << r.startBar << "-" << r.startBar + r.bars - 1 << " files=" << r.files.size() << " folder=clips/" << r.folder << "\n";
    return o.str();
}

Result<ProductionResult> exportProductionMidi(const Composition& c, const std::string& parentDir, const ProductionOptions& opt) {
    using R = Result<ProductionResult>;
    std::error_code ec;
    fs::path parent = pathFromUtf8(parentDir);
    std::vector<fs::path> missing;
    if (!fs::is_directory(parent, ec)) {
        if (!opt.createFolders) return R::fail("production.no_parent", "destination directory does not exist: " + parentDir);
        if (!missingFolders(parent, missing) || missing.empty())
            return R::fail("production.no_parent", "the destination folder cannot be made, a part of the path is a file or the drive does not exist: " + parentDir);
    }
    if (auto st = hasMusic(c, opt); !st) return st.error();
    const std::string name = safeFileName(opt.name.empty() ? c.title : opt.name);
    auto resolved = resolveClips(c, opt);  // MG-1040 (FR-007): every clip is checked before anything is written
    if (!resolved) return resolved.error();
    std::vector<ClipRecord> clips = std::move(resolved).take();
    fs::path finalDir = parent / pathFromUtf8(name);
    if (fs::exists(finalDir, ec)) return R::fail("production.exists", "destination already exists (never overwritten): " + pathToUtf8(finalDir));
    auto built = buildProductionSmf(c, opt);
    if (!built) return built.error();
    const ProductionSmf& p = built.value();

    char token[32];
    std::snprintf(token, sizeof token, "%llx", static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::path staging = parent / pathFromUtf8(name + ".partial-" + token);
    MadeFolders folders;  // MG-1520: every check has passed by now
    for (const auto& dir : missing) {
        if (fs::create_directory(dir, ec)) folders.made.push_back(dir);  // false without an error: somebody else just made it
        if (ec) return R::fail("production.io", "cannot make the destination folder: " + ec.message());
    }
    fs::create_directories(staging / "stems", ec);
    auto cleanup = [&] { std::error_code e2; fs::remove_all(staging, e2); };
    if (ec) { cleanup(); return R::fail("production.io", "cannot create staging folder: " + ec.message()); }

    ProductionResult res;
    auto write = [&](const std::string& rel, const std::vector<std::uint8_t>& bytes) -> Status {
        auto st = midi::writeFileAtomic(pathToUtf8(staging / pathFromUtf8(rel)), bytes);
        if (st) res.files.push_back(rel);
        if (st && !opt.failAfterFile.empty() && rel == opt.failAfterFile) {
            if (opt.beforeFailure) opt.beforeFailure();
            return Status::fail("production.io", "simulated write failure after " + rel);
        }
        return st;
    };
    const midi::SmfFile songOut = songFileSmf(p, opt);  // MG-1390: without muted tracks when the option is on
    const auto songBytes = midi::writeSmf(songOut);
    const std::string songFile = name + ".mid";
    if (auto st = write(songFile, songBytes); !st) { cleanup(); return st.error(); }
    res.songSha256 = sha256Hex(songBytes);
    res.midiReport = songFileReport(p, opt);
    res.bendsCentred = p.bendsCentred;  // MG-2112
    {  // MG-2318: of the song as written (without muted tracks when they are left out)
        auto written = opt.excludeMuted ? withoutMutedTracks(c) : Result<Composition>(c);
        for (const auto& w : dawExportWarnings(written ? written.value() : c)) res.dawWarnings.push_back(w.text);
    }

    Json meta = Json::object();
    meta["format"] = "mg.stems";
    meta["version"] = 3;  // 2: SMF export version 2 (same-key overlaps resolved, stems named after their part); 3: MG-1040 clips array
    meta["smf_export_version"] = midi::kSmfExportVersion;
    meta["title"] = c.title;
    meta["ppq"] = c.timeMap.ppq();
    meta["bars"] = c.totalBars();
    meta["end_tick"] = static_cast<std::int64_t>(p.endTick);
    const double dur = c.timeMap.tickToSeconds(p.endTick);
    meta["duration_seconds"] = dur;
    Json tempos = Json::array();
    for (const auto& t : c.timeMap.tempos()) {
        Json e = Json::object();
        e["tick"] = static_cast<std::int64_t>(t.tick);
        e["us_per_quarter"] = static_cast<std::int64_t>(t.microsPerQuarter);
        e["bpm"] = t.bpm();
        e["bar"] = c.timeMap.tickToBar(t.tick).bar + 1;
        tempos.push(e);
    }
    meta["tempos"] = tempos;
    Json meters = Json::array();
    for (const auto& mc : c.timeMap.meters()) {
        Json e = Json::object();
        e["tick"] = static_cast<std::int64_t>(c.timeMap.barToTick(mc.bar));
        e["numerator"] = mc.numerator;
        e["denominator"] = mc.denominator;
        e["bar"] = mc.bar + 1;  // MG-1039 (R8F12-AC03): 1-based bar of the change, beside its tick
        meters.push(e);
    }
    meta["meters"] = meters;
    Json options = Json::object();
    options["articulation_map"] = mapJson(opt.articulation);
    Json lanes = Json::array();
    for (const auto& l : opt.lanes) {
        Json e = Json::object();
        e["track"] = static_cast<std::int64_t>(l.trackIndex + 1);
        e["target"] = l.targetName();
        e["interpolation"] = l.interpolation == LaneInterpolation::Linear ? "linear" : "step";
        e["events"] = static_cast<std::int64_t>(renderLane(l).size());
        e["replace"] = l.replace;
        lanes.push(e);
    }
    options["lanes"] = lanes;
    options["exclude_muted"] = opt.excludeMuted;
    if (!opt.programChanges) options["program_changes"] = false;  // written only when they are left out: other files keep their bytes
    meta["options"] = options;
    Json song = Json::object();
    song["file"] = songFile;
    song["sha256"] = res.songSha256;
    song["bytes"] = static_cast<std::int64_t>(songBytes.size());
    song["tracks"] = static_cast<std::int64_t>(songOut.tracks.size());
    meta["song"] = song;
    const bool lanePack = !opt.laneReport.isNull();
    if (lanePack) {
        std::string tempoFile = "tempo.mid", lower = songFile;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (lower == tempoFile) tempoFile = "tempo carrier.mid";  // the song itself is named "tempo"
        if (auto st = write(tempoFile, midi::writeSmf(tempoSmf(p))); !st) { cleanup(); return st.error(); }
        meta["tempo_file"] = tempoFile;
        meta["lane_layout"] = opt.laneReport;
    }

    Json stems = Json::array();
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const auto& t = c.tracks[ti];
        const auto& s = p.stems[ti];
        Json e = Json::object();
        e["index"] = static_cast<std::int64_t>(ti + 1);
        e["name"] = displayName(t);
        e["role"] = roleName(t.role);
        e["channel"] = (t.channel & 0x0F) + 1;
        e["program"] = t.program;
        e["gm_name"] = (t.channel & 0x0F) == kPercussionChannel ? std::string("GM percussion (channel 10)") : gmProgramName(t.program);
        e["muted"] = t.muted;
        e["note_count"] = s.noteCount;
        e["keyswitch_count"] = s.keyswitchCount;
        e["keyswitch_clamped"] = s.keyswitchClamped;
        e["mixed_chords"] = s.mixedChords;
        e["articulation_events"] = s.articulationEvents;
        e["articulation"] = s.articulation;
        e["pitch_min"] = s.pitchMin < 0 ? Json() : Json(s.pitchMin);
        e["pitch_max"] = s.pitchMax < 0 ? Json() : Json(s.pitchMax);
        e["first_tick"] = s.firstTick < 0 ? Json() : Json(static_cast<std::int64_t>(s.firstTick));
        e["last_tick"] = s.lastTick < 0 ? Json() : Json(static_cast<std::int64_t>(s.lastTick));
        e["duration_seconds"] = dur;
        Json ls = Json::array();
        for (const auto& [target, n] : s.laneEvents) { Json x = Json::object(); x["target"] = target; x["events"] = n; ls.push(x); }
        e["lanes"] = ls;
        if (!s.excluded.empty()) {
            e["file"] = Json();
            e["excluded"] = s.excluded;
            e["sha256"] = Json();
            e["bytes"] = Json();
            ++res.excluded;
        } else {
            char idx[24];
            std::snprintf(idx, sizeof idx, "%02zu", ti + 1);
            // A lane's name already starts with its number.
            const std::string rel = "stems/" + (lanePack ? std::string() : std::string(idx) + "-") + safeFileName(displayName(t)) + ".mid";
            const auto bytes = midi::writeSmf(lanePack ? laneSmf(p, ti) : stemSmf(p, ti));
            if (auto st = write(rel, bytes); !st) { cleanup(); return st.error(); }
            e["file"] = rel;
            e["excluded"] = Json();
            e["sha256"] = sha256Hex(bytes);
            e["bytes"] = static_cast<std::int64_t>(bytes.size());
            ++res.stems;
        }
        stems.push(e);
    }
    meta["stems"] = stems;
    // MG-1040 (FR-002, FR-006): clips/<folder>/NN-<track>.mid per exported track with something in the region.
    Json clipsJson = Json::array();
    for (auto& r : clips) {
        fs::create_directories(staging / "clips" / pathFromUtf8(r.folder), ec);
        if (ec) { cleanup(); return R::fail("production.io", "cannot create the clip folder: " + ec.message()); }
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            if (!p.stems[ti].excluded.empty()) continue;
            midi::SmfFile f;
            if (!clipSmf(p, ti, r, f)) { r.empty.push_back(ti + 1); continue; }
            const std::string rel = clipFile(r, c, ti);
            if (auto st = write(rel, midi::writeSmf(f)); !st) { cleanup(); return st.error(); }
            r.files.emplace_back(ti + 1, rel);
        }
        Json j = Json::object();
        j["name"] = r.name;
        j["folder"] = r.folder;
        j["start_bar"] = r.startBar;
        j["bars"] = r.bars;
        j["start_tick"] = static_cast<std::int64_t>(r.startTick);
        j["end_tick"] = static_cast<std::int64_t>(r.endTick);
        j["length_ticks"] = static_cast<std::int64_t>(r.lengthTicks);
        Json files = Json::array();
        for (const auto& [t, f] : r.files) { Json x = Json::object(); x["track"] = static_cast<std::int64_t>(t); x["file"] = f; files.push(x); }
        j["files"] = files;
        Json empty = Json::array();
        for (auto t : r.empty) empty.push(Json(static_cast<std::int64_t>(t)));
        j["empty"] = empty;
        auto notes = [](const std::vector<ClipNote>& v, bool cut) {
            Json a = Json::array();
            for (const auto& n : v) {
                Json x = Json::object();
                x["track"] = static_cast<std::int64_t>(n.track);
                x["pitch"] = n.pitch;
                x["start"] = static_cast<std::int64_t>(n.start);
                x["end"] = static_cast<std::int64_t>(n.end);
                if (cut) x["cut_end"] = static_cast<std::int64_t>(n.cutEnd);
                a.push(x);
            }
            return a;
        };
        j["pickups"] = notes(r.pickups, false);
        j["tails"] = notes(r.tails, true);
        Json sus = Json::array();
        for (const auto& x : r.sustain) { Json o = Json::object(); o["track"] = static_cast<std::int64_t>(x.track); o["edge"] = x.edge; o["tick"] = static_cast<std::int64_t>(x.tick); sus.push(o); }
        j["sustain"] = sus;
        Json cs = Json::array();
        for (const auto& x : r.controllerState) { Json o = Json::object(); o["track"] = static_cast<std::int64_t>(x.track); o["controller"] = x.controller; o["value"] = x.value; cs.push(o); }
        j["controller_state"] = cs;
        if (!r.startState.empty()) {  // only then, so that other packs keep their bytes
            Json st = Json::array();
            for (const auto& x : r.startState) {
                Json o = Json::object();
                o["track"] = static_cast<std::int64_t>(x.track);
                o["target"] = x.target == LaneTarget::PitchBend ? "pitch_bend" : "channel_pressure";
                o["value"] = x.value;
                st.push(o);
            }
            j["start_state"] = st;
        }
        clipsJson.push(j);
    }
    meta["clips"] = clipsJson;
    const std::string metaText = meta.dump(1) + "\n";
    if (auto st = write("stems.json", std::vector<std::uint8_t>(metaText.begin(), metaText.end())); !st) { cleanup(); return st.error(); }
    const std::string checklist = dawImportChecklist(meta);
    if (auto st = write("daw_import_checklist.md", std::vector<std::uint8_t>(checklist.begin(), checklist.end())); !st) { cleanup(); return st.error(); }
    // A scanner or indexer can hold a just-written file inside the staging folder for a moment under load, which makes
    // the rename fail with an access denial or sharing conflict. Retry only that, with a bounded backoff (about 6 s in
    // all), and check before every try that the destination is still absent.
    for (const int delayMs : {0, 25, 50, 100, 200, 400, 800, 1600, 2400}) {
        if (delayMs) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
        if (fs::exists(finalDir, ec)) { cleanup(); return R::fail("production.exists", "destination appeared during export: " + pathToUtf8(finalDir)); }
        fs::rename(staging, finalDir, ec);
        if (!ec || ec != std::errc::permission_denied) break;
    }
    if (ec) { cleanup(); return R::fail("production.io", "cannot move the export into place: " + ec.message()); }
    folders.keep = true;
    res.directory = pathToUtf8(finalDir);
    res.keyswitches = p.keyswitches;
    res.laneEvents = p.laneEvents;
    res.metadata = meta;
    res.clips = clips;
    return res;
}

Status writeReportThenMusic(const std::string& report, const std::string& text, const std::function<Status()>& music, const FileWriter& write) {
    const FileWriter put = write ? write : FileWriter(midi::writeFileAtomic);
    const fs::path file = pathFromUtf8(report);
    std::error_code ec;
    std::optional<std::vector<std::uint8_t>> before;
    if (fs::exists(file, ec)) {
        auto old = midi::readFileBytes(report);
        if (!old) return old.error();
        before = std::move(old).take();
    }
    const auto failed = [&](const Error& why) {
        std::error_code e;
        std::string left;
        if (before) {
            const auto now = midi::readFileBytes(report);
            if (!now || now.value() != *before)
                if (const auto st = put(report, *before); !st)
                    left = report + " no longer holds what it held, but the report of this failed export, and could not be put back: " + st.error().message;
        } else if (!fs::remove(file, e) && fs::exists(file, e)) {
            left = report + " holds the report of this failed export and could not be removed";
        }
        return Status::fail(why.code, why.message + "; " + (left.empty() ? "no file was changed" : left + "; no other file was changed"));
    };
    if (const auto st = put(report, {text.begin(), text.end()}); !st) return failed(st.error());
    if (const auto st = music(); !st) {
        if (st.error().code == "io.folder_flush") return st;  // the music is in place, so its report stays
        return failed(st.error());
    }
    return okStatus();
}

}  // namespace mg::exporter
