#include "midigenesis/core/score.h"

#include <algorithm>
#include <array>
#include <optional>
#include <set>

#include "midigenesis/core/private_marks.h"

namespace mg {

namespace {
constexpr std::array<const char*, 13> kRoleNames = {"drums", "bass", "piano", "lead", "pad", "strings", "arpeggio",
                                                    "guitar", "winds", "brass", "chords", "percussion", "other"};
}

std::string roleName(TrackRole r) { return kRoleNames[static_cast<std::size_t>(r)]; }

Result<TrackRole> roleFromName(const std::string& s) {
    for (std::size_t i = 0; i < kRoleNames.size(); ++i)
        if (s == kRoleNames[i]) return static_cast<TrackRole>(i);
    return Result<TrackRole>::fail("score.unknown_role", "unknown track role '" + s + "'");
}

void Track::sortEvents() {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
        if (a.start != b.start) return a.start < b.start;
        if (a.pitch != b.pitch) return a.pitch < b.pitch;
        return a.id < b.id;
    });
    std::stable_sort(controls.begin(), controls.end(), [](const ControlEvent& a, const ControlEvent& b) { return a.tick < b.tick; });
    const auto isProgram = [](const ControlEvent& e) { return e.type == ControlType::ProgramChange; };
    const auto isBank = [](const ControlEvent& e) { return e.type == ControlType::ControlChange && (e.a == 0 || e.a == 32); };
    for (auto first = controls.begin(); first != controls.end();) {
        const auto last = std::find_if(first, controls.end(), [first](const ControlEvent& e) { return e.tick != first->tick; });
        // MG-4868: after tick 0 a bank select given before a program change stays before it, or the program comes from the old
        // bank. Every other tick, and so every song stored before this rule: program before CC before bend.
        const auto bank = first->tick > 0 ? std::find_if(first, last, isBank) : last;
        const bool bankFirst = std::any_of(bank, last, isProgram);
        std::stable_sort(first, last, [&](const ControlEvent& a, const ControlEvent& b) {
            const auto place = [&](const ControlEvent& e) { return bankFirst && (isBank(e) || isProgram(e)) ? -1 : static_cast<int>(e.type); };
            return place(a) < place(b);
        });
        first = last;
    }
}

int Composition::totalBars() const {
    int bars = 0;
    for (const auto& s : sections) bars = std::max(bars, s.startBar + s.bars);
    if (bars == 0) {
        Tick end = endTick();
        if (end > 0) {
            auto pos = timeMap.tickToBar(end);
            bars = pos.bar + (pos.tickInBar > 0 ? 1 : 0);
        }
    }
    return bars;
}

Tick Composition::endTick() const {
    Tick end = 0;
    for (const auto& t : tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    int secBars = 0;
    for (const auto& s : sections) secBars = std::max(secBars, s.startBar + s.bars);
    if (secBars > 0) end = std::max(end, timeMap.barToTick(secBars));
    return end;
}

Track* Composition::findTrack(StableId id) {
    for (auto& t : tracks)
        if (t.id == id) return &t;
    return nullptr;
}
const Track* Composition::findTrackByRole(TrackRole r) const {
    for (const auto& t : tracks)
        if (t.role == r) return &t;
    return nullptr;
}

// ---------------- serialization ----------------
namespace {
Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.emplace_back(x);
    return Json(std::move(a));
}
Json tickArray(const std::vector<Tick>& v) {
    JsonArray a;
    for (Tick x : v) a.emplace_back(static_cast<std::int64_t>(x));
    return Json(std::move(a));
}
Json keyJson(const KeySignature& k) {
    Json j = Json::object();
    j["tonic"] = k.tonic;
    j["scale"] = k.scale;
    return j;
}
}  // namespace

Json toJson(const Composition& c) {
    Json j = Json::object();
    j["schema"] = "midigenesis.composition";
    // MG-4303: a song with private marks is written as version 2, so a program that doesn't know the marks refuses it.
    j["schemaVersion"] = hasPrivateMarks(c) ? kPrivateMarksSchemaVersion : c.schemaVersion;
    j["title"] = c.title;
    j["seed"] = static_cast<std::int64_t>(c.seed);
    j["nextId"] = static_cast<std::int64_t>(c.nextId);
    j["key"] = keyJson(c.key);
    // OPP-14: written only when the song does not declare them, so declared documents are byte-identical to before.
    if (!c.keyDeclared) j["keyDeclared"] = false;
    if (!c.tempoDeclared) j["tempoDeclared"] = false;
    Json time = Json::object();
    time["ppq"] = c.timeMap.ppq();
    Json tempos = Json::array();
    for (const auto& t : c.timeMap.tempos()) {
        Json e = Json::object();
        e["tick"] = static_cast<std::int64_t>(t.tick);
        e["microsPerQuarter"] = static_cast<std::int64_t>(t.microsPerQuarter);
        tempos.push(e);
    }
    time["tempos"] = tempos;
    Json meters = Json::array();
    for (const auto& m : c.timeMap.meters()) {
        Json e = Json::object();
        e["bar"] = m.bar;
        e["numerator"] = m.numerator;
        e["denominator"] = m.denominator;
        meters.push(e);
    }
    time["meters"] = meters;
    j["time"] = time;
    Json kc = Json::array();
    for (const auto& k : c.keyChanges) {
        Json e = Json::object();
        e["bar"] = k.bar;
        e["key"] = keyJson(k.key);
        kc.push(e);
    }
    j["keyChanges"] = kc;
    Json secs = Json::array();
    for (const auto& s : c.sections) {
        Json e = Json::object();
        e["label"] = s.label;
        e["type"] = s.type;
        e["startBar"] = s.startBar;
        e["bars"] = s.bars;
        e["energy"] = s.energy;
        e["tension"] = s.tension;
        e["locked"] = s.locked;
        secs.push(e);
    }
    j["sections"] = secs;
    Json chords = Json::array();
    for (const auto& ch : c.chords) {
        Json e = Json::object();
        e["start"] = static_cast<std::int64_t>(ch.start);
        e["duration"] = static_cast<std::int64_t>(ch.duration);
        e["symbol"] = ch.symbol;
        e["roman"] = ch.roman;
        e["root"] = ch.root;
        e["pitchClasses"] = intArray(ch.pitchClasses);
        e["bass"] = ch.bass;
        e["locked"] = ch.locked;
        if (ch.estimated) e["estimated"] = true;
        chords.push(e);
    }
    j["chords"] = chords;
    Json motifs = Json::array();
    for (const auto& m : c.motifs) {
        Json e = Json::object();
        e["id"] = m.id;
        e["degrees"] = intArray(m.degrees);
        e["durations"] = tickArray(m.durations);
        e["provenance"] = m.provenance;
        motifs.push(e);
    }
    j["motifs"] = motifs;
    Json tracks = Json::array();
    for (const auto& t : c.tracks) {
        Json e = Json::object();
        e["id"] = static_cast<std::int64_t>(t.id);
        e["name"] = t.name;
        e["role"] = roleName(t.role);
        e["channel"] = t.channel;
        e["program"] = t.program;
        e["engine"] = t.engine;
        e["locked"] = t.locked;
        e["muted"] = t.muted;
        e["solo"] = t.solo;
        if (!t.group.empty()) e["group"] = t.group;  // MG-438: absent when unset (existing bytes unchanged)
        if (t.sourcePort >= 0 && t.sourceChannel >= 0) {  // MG-3582: absent when unset (existing bytes unchanged)
            Json route = Json::object();
            route["port"] = t.sourcePort;
            route["channel"] = t.sourceChannel;
            e["source"] = route;
        }
        if (t.sourceTrack >= 0) e["source_track"] = t.sourceTrack;  // MG-2177: absent when unset (existing bytes unchanged)
        Json notes = Json::array();
        for (const auto& n : t.notes) {
            // compact positional form: [id,start,duration,pitch,velocity,articulation,locked,motif]
            JsonArray a{Json(static_cast<std::int64_t>(n.id)), Json(static_cast<std::int64_t>(n.start)),
                        Json(static_cast<std::int64_t>(n.duration)), Json(n.pitch), Json(n.velocity),
                        Json(static_cast<int>(n.articulation)), Json(n.locked), Json(n.motifId)};
            if (n.releaseVelocity != 0) a.push_back(Json(n.releaseVelocity));  // MG-3556: only when kept (existing bytes unchanged)
            notes.push(Json(std::move(a)));
        }
        e["notes"] = notes;
        Json ctl = Json::array();
        for (const auto& ce : t.controls) {
            JsonArray a{Json(static_cast<std::int64_t>(ce.tick)), Json(static_cast<int>(ce.type)), Json(ce.a), Json(ce.b)};
            ctl.push(Json(std::move(a)));
        }
        e["controls"] = ctl;
        tracks.push(e);
    }
    j["tracks"] = tracks;
    Json meta = Json::object();
    for (const auto& [k, v] : c.metadata) meta[k] = v;
    j["metadata"] = meta;
    return j;
}

Result<Json> migrateCompositionJson(const Json& j) {
    if (!j.isObject()) return Result<Json>::fail("schema.not_object", "composition must be a JSON object");
    if (j["schema"].asString() != "midigenesis.composition")
        return Result<Json>::fail("schema.wrong_type", "document is not a midigenesis.composition");
    if (!j["schemaVersion"].isInt()) return Result<Json>::fail("schema.no_version", "missing integer schemaVersion");
    std::int64_t v = j["schemaVersion"].asInt();
    if (v > kPrivateMarksSchemaVersion)
        return Result<Json>::fail("schema.unknown_version", "schemaVersion " + std::to_string(v) + " is newer than supported " + std::to_string(kPrivateMarksSchemaVersion));
    if (v < 0) return Result<Json>::fail("schema.unknown_version", "negative schemaVersion");
    Json out = j;
    if (v == 0) {
        // v0 (pre-release draft) stored "bpm" at top level and lacked keyChanges/motifs.
        if (!out.contains("time")) {
            Json time = Json::object();
            time["ppq"] = out["ppq"].asInt(480);
            Json tempo = Json::object();
            tempo["tick"] = 0;
            tempo["microsPerQuarter"] = static_cast<std::int64_t>(TempoChange::microsFromBpm(out["bpm"].asDouble(120.0)));
            Json tempos = Json::array();
            tempos.push(tempo);
            time["tempos"] = tempos;
            Json meter = Json::object();
            meter["bar"] = 0; meter["numerator"] = 4; meter["denominator"] = 4;
            Json meters = Json::array();
            meters.push(meter);
            time["meters"] = meters;
            out["time"] = time;
        }
        out.mutObject().erase("bpm");
        out.mutObject().erase("ppq");
        if (!out.contains("keyChanges")) out["keyChanges"] = Json::array();
        if (!out.contains("motifs")) out["motifs"] = Json::array();
        out["schemaVersion"] = kSchemaVersion;
    }
    return out;
}

std::size_t assignMissingTrackIds(Composition& c) {
    std::set<StableId> seen;
    bool needed = false;
    for (const auto& t : c.tracks)
        if (t.id == 0 || !seen.insert(t.id).second) needed = true;
    if (!needed) return 0;
    StableId used = 0;
    for (const auto& t : c.tracks) {
        used = std::max(used, t.id);
        for (const auto& n : t.notes) used = std::max(used, n.id);
    }
    if (c.nextId <= used) c.nextId = used + 1;
    seen.clear();
    std::size_t given = 0;
    for (auto& t : c.tracks) {
        if (t.id == 0 || !seen.insert(t.id).second) {
            t.id = c.allocateId();
            seen.insert(t.id);
            ++given;
        }
    }
    return given;
}

namespace {
bool inRange(std::int64_t v, std::int64_t lo, std::int64_t hi) { return v >= lo && v <= hi; }
}

Result<Composition> compositionFromJson(const Json& raw) {
    // MG-551 follow-up (1M-note songs): only a v0 document is rewritten by the migration; a current document is read in
    // place instead of deep-copying its whole tree first (same checks, same result).
    std::optional<Json> migrated;
    const Json* src = &raw;
    if (!(raw.isObject() && raw["schema"].asString() == "midigenesis.composition" && raw["schemaVersion"].isInt() &&
          raw["schemaVersion"].asInt() >= 1 && raw["schemaVersion"].asInt() <= kPrivateMarksSchemaVersion)) {
        auto mig = migrateCompositionJson(raw);
        if (!mig) return mig.error();
        migrated = std::move(mig).take();
        src = &*migrated;
    }
    const Json& j = *src;
    using R = Result<Composition>;
    Composition c;
    const int storedVersion = static_cast<int>(j["schemaVersion"].asInt());
    c.schemaVersion = std::min(storedVersion, kSchemaVersion);  // version 2 only says that private marks are stored
    c.title = j["title"].asString("Untitled");
    c.seed = static_cast<std::uint64_t>(j["seed"].asInt(0));
    c.nextId = static_cast<StableId>(j["nextId"].asInt(1));
    c.key.tonic = static_cast<int>(j["key"]["tonic"].asInt(0));
    c.key.scale = j["key"]["scale"].asString("major");
    if (!inRange(c.key.tonic, 0, 11)) return R::fail("schema.range", "key tonic out of range");
    c.keyDeclared = !j.contains("keyDeclared") || j["keyDeclared"].asBool(true);
    c.tempoDeclared = !j.contains("tempoDeclared") || j["tempoDeclared"].asBool(true);
    const Json& time = j["time"];
    std::int64_t ppq = time["ppq"].asInt(480);
    if (!inRange(ppq, 1, 32767)) return R::fail("schema.range", "ppq out of range");
    try {
        TimeMap tm(static_cast<int>(ppq));
        std::vector<TempoChange> tempos;
        for (const auto& t : time["tempos"].asArray()) {
            std::int64_t us = t["microsPerQuarter"].asInt(0);
            if (!inRange(us, 1, 16'777'215)) {
                tm.setTempos(tempos);  // the first fault of the file is named: an earlier tempo may lie before the start
                return R::fail("schema.range", "tempo out of range");
            }
            tempos.push_back({t["tick"].asInt(0), static_cast<std::uint32_t>(us)});
        }
        tm.setTempos(tempos);
        std::vector<MeterChange> meters;
        for (const auto& m : time["meters"].asArray())
            meters.push_back({static_cast<int>(m["bar"].asInt(0)), static_cast<int>(m["numerator"].asInt(4)), static_cast<int>(m["denominator"].asInt(4))});
        tm.setMeters(meters);
        c.timeMap = tm;
    } catch (const std::exception& e) {
        return R::fail("schema.time", e.what());
    }
    for (const auto& k : j["keyChanges"].asArray())
        c.keyChanges.push_back({static_cast<int>(k["bar"].asInt()), {static_cast<int>(k["key"]["tonic"].asInt()), k["key"]["scale"].asString("major")}});
    for (const auto& s : j["sections"].asArray()) {
        Section sec;
        sec.label = s["label"].asString();
        sec.type = s["type"].asString();
        sec.startBar = static_cast<int>(s["startBar"].asInt());
        sec.bars = static_cast<int>(s["bars"].asInt());
        sec.energy = s["energy"].asDouble(0.5);
        sec.tension = s["tension"].asDouble(0.5);
        sec.locked = s["locked"].asBool();
        if (sec.startBar < 0 || sec.bars < 0) return R::fail("schema.range", "section bars negative");
        c.sections.push_back(sec);
    }
    for (const auto& ch : j["chords"].asArray()) {
        ChordEvent e;
        e.start = ch["start"].asInt();
        e.duration = ch["duration"].asInt();
        e.symbol = ch["symbol"].asString();
        e.roman = ch["roman"].asString();
        e.root = static_cast<int>(ch["root"].asInt());
        for (const auto& pc : ch["pitchClasses"].asArray()) e.pitchClasses.push_back(static_cast<int>(pc.asInt()));
        e.bass = static_cast<int>(ch["bass"].asInt(-1));
        e.locked = ch["locked"].asBool();
        e.estimated = ch["estimated"].asBool();
        c.chords.push_back(e);
    }
    for (const auto& m : j["motifs"].asArray()) {
        MotifDef md;
        md.id = m["id"].asString();
        for (const auto& d : m["degrees"].asArray()) md.degrees.push_back(static_cast<int>(d.asInt()));
        for (const auto& d : m["durations"].asArray()) md.durations.push_back(d.asInt());
        md.provenance = m["provenance"].asString();
        c.motifs.push_back(md);
    }
    for (const auto& t : j["tracks"].asArray()) {
        Track tr;
        tr.id = static_cast<StableId>(t["id"].asInt());
        tr.name = t["name"].asString();
        auto role = roleFromName(t["role"].asString("other"));
        if (!role) return role.error();
        tr.role = role.value();
        tr.channel = static_cast<int>(t["channel"].asInt());
        tr.program = static_cast<int>(t["program"].asInt());
        if (!inRange(tr.channel, 0, 15) || !inRange(tr.program, 0, 127)) return R::fail("schema.range", "track channel/program out of range");
        tr.engine = t["engine"].asString();
        tr.locked = t["locked"].asBool();
        tr.muted = t["muted"].asBool();
        tr.solo = t["solo"].asBool();
        tr.group = t["group"].asString();
        if (tr.group.size() > 64) return R::fail("schema.range", "track group longer than 64 bytes");
        if (t.contains("source")) {  // MG-3582: a source route is both parts or none
            const Json& route = t["source"];
            if (!route.isObject() || !route["port"].isInt() || !route["channel"].isInt())
                return R::fail("schema.range", "track source needs a port and a channel");
            const auto port = route["port"].asInt();
            const auto channel = route["channel"].asInt();
            if (!inRange(port, 0, 255) || !inRange(channel, 0, 15))
                return R::fail("schema.range", "track source port must be 0..255 and channel 0..15");
            tr.sourcePort = static_cast<int>(port);
            tr.sourceChannel = static_cast<int>(channel);
        }
        if (t.contains("source_track")) {  // MG-2177: the SMF track an imported part came from
            const Json& st = t["source_track"];
            if (!st.isInt() || !inRange(st.asInt(), 0, 65535)) return R::fail("schema.range", "track source_track must be 0..65535");
            tr.sourceTrack = static_cast<int>(st.asInt());
        }
        for (const auto& n : t["notes"].asArray()) {
            const auto& a = n.asArray();
            if (a.size() < 5) return R::fail("schema.note", "note array too short");
            Note note;
            note.id = static_cast<StableId>(a[0].asInt());
            note.start = a[1].asInt();
            note.duration = a[2].asInt();
            note.pitch = static_cast<int>(a[3].asInt());
            note.velocity = static_cast<int>(a[4].asInt());
            if (a.size() > 5) note.articulation = static_cast<Articulation>(std::clamp<std::int64_t>(a[5].asInt(), 0, 5));
            if (a.size() > 6) note.locked = a[6].asBool();
            if (a.size() > 7) note.motifId = a[7].asString();
            if (a.size() > 8) {  // MG-3556: release velocity
                note.releaseVelocity = static_cast<int>(a[8].asInt());
                if (!inRange(note.releaseVelocity, 1, 127)) return R::fail("schema.note", "note release velocity outside 1..127");
            }
            if (!inRange(note.pitch, 0, 127) || !inRange(note.velocity, 1, 127) || note.duration <= 0 || note.start < 0)
                return R::fail("schema.note", "note field out of range");
            tr.notes.push_back(note);
        }
        for (const auto& ce : t["controls"].asArray()) {
            const auto& a = ce.asArray();
            if (a.size() < 4) return R::fail("schema.control", "control array too short");
            std::int64_t type = a[1].asInt();
            if (!inRange(type, 0, 4)) return R::fail("schema.control", "control type out of range");
            tr.controls.push_back({a[0].asInt(), static_cast<ControlType>(type), static_cast<int>(a[2].asInt()), static_cast<int>(a[3].asInt())});
        }
        c.tracks.push_back(std::move(tr));
    }
    for (const auto& [k, v] : j["metadata"].asObject()) c.metadata[k] = v.asString();
    // MG-4303: version and marks belong together. One without the other is damage, and damaged marks mean "private".
    if ((storedVersion == kPrivateMarksSchemaVersion) != hasPrivateMarks(c)) c.metadata[kPrivateMarksKey] = "unreadable";
    return c;
}

}  // namespace mg
