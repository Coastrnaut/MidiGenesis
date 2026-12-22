// MG-2723: plan marks in a MIDI file (see include/midigenesis/midi/plan_marks.h).
#include "midigenesis/midi/plan_marks.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::midi {
namespace {

const std::string kSection = "mg:section ";
const std::string kMotif = "mg:motif ";
const std::string kMotifNote = "mg:motif_note ";
constexpr std::size_t kMaxName = 64;
constexpr std::size_t kMaxProvenance = 256;

RawEvent textEvent(Tick tick, const std::string& text) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(text.begin(), text.end());
    return e;
}

std::optional<std::string> textAfter(const RawEvent& e, const std::string& prefix) {
    if (!e.isMeta() || e.metaType != 0x01) return std::nullopt;
    const std::string text(e.data.begin(), e.data.end());
    if (text.rfind(prefix, 0) != 0) return std::nullopt;
    return text.substr(prefix.size());
}

// Before the end-of-track event, keeping events in tick order.
void addInOrder(RawTrack& track, RawEvent e) {
    auto end = track.events.end();
    if (end != track.events.begin() && std::prev(end)->isMeta() && std::prev(end)->metaType == 0x2F) --end;
    auto at = std::upper_bound(track.events.begin(), end, e.tick, [](Tick t, const RawEvent& x) { return t < x.tick; });
    track.events.insert(at, std::move(e));
}

std::optional<Json> object(const std::string& body) {
    auto p = Json::parse(body);
    if (!p.ok() || !p.value().isObject()) return std::nullopt;
    return p.value();
}

bool name(const Json& v, std::size_t minLen, std::size_t maxLen) {
    return v.isString() && v.asString().size() >= minLen && v.asString().size() <= maxLen;
}
bool unit(const Json& v) { return v.isNumber() && v.asDouble() >= 0.0 && v.asDouble() <= 1.0; }

std::optional<Section> sectionOf(const Json& j) {
    if (!name(j["type"], 0, kMaxName) || !name(j["label"], 0, kMaxName) || !unit(j["energy"]) || !unit(j["tension"])) return std::nullopt;
    if (!j["bars"].isInt() || j["bars"].asInt() < 1 || j["bars"].asInt() > kPlausibleMaxBars) return std::nullopt;
    Section s;
    s.type = j["type"].asString();
    s.label = j["label"].asString();
    s.bars = static_cast<int>(j["bars"].asInt());
    s.energy = j["energy"].asDouble();
    s.tension = j["tension"].asDouble();
    return s;
}

std::optional<MotifDef> motifOf(const Json& j) {
    if (!name(j["id"], 1, kMaxName) || !name(j["provenance"], 0, kMaxProvenance) || !j["degrees"].isArray() || !j["durations"].isArray())
        return std::nullopt;
    MotifDef m;
    m.id = j["id"].asString();
    m.provenance = j["provenance"].asString();
    for (const auto& d : j["degrees"].asArray()) {
        if (!d.isInt()) return std::nullopt;
        m.degrees.push_back(static_cast<int>(d.asInt()));
    }
    for (const auto& d : j["durations"].asArray()) {
        if (!d.isInt() || d.asInt() <= 0) return std::nullopt;
        m.durations.push_back(d.asInt());
    }
    return m;
}

}  // namespace

void addPlanMarks(const Composition& c, SmfFile& f) {
    if (f.tracks.empty()) return;
    for (const auto& s : c.sections) {
        Json j = Json::object();
        j["bars"] = s.bars;
        j["energy"] = s.energy;
        j["label"] = s.label;
        j["tension"] = s.tension;
        j["type"] = s.type;
        addInOrder(f.tracks[0], textEvent(c.timeMap.barToTick(s.startBar), kSection + j.dump()));
    }
    for (const auto& m : c.motifs) {
        Json j = Json::object();
        Json degrees = Json::array();
        for (const int d : m.degrees) degrees.push(d);
        Json durations = Json::array();
        for (const Tick d : m.durations) durations.push(d);
        j["degrees"] = degrees;
        j["durations"] = durations;
        j["id"] = m.id;
        j["provenance"] = m.provenance;
        addInOrder(f.tracks[0], textEvent(0, kMotif + j.dump()));
    }
    for (std::size_t ti = 0; ti < c.tracks.size() && ti + 1 < f.tracks.size(); ++ti) {
        std::set<std::pair<Tick, std::pair<int, std::string>>> written;  // one mark per start, pitch and motif
        for (const auto& n : c.tracks[ti].notes) {
            if (n.motifId.empty() || !written.insert({n.start, {n.pitch, n.motifId}}).second) continue;
            Json j = Json::object();
            j["motif"] = n.motifId;
            j["pitch"] = n.pitch;
            addInOrder(f.tracks[ti + 1], textEvent(n.start, kMotifNote + j.dump()));
        }
    }
}

bool isPlanMark(const RawEvent& e) {
    return textAfter(e, kSection).has_value() || textAfter(e, kMotif).has_value() || textAfter(e, kMotifNote).has_value();
}

void readPlanMarks(const SmfFile& f, Composition& c, ImportReport& report) {
    auto ignored = [&report](int track, Tick tick, const std::string& why) {
        report.warnings.push_back({"import.plan_mark_ignored", "plan mark not imported: " + why, track, tick});
    };
    // Motifs first, so motif notes can name them.
    for (std::size_t ti = 0; ti < f.tracks.size(); ++ti)
        for (const auto& e : f.tracks[ti].events) {
            const auto body = textAfter(e, kMotif);
            if (!body) continue;
            const auto j = object(*body);
            const auto m = j ? motifOf(*j) : std::nullopt;
            if (!m) { ignored(static_cast<int>(ti), e.tick, "not a valid motif"); continue; }
            if (std::any_of(c.motifs.begin(), c.motifs.end(), [&m](const MotifDef& x) { return x.id == m->id; })) {
                ignored(static_cast<int>(ti), e.tick, "motif '" + m->id + "' is already known");
                continue;
            }
            c.motifs.push_back(*m);
        }
    for (std::size_t ti = 0; ti < f.tracks.size(); ++ti)
        for (const auto& e : f.tracks[ti].events) {
            const int track = static_cast<int>(ti);
            if (const auto body = textAfter(e, kSection)) {
                const auto j = object(*body);
                auto s = j ? sectionOf(*j) : std::nullopt;
                if (!s) { ignored(track, e.tick, "not a valid section"); continue; }
                const auto pos = c.timeMap.tickToBar(e.tick);
                if (pos.tickInBar != 0) { ignored(track, e.tick, "section mark not on a bar line"); continue; }
                s->startBar = pos.bar;
                auto it = std::find_if(c.sections.begin(), c.sections.end(), [&s](const Section& x) { return x.startBar == s->startBar; });
                if (it != c.sections.end()) {
                    s->locked = it->locked;
                    *it = *s;
                } else {
                    auto at = std::find_if(c.sections.begin(), c.sections.end(), [&s](const Section& x) { return x.startBar > s->startBar; });
                    c.sections.insert(at, *s);
                }
            } else if (const auto noteBody = textAfter(e, kMotifNote)) {
                const auto j = object(*noteBody);
                if (!j || !name((*j)["motif"], 1, kMaxName) || !(*j)["pitch"].isInt() || (*j)["pitch"].asInt() < 0 || (*j)["pitch"].asInt() > 127) {
                    ignored(track, e.tick, "not a valid motif note");
                    continue;
                }
                const std::string id = (*j)["motif"].asString();
                const int pitch = static_cast<int>((*j)["pitch"].asInt());
                if (std::none_of(c.motifs.begin(), c.motifs.end(), [&id](const MotifDef& x) { return x.id == id; })) {
                    ignored(track, e.tick, "motif '" + id + "' is not known");
                    continue;
                }
                int matched = 0;
                for (const auto& src : report.sourceTracks) {
                    if (src.smfTrack != track) continue;
                    for (auto& part : c.tracks)
                        if (part.id == src.part)
                            for (auto& n : part.notes)
                                if (n.start == e.tick && n.pitch == pitch) { n.motifId = id; ++matched; }
                }
                if (matched == 0) ignored(track, e.tick, "no note of pitch " + std::to_string(pitch) + " starts here");
            }
        }
}

}  // namespace mg::midi
