// See mgl/direction_effects.h.
#include "midigenesis/mgl/direction_effects.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string_view>

#include "midigenesis/analysis/import_estimate.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {
namespace {

std::string number(double v) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%g", v);
    return buffer;
}
std::string twoDigits(double v) {
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.2f", v);
    return buffer;
}
std::string upper(std::string s) {
    for (char& c : s) c = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    return s;
}

// A direction and how to take it out of a copy of the plan.
struct Direction {
    std::string path, kind, text;
    SourceLocation loc;
    bool neutral = false;  // written at the value that changes nothing
    std::function<void(Document&)> remove;
};

std::vector<Direction> directionsOf(const Document& doc) {
    std::vector<Direction> out;
    const auto add = [&](std::string path, std::string kind, std::string text, SourceLocation loc, std::function<void(Document&)> remove, bool neutral = false) {
        out.push_back({path, std::move(kind), std::move(text), tokenSpan(doc, path, loc), neutral, std::move(remove)});
    };
    if (doc.arrangeEnergy) add("/arrange", "arrange_energy", "ARRANGE ENERGY", doc.loc, [](Document& d) { d.arrangeEnergy = false; });
    if (doc.cueSeconds) add("/cue_seconds", "cue", "CUE " + number(*doc.cueSeconds) + " SECONDS", doc.cueLoc, [](Document& d) { d.cueSeconds.reset(); });  // MG-2339
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        const std::string p = "/sections/" + std::to_string(i), name = "section " + s.name + ": ";
        if (s.energy)
            add(p + "/energy", "energy", name + "ENERGY " + number(*s.energy) + (s.energyTo ? " TO " + number(*s.energyTo) : ""), s.loc,
                [i](Document& d) { d.sections[i].energy.reset(); d.sections[i].energyTo.reset(); }, *s.energy == 0.5 && s.energyTo.value_or(0.5) == 0.5);
        if (s.energyTo)
            add(p + "/energy_to", "energy_to", name + "the ramp end TO " + number(*s.energyTo) + " of ENERGY", s.loc, [i](Document& d) { d.sections[i].energyTo.reset(); });
        if (s.tension)
            add(p + "/tension", "tension", name + "TENSION " + number(*s.tension), s.loc, [i](Document& d) { d.sections[i].tension.reset(); }, *s.tension == 0.5);
        if (s.velocity)
            add(p + "/velocity", "velocity", name + "VELOCITY " + std::to_string(*s.velocity) + (s.velocityTo ? " TO " + std::to_string(*s.velocityTo) : ""), s.loc,
                [i](Document& d) { d.sections[i].velocity.reset(); d.sections[i].velocityTo.reset(); });
        if (s.velocityTo)
            add(p + "/velocity_to", "velocity_to", name + "the ramp end TO " + std::to_string(*s.velocityTo) + " of VELOCITY", s.loc, [i](Document& d) { d.sections[i].velocityTo.reset(); });
        for (std::size_t k = 0; k < s.levels.size(); ++k)
            add(p + "/levels/" + std::to_string(k), "level", name + "the level of bars " + std::to_string(s.levels[k].from) + ".." + std::to_string(s.levels[k].to), s.loc,
                [i, k](Document& d) { d.sections[i].levels.erase(d.sections[i].levels.begin() + static_cast<std::ptrdiff_t>(k)); });
        if (s.ending)
            add(p + "/ending", "ending", name + "ENDING " + upper(*s.ending), s.loc, [i](Document& d) {
                d.sections[i].ending.reset();
                d.sections[i].endingBeat.reset();
                d.sections[i].endingBars.reset();
            });
    }
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) {
        const HarmonyStmt& h = doc.harmonies[i];
        const std::string p = "/harmonies/" + std::to_string(i), name = "harmony " + h.name + ": ";
        if (h.voicing) add(p + "/voicing", "voicing", name + "VOICING " + upper(*h.voicing), h.loc, [i](Document& d) { d.harmonies[i].voicing.reset(); });
        for (std::size_t k = 0; k < h.cadences.size(); ++k)
            add(p + "/cadences/" + std::to_string(k), "cadence",
                name + "CADENCE " + upper(h.cadences[k].type) + (h.cadences[k].bar ? " AT BAR " + std::to_string(*h.cadences[k].bar) : ""), h.loc,
                [i, k](Document& d) { d.harmonies[i].cadences.erase(d.harmonies[i].cadences.begin() + static_cast<std::ptrdiff_t>(k)); });
    }
    for (std::size_t i = 0; i < doc.themes.size(); ++i)
        if (doc.themes[i].development)
            add("/themes/" + std::to_string(i) + "/development", "development", "theme " + doc.themes[i].name + ": DEVELOPMENT " + upper(*doc.themes[i].development), doc.themes[i].loc,
                [i](Document& d) { d.themes[i].development.reset(); });
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = "/tracks/" + std::to_string(i), name = "track " + t.name + ": ";
        if (t.follow)
            add(p + "/follow", "follow", name + "FOLLOW " + (t.follow->kind == FollowKind::Track ? "TRACK" : "HARMONY") + (t.follow->target.empty() ? "" : " " + t.follow->target), t.loc,
                [i](Document& d) { d.tracks[i].follow.reset(); });
        if (t.density) add(p + "/density", "density", name + "DENSITY " + number(*t.density), t.loc, [i](Document& d) { d.tracks[i].density.reset(); }, *t.density == 1.0);
        if (t.variation) add(p + "/variation", "variation", name + "VARIATION " + number(*t.variation), t.loc, [i](Document& d) { d.tracks[i].variation.reset(); }, *t.variation == 0.0);
        for (const auto& [param, value] : t.params)
            add(p + "/params/" + param, "param", name + "PARAM " + param + " = " + number(value), t.loc, [i, key = param](Document& d) { d.tracks[i].params.erase(key); });
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            const std::string op = p + "/overrides/" + std::to_string(k), in = "track " + t.name + " in " + o.section + ": ";
            if (o.density) add(op + "/density", "density", in + "DENSITY " + number(*o.density), t.loc, [i, k](Document& d) { d.tracks[i].overrides[k].density.reset(); });
            if (o.variation) add(op + "/variation", "variation", in + "VARIATION " + number(*o.variation), t.loc, [i, k](Document& d) { d.tracks[i].overrides[k].variation.reset(); });
            for (const auto& [param, value] : o.params)
                add(op + "/params/" + param, "param", in + "PARAM " + param + " = " + number(value), t.loc, [i, k, key = param](Document& d) { d.tracks[i].overrides[k].params.erase(key); });
            for (std::size_t c = 0; c < o.controllers.size(); ++c)
                add(op + "/controllers/" + std::to_string(c), "controller", in + "CC " + std::to_string(o.controllers[c].controller) + " = " + std::to_string(o.controllers[c].from), t.loc,
                    [i, k, c](Document& d) {
                        auto& all = d.tracks[i].overrides[k].controllers;
                        all.erase(all.begin() + static_cast<std::ptrdiff_t>(c));
                    });
        }
    }
    return out;
}

// The table under FR-004 of the spec.
bool actsAsMeant(const std::string& kind, const NoteChanges& c) {
    if (kind == "energy" || kind == "energy_to" || kind == "velocity" || kind == "velocity_to") return c.loudness;
    if (kind == "level" || kind == "ending") return c.loudness || c.starts || c.lengths;
    if (kind == "tension") return c.starts || c.pitches || c.loudness;
    if (kind == "density") return c.starts || c.lengths;
    if (kind == "variation") return c.pitches || c.loudness;
    if (kind == "controller") return c.controllers;
    if (kind == "follow" || kind == "voicing") return c.pitches;
    if (kind == "cadence") return c.pitches || c.lengths;
    if (kind == "development") return c.starts || c.pitches || c.lengths;
    if (kind == "arrange_energy") return c.starts;
    if (kind == "cue") return c.tempo;  // MG-2339
    return c.any();  // param
}

std::map<Tick, std::vector<const Note*>> byStart(const Track& t) {
    std::map<Tick, std::vector<const Note*>> m;
    for (const Note& n : t.notes) m[n.start].push_back(&n);
    for (auto& [start, notes] : m)
        std::stable_sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) { return a->pitch < b->pitch; });
    return m;
}

const Track* sameTrack(const Composition& c, std::size_t index, const Track& t, std::size_t count) {
    if (c.tracks.size() == count) return &c.tracks[index];
    for (const Track& x : c.tracks)
        if (x.name == t.name) return &x;
    return nullptr;
}

void compareTracks(const Track& a, const Track& b, NoteChanges& out) {
    const auto x = byStart(a), y = byStart(b);
    std::set<Tick> starts;
    for (const auto& [start, notes] : x) starts.insert(start);
    for (const auto& [start, notes] : y) starts.insert(start);
    for (Tick start : starts) {
        const auto i = x.find(start), j = y.find(start);
        const std::size_t n = i == x.end() ? 0 : i->second.size(), m = j == y.end() ? 0 : j->second.size(), both = std::min(n, m);
        if (n != m) {
            out.starts = true;
            out.notes += std::max(n, m) - both;
        }
        for (std::size_t k = 0; k < both; ++k) {
            const Note &p = *i->second[k], &q = *j->second[k];
            const bool pitch = n == m && p.pitch != q.pitch, length = p.duration != q.duration, loud = p.velocity != q.velocity;
            out.pitches = out.pitches || pitch;
            out.lengths = out.lengths || length;
            out.loudness = out.loudness || loud;
            out.notes += pitch || length || loud ? 1 : 0;
        }
    }
    if (a.controls != b.controls) {
        out.controllers = true;
        const std::size_t both = std::min(a.controls.size(), b.controls.size());
        out.notes += std::max(a.controls.size(), b.controls.size()) - both;
        for (std::size_t k = 0; k < both; ++k) out.notes += a.controls[k] == b.controls[k] ? 0 : 1;
    }
}

// The warning of the compile that names this direction, without its code and place.
const Diagnostic* knownReason(const std::vector<Diagnostic>& ds, const std::string& path) {
    for (const Diagnostic& d : ds)
        if (d.code == kNoEffectCode && (d.path == path || (path.starts_with(d.path) && !d.path.empty() && path[d.path.size()] == '/'))) return &d;
    return nullptr;
}

// Energy from loudness: v = v0 (0.6 + 0.4 e) / 0.8, solved for e, mean over the notes at `tick` that both songs have.
std::optional<double> energyAt(const Composition& with, const Composition& without, Tick tick) {
    double sum = 0.0;
    int count = 0;
    for (std::size_t i = 0; i < with.tracks.size(); ++i) {
        const Track* other = sameTrack(without, i, with.tracks[i], with.tracks.size());
        if (!other) continue;
        for (const Note& n : with.tracks[i].notes) {
            if (n.start != tick || n.velocity <= 1 || n.velocity >= 127) continue;
            for (const Note& o : other->notes)
                if (o.start == tick && o.pitch == n.pitch && o.velocity > 1 && o.velocity < 127) {
                    sum += (0.8 * n.velocity / o.velocity - 0.6) / 0.4;
                    ++count;
                    break;
                }
        }
    }
    if (count == 0) return std::nullopt;
    return sum / count;
}

std::vector<RampEnds> rampEnds(const Document& doc, const CompileOptions& options, const Composition& song) {
    std::vector<RampEnds> out;
    const auto tl = buildTimeline(doc);
    if (!tl.ok()) return out;
    const auto arrangement = compileArrangement(doc, *tl.timeline);
    if (!arrangement.ok()) return out;
    for (std::size_t i = 0; i < doc.sections.size() && i < arrangement.arrangement->sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        if (!s.energy || !s.energyTo) continue;
        const Tick from = arrangement.arrangement->sections[i].startTick, to = arrangement.arrangement->sections[i].endTick;
        std::optional<Tick> first, last;
        for (const Track& t : song.tracks)
            for (const Note& n : t.notes) {
                if (n.start < from || n.start >= to) continue;
                first = std::min(first.value_or(n.start), n.start);
                last = std::max(last.value_or(n.start), n.start);
            }
        if (!first) continue;
        Document plain = doc;
        plain.sections[i].energy.reset();
        plain.sections[i].energyTo.reset();
        const CompileResult without = compile(plain, options);
        const auto point = [&](Tick tick) {
            RampPoint p;
            p.tick = tick;
            p.planned = *s.energy + (*s.energyTo - *s.energy) * static_cast<double>(tick - from) / static_cast<double>(to - from);
            if (without.ok()) p.measured = energyAt(song, *without.composition, tick);
            return p;
        };
        out.push_back({s.name, "/sections/" + std::to_string(i) + "/energy_to", point(*first), point(*last)});
    }
    return out;
}

bool holdsAll(const std::vector<int>& chord, const std::vector<int>& notes) {
    return std::all_of(notes.begin(), notes.end(), [&](int n) { return std::find(chord.begin(), chord.end(), n) != chord.end(); });
}

HeardChord hearChord(const Composition& song, const ChordEvent& plan) {
    static const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    HeardChord h;
    h.planned = plan.symbol;
    const analysis::SoundingChord sounds = analysis::soundingChord(song, plan.start, plan.start + plan.duration);
    for (int pc : sounds.sounding) h.notes.emplace_back(kNames[pc]);
    if (!sounds.chord) return h;
    h.heard = sounds.chord->symbol;
    h.same = sounds.chord->root == plan.root && (holdsAll(plan.pitchClasses, sounds.chord->pitchClasses) || holdsAll(sounds.chord->pitchClasses, plan.pitchClasses));
    return h;
}

const ChordEvent* chordOver(const Composition& song, Tick t) {
    for (const ChordEvent& c : song.chords)
        if (c.start <= t && t < c.start + c.duration) return &c;
    return nullptr;
}

}  // namespace

std::vector<std::string> NoteChanges::names() const {
    std::vector<std::string> v;
    if (starts) v.emplace_back("starts");
    if (pitches) v.emplace_back("pitches");
    if (lengths) v.emplace_back("lengths");
    if (loudness) v.emplace_back("loudness");
    if (controllers) v.emplace_back("controllers");
    if (tempo) v.emplace_back("tempo");  // MG-2339
    return v;
}

NoteChanges compareNotes(const Composition& a, const Composition& b) {
    NoteChanges out;
    static const Track none;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const Track* other = sameTrack(b, i, a.tracks[i], a.tracks.size());
        compareTracks(a.tracks[i], other ? *other : none, out);
    }
    if (b.tracks.size() != a.tracks.size())
        for (const Track& t : b.tracks)
            if (std::none_of(a.tracks.begin(), a.tracks.end(), [&](const Track& x) { return x.name == t.name; })) compareTracks(none, t, out);
    const auto& ta = a.timeMap.tempos();
    const auto& tb = b.timeMap.tempos();
    out.tempo = ta.size() != tb.size() ||
                !std::equal(ta.begin(), ta.end(), tb.begin(), [](const TempoChange& x, const TempoChange& y) { return x.tick == y.tick && x.microsPerQuarter == y.microsPerQuarter; });
    return out;
}

std::vector<HeardCadence> hearCadences(const Composition& song, const std::vector<CadenceEvidence>& points) {
    std::vector<HeardCadence> out;
    for (const CadenceEvidence& e : points) {
        const ChordEvent* arrival = chordOver(song, e.startTick);
        if (!arrival) continue;
        HeardCadence h;
        h.type = e.type;
        h.harmony = e.harmony;
        h.section = e.section;
        h.bar = e.bar;
        h.arrival = hearChord(song, *arrival);
        if (const ChordEvent* before = e.approach && arrival->start > 0 ? chordOver(song, arrival->start - 1) : nullptr) h.approach = hearChord(song, *before);
        h.realised = h.arrival.same;
        // MG-4137: the goal itself, read from the planned chords as the plan check reads them.
        if (!e.approach) {
            h.goalReason = "no chord before it in its section";
        } else {
            const CadenceReading reading = readCadence(e.approach->text, e.arrival.text, e.planKey);
            if (!reading.checked) h.goalReason = reading.reason;
            else if (reading.type == e.type) h.goal = "met";
            else {
                h.goal = "missed";
                h.goalReason = cadencePairText(e.approach->text, e.arrival.text, reading.type);
            }
        }
        h.confirmed = h.goal == "met" && h.realised && (!h.approach || h.approach->same);
        out.push_back(std::move(h));
    }
    return out;
}

DirectionReport directionEffects(const Document& doc, const CompileOptions& options) {
    DirectionReport r;
    r.seed = options.seed;
    const CompileResult song = compile(doc, options);
    if (!song.ok()) {
        r.diagnostics = song.diagnostics;
        return r;
    }
    r.ok = true;
    for (const Direction& d : directionsOf(doc)) {
        DirectionEffect e;
        e.path = d.path;
        e.kind = d.kind;
        e.text = d.text;
        e.loc = d.loc;
        Document without = doc;
        d.remove(without);
        const CompileResult other = compile(without, options);
        if (!other.ok()) {
            e.state = EffectState::NotMeasured;
            for (const Diagnostic& x : other.diagnostics)
                if (x.severity == Severity::Error && e.reason.empty()) e.reason = "without it the plan does not compile: [" + x.code + "] " + x.message;
        } else {
            e.changes = compareNotes(*song.composition, *other.composition);
            e.asMeant = actsAsMeant(d.kind, e.changes);
            e.state = e.changes.any() ? EffectState::Acts : EffectState::NoEffect;
        }
        if (e.state == EffectState::NoEffect) {
            const Diagnostic* known = knownReason(song.diagnostics, d.path);
            e.reason = d.neutral ? "this value is neutral" : known ? known->message : "without it the notes are the same";
            Diagnostic w;
            w.severity = Severity::Warning;
            w.code = kNoEffectCode;
            w.message = known ? known->message : d.text + " has no effect (" + e.reason + ")";
            w.path = d.path;
            w.location = d.loc;
            w.hint = known ? known->hint : "remove it, or give it a value that changes the notes";
            r.diagnostics.push_back(std::move(w));
        }
        r.directions.push_back(std::move(e));
    }
    r.ramps = rampEnds(doc, options, *song.composition);
    r.cadences = hearCadences(*song.composition, song.cadenceEvidence);
    r.engineSwaps = engineSwaps(song);
    // MG-4137: a wrong goal written with chord names is a warning of the plan check; effects lists it with the cadence.
    for (const Diagnostic& x : song.diagnostics)
        if (x.code == "mgl.harm.cadence_mismatch") r.diagnostics.push_back(x);
    return r;
}

std::string directionText(const DirectionReport& r) {
    std::string out;
    const auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
        return s;
    };
    for (const DirectionEffect& e : r.directions) {
        out += e.text + ": ";
        if (e.state == EffectState::NotMeasured) out += "not measured (" + e.reason + ")";
        else if (e.state == EffectState::NoEffect) out += "no effect (" + e.reason + ")";
        else {
            out += std::to_string(e.changes.notes) + (e.changes.notes == 1 ? " event changes (" : " events change (") + join(e.changes.names()) + ")";
            if (!e.asMeant) out += ", but not what it is meant for";
        }
        out += "\n";
    }
    const auto measured = [](const RampPoint& p) { return p.measured ? twoDigits(*p.measured) : std::string("not measured"); };
    for (const RampEnds& e : r.ramps)
        out += "ramp section " + e.section + ": energy " + measured(e.first) + " at the first note, " + measured(e.last) + " at the last (plan " + twoDigits(e.first.planned) + ", " +
               twoDigits(e.last.planned) + ")\n";
    const auto heard = [&](const HeardChord& h) { return h.heard ? *h.heard : h.notes.empty() ? std::string("nothing") : "no known chord [" + join(h.notes) + "]"; };
    for (const HeardCadence& c : r.cadences) {
        const std::string before = c.approach ? heard(*c.approach) + ", " : "", planned = c.approach ? c.approach->planned + ", " : "";
        out += "cadence bar " + std::to_string(c.bar) + " " + c.type + " (" + c.harmony + "): heard " + before + heard(c.arrival) +
               (c.confirmed ? ": as planned"
                : c.goal != "met" ? ": goal " + std::string(c.goal == "missed" ? "missed" : "not checked") + " (" + c.goalReason + ")"
                                  : ": planned " + planned + c.arrival.planned + (c.realised ? ": only the last chord is as planned" : ": not realised")) +
               "\n";
    }
    if (out.empty()) out = "the plan has no directions\n";
    return out + gen::engineSwapLines(r.engineSwaps);
}

Json directionJson(const DirectionReport& r) {
    const auto strings = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& s : v) a.push(Json(s));
        return a;
    };
    Json root = Json::object();
    root["seed"] = Json(r.seed);
    Json directions = Json::array();
    for (const DirectionEffect& e : r.directions) {
        Json j = Json::object();
        j["path"] = e.path;
        j["kind"] = e.kind;
        j["text"] = e.text;
        j["state"] = std::string(e.state == EffectState::Acts ? "acts" : e.state == EffectState::NoEffect ? "no_effect" : "not_measured");
        j["changed_notes"] = Json(static_cast<std::int64_t>(e.changes.notes));
        j["changed"] = strings(e.changes.names());
        j["as_meant"] = Json(e.asMeant);
        if (!e.reason.empty()) j["reason"] = e.reason;
        directions.push(j);
    }
    root["directions"] = directions;
    const auto point = [](const RampPoint& p) {
        Json j = Json::object();
        j["tick"] = Json(static_cast<std::int64_t>(p.tick));
        j["planned"] = Json(p.planned);
        j["measured"] = p.measured ? Json(*p.measured) : Json();
        return j;
    };
    Json ramps = Json::array();
    for (const RampEnds& e : r.ramps) {
        Json j = Json::object();
        j["section"] = e.section;
        j["path"] = e.path;
        j["first"] = point(e.first);
        j["last"] = point(e.last);
        ramps.push(j);
    }
    root["ramps"] = ramps;
    const auto chord = [&](const HeardChord& h) {
        Json j = Json::object();
        j["planned"] = h.planned;
        j["heard"] = h.heard ? Json(*h.heard) : Json();
        j["notes"] = strings(h.notes);
        j["same"] = Json(h.same);
        return j;
    };
    Json cadences = Json::array();
    for (const HeardCadence& c : r.cadences) {
        Json j = Json::object();
        j["bar"] = Json(static_cast<std::int64_t>(c.bar));
        j["section"] = c.section;
        j["harmony"] = c.harmony;
        j["type"] = c.type;
        j["approach"] = c.approach ? chord(*c.approach) : Json();
        j["arrival"] = chord(c.arrival);
        j["realised"] = Json(c.realised);
        j["confirmed"] = Json(c.confirmed);
        j["goal"] = c.goal;
        j["goal_reason"] = c.goalReason;
        cadences.push(j);
    }
    root["cadences"] = cadences;
    Json diagnostics = Json::array();
    for (const Diagnostic& d : r.diagnostics) {
        Json j = Json::object();
        j["severity"] = severityName(d.severity);
        j["code"] = d.code;
        j["message"] = d.message;
        j["path"] = d.path;
        if (d.location.known()) {
            j["line"] = d.location.line;
            j["column"] = d.location.column;
        }
        diagnostics.push(j);
    }
    root["diagnostics"] = diagnostics;
    gen::addEngineSwaps(root, r.engineSwaps);
    return root;
}

}  // namespace mg::mgl
