// MG-295 MIDI production export (see include/midigenesis/export/production_midi.h). Qt-free; no network.
#include "midigenesis/export/production_midi.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"

namespace mg::exporter {
namespace fs = std::filesystem;

namespace {
const char* const kArtNames[kArticulationCount] = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};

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

std::string articulationName(Articulation a) { return kArtNames[static_cast<int>(a)]; }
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
            if (key == kArtNames[i]) idx = i;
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
                ++s.keyswitchCount;
            } else if (m.mode == ArticulationMode::Controller) {
                artControls.push_back({start, ControlType::ControlChange, m.controller, m.value});
                ++s.articulationEvents;
            }
        }
        t.controls.insert(t.controls.end(), artControls.begin(), artControls.end());
        out.keyswitches += s.keyswitchCount;
    }
    out.song = midi::compositionToSmf(c, midi::SmfExportVersion::V3, &out.midiReport);
    // Keyswitch notes go before the first note event of each track so that, at equal ticks, the keyswitch note-on
    // precedes the musical note-on (the writer's ordering is stable within a rank).
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        if (keyswitches[ti].empty()) continue;
        auto& ev = out.song.tracks[ti + 1].events;
        auto firstNote = std::find_if(ev.begin(), ev.end(), [](const midi::RawEvent& e) { return !e.isMeta() && !e.isSysEx() && (e.kind() == 0x90 || e.kind() == 0x80); });
        std::vector<midi::RawEvent> ins;
        const int ch = c.tracks[ti].channel & 0x0F;
        for (const auto& k : keyswitches[ti]) {
            ins.push_back(chanEvent(k.on, 0x90, ch, {static_cast<std::uint8_t>(k.pitch), static_cast<std::uint8_t>(std::clamp(map.velocity, 1, 127))}));
            ins.push_back(chanEvent(k.off, 0x80, ch, {static_cast<std::uint8_t>(k.pitch), 64}));
        }
        ev.insert(firstNote, ins.begin(), ins.end());
    }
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
        if (t.notes.empty() && t.controls.empty()) s.excluded = "empty";
        else if (opt.excludeMuted && t.muted) s.excluded = "muted";
    }
    return out;
}

midi::SmfFile stemSmf(const ProductionSmf& p, std::size_t trackIndex) {
    midi::SmfFile f;
    f.format = 1;
    f.division = p.song.division;
    f.tracks = {p.song.tracks[0], p.song.tracks[trackIndex + 1]};
    midi::namePartFile(f);  // SMF export version 2: the stem's part name is the first track name a DAW sees
    return f;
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

std::string keyName(int pitch, int middleCOctave) {
    static const char* const kPc[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int p = std::clamp(pitch, 0, 127);
    return std::string(kPc[p % 12]) + std::to_string(p / 12 - 5 + middleCOctave);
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
        entries[kArtNames[i]] = x;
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

std::string dawImportChecklist(const Json& m) {
    std::ostringstream o;
    o << "# DAW import checklist: " << m["title"].asString() << "\n\n"
      << "Generated by MidiGenesis (MG-295) from stems.json. Status of the real DAW import: **pending human validation**\n"
      << "(fill in the result in your own notes or the evidence record; this file never records a pass).\n\n"
      << "Procedure: see docs/guides/professional.md#export (Ableton Live 12: drag `" << m["song"]["file"].asString()
      << "` or the files in `stems/` from the browser into the Arrangement View, or use Create > Import MIDI File).\n\n"
      << "## Song\n\n"
      << "- [ ] Resolution " << m["ppq"].asInt() << " ticks per quarter note; " << m["bars"].asInt() << " bars; end at tick " << m["end_tick"].asInt()
      << " (" << fmtSeconds(m["duration_seconds"].asDouble()) << " s)\n";
    for (const auto& t : m["tempos"].asArray())
        o << "- [ ] Tempo " << fmtBpm(t["bpm"].asDouble()) << " BPM at tick " << t["tick"].asInt() << " (bar " << t["bar"].asInt() << ")\n";
    for (const auto& t : m["meters"].asArray())
        o << "- [ ] Time signature " << t["numerator"].asInt() << "/" << t["denominator"].asInt() << " at tick " << t["tick"].asInt()
          << (t["bar"].isInt() ? " (bar " + std::to_string(t["bar"].asInt()) + ")" : std::string()) << "\n";
    o << "- [ ] Song file `" << m["song"]["file"].asString() << "` imports as " << (m["song"]["tracks"].asInt() - 1)
      << " MIDI tracks (plus the tempo/marker track) in the order below\n"
      << "- [ ] Every stem file starts at bar 1 and ends at the same time as the song\n"
      // MG-1039 (R8F12-AC03): host behavior with stems that carry tempo changes is documented, never claimed.
      << "- Tempo and time-signature changes are written to the song file and to the conductor track of every stem. Whether a DAW "
         "applies them when only a stem is imported depends on the DAW; import the song file first to set the project tempo map "
         "(pending human validation).\n\n"
      << "## Tracks\n\n| # | File | Name | Channel | Program | Notes | Pitch range | Keyswitches | Lanes |\n|---|---|---|---|---|---|---|---|---|\n";
    for (const auto& s : m["stems"].asArray()) {
        std::string range = s["pitch_min"].isNull() ? std::string("-") : keyName(static_cast<int>(s["pitch_min"].asInt()), 4) + ".." + keyName(static_cast<int>(s["pitch_max"].asInt()), 4);
        std::string lanes;
        for (const auto& l : s["lanes"].asArray()) lanes += (lanes.empty() ? "" : ", ") + l["target"].asString() + " (" + std::to_string(l["events"].asInt()) + ")";
        o << "| " << s["index"].asInt() << " | " << (s["file"].isNull() ? "excluded: " + s["excluded"].asString() : "`" + s["file"].asString() + "`") << " | "
          << s["name"].asString() << " | " << s["channel"].asInt() << " | " << s["program"].asInt() << " " << s["gm_name"].asString() << " | "
          << s["note_count"].asInt() << " | " << range << " | " << s["keyswitch_count"].asInt() << " | " << (lanes.empty() ? "-" : lanes) << " |\n";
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
    for (const auto& l : m["options"]["lanes"].asArray())
        o << "- [ ] Track " << l["track"].asInt() << ": " << l["target"].asString() << " (" << l["interpolation"].asString() << ", " << l["events"].asInt()
          << " events) visible as an envelope / automation lane on the clip\n";
    o << "\n## Result\n\n- DAW and version:\n- Date and person:\n- Observed differences:\n- Result (passed / failed): pending\n";
    return o.str();
}

Result<ProductionResult> exportProductionMidi(const Composition& c, const std::string& parentDir, const ProductionOptions& opt) {
    using R = Result<ProductionResult>;
    std::error_code ec;
    fs::path parent = pathFromUtf8(parentDir);
    if (!fs::is_directory(parent, ec)) return R::fail("production.no_parent", "destination directory does not exist: " + parentDir);
    bool anyEvents = false;
    for (const auto& t : c.tracks) anyEvents = anyEvents || !t.notes.empty() || !t.controls.empty();
    if (!anyEvents) return R::fail("production.empty", "the composition has no notes or controller events");
    const std::string name = safeFileName(opt.name.empty() ? c.title : opt.name);
    fs::path finalDir = parent / pathFromUtf8(name);
    if (fs::exists(finalDir, ec)) return R::fail("production.exists", "destination already exists (never overwritten): " + pathToUtf8(finalDir));
    auto built = buildProductionSmf(c, opt);
    if (!built) return built.error();
    const ProductionSmf& p = built.value();

    char token[32];
    std::snprintf(token, sizeof token, "%llx", static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::path staging = parent / pathFromUtf8(name + ".partial-" + token);
    fs::create_directories(staging / "stems", ec);
    if (ec) return R::fail("production.io", "cannot create staging folder: " + ec.message());
    auto cleanup = [&] { std::error_code e2; fs::remove_all(staging, e2); };

    ProductionResult res;
    auto write = [&](const std::string& rel, const std::vector<std::uint8_t>& bytes) -> Status {
        auto st = midi::writeFileAtomic(pathToUtf8(staging / pathFromUtf8(rel)), bytes);
        if (st) res.files.push_back(rel);
        return st;
    };
    const auto songBytes = midi::writeSmf(p.song);
    const std::string songFile = name + ".mid";
    if (auto st = write(songFile, songBytes); !st) { cleanup(); return st.error(); }
    res.songSha256 = sha256Hex(songBytes);
    res.midiReport = p.midiReport;

    Json meta = Json::object();
    meta["format"] = "mg.stems";
    meta["version"] = 2;  // 2: SMF export version 2 (same-key overlaps resolved, stems named after their part)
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
    meta["options"] = options;
    Json song = Json::object();
    song["file"] = songFile;
    song["sha256"] = res.songSha256;
    song["bytes"] = static_cast<std::int64_t>(songBytes.size());
    song["tracks"] = static_cast<std::int64_t>(p.song.tracks.size());
    meta["song"] = song;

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
            char idx[16];
            std::snprintf(idx, sizeof idx, "%02zu", ti + 1);
            const std::string rel = "stems/" + std::string(idx) + "-" + safeFileName(displayName(t)) + ".mid";
            const auto bytes = midi::writeSmf(stemSmf(p, ti));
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
    const std::string metaText = meta.dump(1) + "\n";
    if (auto st = write("stems.json", std::vector<std::uint8_t>(metaText.begin(), metaText.end())); !st) { cleanup(); return st.error(); }
    const std::string checklist = dawImportChecklist(meta);
    if (auto st = write("daw_import_checklist.md", std::vector<std::uint8_t>(checklist.begin(), checklist.end())); !st) { cleanup(); return st.error(); }
    if (fs::exists(finalDir, ec)) { cleanup(); return R::fail("production.exists", "destination appeared during export: " + pathToUtf8(finalDir)); }
    fs::rename(staging, finalDir, ec);
    if (ec) { cleanup(); return R::fail("production.io", "cannot move the export into place: " + ec.message()); }
    res.directory = pathToUtf8(finalDir);
    res.keyswitches = p.keyswitches;
    res.laneEvents = p.laneEvents;
    res.metadata = meta;
    return res;
}

}  // namespace mg::exporter
