// MGL arrangement language (MG-154). Contract: specs/154-mg-154-arrangement-language/contracts/arrangement-language.md.
#include "midigenesis/mgl/arrangement.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <sstream>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

std::string fmt(double v) {
    std::ostringstream os;
    os << v;
    return os.str();
}
std::string tpath(std::size_t i) { return "/tracks/" + std::to_string(i); }
bool inUnit(double v) { return std::isfinite(v) && v >= 0.0 && v <= 1.0; }
bool isDrumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

std::optional<theory::InstrumentProfile> explicitInstrument(const TrackStmt& t) {
    if (!t.instrument) return std::nullopt;
    auto p = theory::findInstrument(*t.instrument);
    if (!p.ok()) return std::nullopt;
    return p.value();
}

TrackRole resolveRole(const TrackStmt& t) {
    if (t.role) {
        auto r = roleFromName(*t.role);
        if (r.ok()) return r.value();
    }
    if (auto inst = explicitInstrument(t)) return inst->role;
    return TrackRole::Other;
}

theory::InstrumentProfile resolveInstrument(const TrackStmt& t) {
    if (auto inst = explicitInstrument(t)) return *inst;
    return theory::defaultInstrumentFor(resolveRole(t));
}

int resolveProgram(const TrackStmt& t) {
    if (t.program) return *t.program;
    if (isDrumRole(resolveRole(t))) return 0;
    return resolveInstrument(t).program;
}

std::vector<std::string> instrumentNames() {
    std::vector<std::string> out;
    for (const auto& i : theory::instruments()) out.push_back(i.name);
    return out;
}

// MG-3002: the hint for an instrument far from every name lists the names the check accepts, in catalog order.
std::string instrumentsHint() {
    std::string out = "instruments: ";
    const auto names = instrumentNames();
    for (std::size_t k = 0; k < names.size(); ++k) out += (k ? ", " : "") + names[k];
    return out;
}

constexpr std::size_t kMaxAnchors = 64;

// MG-3812: the anchors of one IN block in ticks; every mistake is named at its anchor. `section` is null when the plan
// has no such section (reported elsewhere), `tl` when its times are wrong (reported by the timeline).
std::vector<CellAnchor> resolveAnchors(const Document& doc, const TrackStmt& t, const SectionOverride& o, const std::string& op,
                                       const SectionStmt* section, int startBar, const MusicalTimeline* tl, DiagnosticSink& sink) {
    std::vector<CellAnchor> out;
    if (o.anchors.empty()) return out;
    const auto refuse = [&](const char* code, std::size_t n, const std::string& why, const std::string& hint) {
        const std::string ap = op + "/anchors/" + std::to_string(n);
        sink.error(code, "anchor " + std::to_string(n + 1) + " of track '" + t.name + "' in section '" + o.section + "' " + why, ap, tokenSpan(doc, ap, t.loc), hint);
    };
    const char* other = o.engine ? "ENGINE" : o.theme ? "THEME" : !o.params.empty() ? "PARAM" : o.density ? "DENSITY" : o.variation ? "VARIATION" : o.mute ? "MUTE" : nullptr;
    if (other)
        refuse("mgl.sem.contradiction", 0, std::string("stands beside ") + other + " in the same IN block", std::string("remove ") + other + " or the anchors");
    if (isDrumRole(resolveRole(t))) refuse("mgl.sem.contradiction", 0, "is on a drum track; anchors shape a melody", "use a PATCH for exact drum hits");
    if (section && section->ending == "hit")
        refuse("mgl.sem.contradiction", 0, "meets ENDING HIT, which cuts the notes of the last bar", "remove ENDING HIT or the anchors");
    if (o.anchors.size() > kMaxAnchors)
        refuse("mgl.sem.range", kMaxAnchors, "is one too many", "allowed: 1.." + std::to_string(kMaxAnchors) + " anchors in a section; write longer parts as a THEME");
    const auto [low, high] = trackRange(t);
    std::vector<std::pair<std::size_t, CellAnchor>> placed;
    for (std::size_t n = 0; n < std::min(o.anchors.size(), kMaxAnchors); ++n) {
        const AnchorStmt& s = o.anchors[n];
        CellAnchor c;
        if (const auto pitch = pitchToMidi(s.pitch); pitch.ok()) c.pitch = pitch.value();
        else { refuse("mgl.sem.range", n, "has the unknown pitch " + s.pitch, "write a pitch such as G4"); continue; }
        if (c.pitch < low || c.pitch > high)
            refuse("mgl.sem.range", n, "(" + s.pitch + ") is outside the range of the track, " + theory::midiPitchName(low) + " to " + theory::midiPitchName(high),
                   "move the anchor by an octave, or widen REGISTER");
        c.velocity = s.velocity.value_or(96);
        if (c.velocity < 1 || c.velocity > 127) refuse("mgl.sem.range", n, "has the velocity " + std::to_string(c.velocity), "allowed: 1..127");
        if (!section || !tl) continue;
        const std::string bars = "allowed: bar 1.." + std::to_string(section->bars) + ", counted from the start of section " + o.section;
        if (s.at.bar < 1 || s.at.bar > section->bars) {
            refuse("mgl.sem.range", n, "starts outside the section, at bar " + std::to_string(s.at.bar), bars);
            continue;
        }
        const auto start = tl->positionToTick({startBar + s.at.bar - 1, s.at.beat});
        const auto length = tl->durationToTicks(s.length);
        const auto end = tl->barStart(startBar + section->bars);
        if (!start.ok()) { refuse(start.error().code.c_str(), n, "has no place in its bar: " + start.error().message, "beats are 1-based; raise PPQ for finer beats"); continue; }
        if (!length.ok()) { refuse(length.error().code.c_str(), n, "has a length that does not fit: " + length.error().message, "raise PPQ or choose another length"); continue; }
        if (!end.ok()) continue;
        c.start = start.value();
        c.duration = length.value();
        if (c.duration < 1 || c.start + c.duration > end.value()) {
            refuse("mgl.sem.range", n, "ends outside the section", "shorten it or start it earlier; " + bars);
            continue;
        }
        const auto hit = std::find_if(placed.begin(), placed.end(), [&](const auto& p) {
            return c.start < p.second.start + p.second.duration && p.second.start < c.start + c.duration;
        });
        if (hit != placed.end())
            refuse("mgl.sem.contradiction", n, "overlaps anchor " + std::to_string(hit->first + 1), "a melody plays one note at a time; shorten or move one of them");
        placed.emplace_back(n, c);
        out.push_back(c);
    }
    return out;
}

}  // namespace

std::pair<int, int> trackRange(const TrackStmt& t) {
    if (t.registerLow && t.registerHigh) {
        const auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh);
        if (lo.ok() && hi.ok()) return {lo.value(), hi.value()};
    }
    const theory::InstrumentProfile p = resolveInstrument(t);
    return {p.low, p.high};
}

ChannelAssignment assignChannels(const Document& doc) {
    ChannelAssignment out;
    DiagnosticSink sink(200);
    out.channels.assign(doc.tracks.size(), 0);
    std::set<int> used;
    bool exhausted = false;
    std::optional<std::size_t> firstRepeated;  // MG-3546: first track that got a channel another track has
    std::size_t firstWithout = 0;               // MG-2695: first melodic track left without a channel
    std::vector<std::string> withoutChannel;    // ... and the names of all of them, in track order
    int repeated = 0;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const auto& c = doc.tracks[i].channel;
        if (c && *c >= 1 && *c <= 16) { out.channels[i] = *c; used.insert(*c); }
    }
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        if (out.channels[i] != 0) continue;
        if (doc.tracks[i].channel) continue;  // invalid explicit channel: reported by the semantic range rule
        if (isDrumRole(resolveRole(doc.tracks[i]))) { out.channels[i] = 10; continue; }
        int pick = 0;
        for (int ch = 1; ch <= 16 && pick == 0; ++ch)
            if (ch != 10 && !used.count(ch)) pick = ch;
        if (pick == 0 && doc.repeatChannels) {
            pick = repeated % 15 + 1;  // 1 to 15 in turn ...
            if (pick >= 10) ++pick;    // ... without the drum channel 10
            ++repeated;
            if (!firstRepeated) firstRepeated = i;
        }
        if (pick == 0) {  // one diagnostic, at the first track without a channel, after the loop (MG-2695: it names them all)
            if (!exhausted) firstWithout = i;
            withoutChannel.push_back(doc.tracks[i].name);
            exhausted = true;
            continue;
        }
        out.channels[i] = pick;
        used.insert(pick);
    }
    if (exhausted) {
        std::string names;
        const std::size_t shown = std::min<std::size_t>(withoutChannel.size(), 8);
        for (std::size_t k = 0; k < shown; ++k) names += (k ? ", '" : "'") + withoutChannel[k] + "'";
        if (withoutChannel.size() > shown) names += " and " + std::to_string(withoutChannel.size() - shown) + " more";
        sink.error("mgl.arr.too_many_tracks",
                   std::string("no free MIDI channel for track") + (withoutChannel.size() > 1 ? "s " : " ") + names + " (melodic tracks without CHANNEL)",
                   tpath(firstWithout), doc.tracks[firstWithout].loc, "at most 15 melodic channels exist (channel 10 is percussion); share a channel explicitly with CHANNEL n, or, for a file that a DAW plays, "
                   "write CHANNELS REPEAT above the tracks");
    }
    if (firstRepeated) {
        const TrackStmt& t = doc.tracks[*firstRepeated];
        sink.warning("mgl.arr.channel_conflict",
                     std::to_string(repeated) + " melodic track(s), first '" + t.name + "', share a MIDI channel with another track (CHANNELS REPEAT)",
                     tpath(*firstRepeated), tokenSpan(doc, tpath(*firstRepeated), t.loc),
                     "the file is for a DAW, where each track has its own instrument; a single synthesizer would mix their sounds");
    }
    std::map<int, std::size_t> firstOnChannel;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const int ch = out.channels[i];
        if (ch == 0 || ch == 10) continue;
        if (firstRepeated && !doc.tracks[i].channel) continue;  // the one warning above covers the channels given here
        auto [it, inserted] = firstOnChannel.emplace(ch, i);
        if (!inserted && resolveProgram(doc.tracks[it->second]) != resolveProgram(doc.tracks[i]))
            sink.warning("mgl.arr.channel_conflict",
                         "tracks '" + doc.tracks[it->second].name + "' and '" + doc.tracks[i].name + "' share MIDI channel " + std::to_string(ch) +
                             " with different programs",
                         tpath(i) + "/channel", tokenSpan(doc, tpath(i), doc.tracks[i].loc),  // MG-881: the later track (its name)
                         "the later program change wins on a shared channel; use separate channels");
    }
    out.diagnostics = sink.take();
    return out;
}

const theory::LowTuning* planTuning(const Document& doc) {
    const theory::LowTuning* lowest = nullptr;
    for (const auto& t : doc.tracks) {
        const theory::LowTuning* named = t.instrument ? theory::tuningOfInstrument(*t.instrument) : nullptr;
        if (named && (!lowest || named->bass.low < lowest->bass.low)) lowest = named;
    }
    return lowest;
}

std::vector<Diagnostic> checkArrangement(const Document& doc, const gen::GeneratorRegistry& reg) {
    DiagnosticSink sink(500);
    std::map<std::string, std::size_t> sections;
    std::vector<std::string> sectionNames;
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        sections.emplace(s.name, i);
        sectionNames.push_back(s.name);
        const std::string p = "/sections/" + std::to_string(i);
        if (s.energyTo && !s.energy)
            sink.error("mgl.arr.energy_to_without_energy", "section '" + s.name + "' has an energy ramp end but no start energy", p + "/energy_to", s.loc,
                       "write ENERGY <start> TO <end>");
        if (s.energyTo && !inUnit(*s.energyTo))
            sink.error("mgl.sem.range", "energy " + fmt(*s.energyTo) + " is out of range", p + "/energy_to", s.loc, "allowed: 0..1");
    }
    std::vector<std::string> engineIds;
    for (const auto& s : reg.list(true)) engineIds.push_back(s.id);
    auto engineInfo = [&](const std::string& id) -> std::optional<gen::StrategyInfo> {
        if (!reg.contains(id)) return std::nullopt;
        auto r = reg.info(id);
        if (!r.ok()) return std::nullopt;
        return r.value();
    };
    auto hasParam = [](const gen::StrategyInfo& info, const std::string& name) -> const gen::ParamSpec* {
        auto it = std::find_if(info.params.begin(), info.params.end(), [&](const gen::ParamSpec& s) { return s.name == name; });
        return it == info.params.end() ? nullptr : &*it;
    };

    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = tpath(i);
        if (t.instrument) {
            auto inst = theory::findInstrument(*t.instrument);
            if (!inst.ok()) {
                auto near = nearestName(*t.instrument, instrumentNames());
                sink.error("mgl.arr.unknown_instrument", "unknown instrument '" + *t.instrument + "'", p + "/instrument", t.loc,
                           near ? "did you mean " + *near + "?" : instrumentsHint());  // MG-3002: every accepted name when none is near
            } else if (t.role) {
                auto role = roleFromName(*t.role);
                if (role.ok() && role.value() != inst.value().role)
                    sink.warning("mgl.arr.instrument_role", "instrument '" + *t.instrument + "' is a " + roleName(inst.value().role) + " instrument but the track role is " +
                                                                *t.role, p + "/instrument", t.loc, "the plan still compiles; pick an instrument for this role for idiomatic results");
            }
        }
        if (const TrackRole role = resolveRole(t); !t.drumMap.empty() && role != TrackRole::Drums && role != TrackRole::Percussion)  // MG-1404
            sink.error("mgl.sem.contradiction", "track '" + t.name + "' has a DRUM_MAP but its role is " + roleName(role), p + "/drum_map", t.loc,
                       "write ROLE DRUMS or ROLE PERCUSSION, or remove DRUM_MAP");
        if (t.density && !inUnit(*t.density))
            sink.error("mgl.sem.range", "density " + fmt(*t.density) + " is out of range", p + "/density", t.loc, "allowed: 0..1 (arrangement density)");
        std::set<std::string> seen;
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            const std::string op = p + "/overrides/" + std::to_string(k);
            if (!sections.count(o.section)) {
                auto near = nearestName(o.section, sectionNames);
                sink.error("mgl.sem.unknown_reference", "unknown section '" + o.section + "'", op + "/section", t.loc,
                           near ? "did you mean " + *near + "?" : "declare SECTION " + o.section + " <bars> BARS");
            } else if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), o.section) == t.sections.end()) {
                sink.error("mgl.arr.inactive_section", "track '" + t.name + "' does not play in section '" + o.section + "'", op + "/section", t.loc,
                           "add the section to SECTIONS or remove the override");
            }
            if (!seen.insert(o.section).second)
                sink.error("mgl.arr.duplicate_override", "section '" + o.section + "' is overridden twice", op, t.loc, "merge the IN " + o.section + " blocks");
            if (o.density && !inUnit(*o.density))
                sink.error("mgl.sem.range", "density " + fmt(*o.density) + " is out of range", op + "/density", t.loc, "allowed: 0..1");
            if (o.variation && !inUnit(*o.variation))
                sink.error("mgl.sem.range", "variation " + fmt(*o.variation) + " is out of range", op + "/variation", t.loc, "allowed: 0..1");
            std::set<int> controllers;  // MG-1465
            for (std::size_t c = 0; c < o.controllers.size(); ++c) {
                const ControllerCurve& curve = o.controllers[c];
                const std::string cp = op + "/controllers/" + std::to_string(c);
                const auto inRange = [&](const char* field, const char* what, int value, int high) {
                    if (value < 0 || value > high)
                        sink.error("mgl.sem.range", std::string(what) + " " + std::to_string(value) + " is out of range", cp + "/" + field, t.loc,
                                   "allowed: 0.." + std::to_string(high) + (high == 119 ? " (120 to 127 are commands, such as all notes off)" : ""));
                };
                inRange("controller", "controller", curve.controller, 119);
                inRange("from", "controller value", curve.from, 127);
                if (curve.to) inRange("to", "controller value", *curve.to, 127);
                if (!controllers.insert(curve.controller).second)
                    sink.error("mgl.arr.duplicate_override", "controller " + std::to_string(curve.controller) + " is set twice in section '" + o.section + "'", cp, t.loc,
                               "keep one CC " + std::to_string(curve.controller) + " in IN " + o.section);
            }
            if (!o.anchors.empty()) {  // MG-3812
                const auto at = sections.find(o.section);
                int startBar = 1;
                for (std::size_t s = 0; at != sections.end() && s < at->second; ++s) startBar += doc.sections[s].bars;
                const TimelineResult timeline = buildTimeline(doc);
                resolveAnchors(doc, t, o, op, at == sections.end() ? nullptr : &doc.sections[at->second], startBar, timeline.ok() ? &*timeline.timeline : nullptr, sink);
            }
            std::optional<gen::StrategyInfo> info;
            bool engineOk = true;
            if (o.engine) {
                info = engineInfo(*o.engine);
                if (!info) {
                    engineOk = false;
                    auto near = nearestName(*o.engine, engineIds);
                    sink.error("mgl.sem.unknown_engine", "engine '" + *o.engine + "' is not a registered strategy", op + "/engine", t.loc,
                               near ? "did you mean " + *near + "?" : "list registered strategies with `midigenesis catalog`");
                } else {
                    // Track-level parameters must also suit the section's engine.
                    for (const auto& [name, value] : t.params) {
                        if (o.params.count(name) || name == kDensityModeParam || name == kEnergyEntryParam) continue;  // MG-621: density_mode suits every engine
                        if (!hasParam(*info, name))
                            sink.error("mgl.sem.unknown_param", "track parameter '" + name + "' is not a parameter of engine '" + *o.engine + "'", op + "/engine", t.loc,
                                       "override the parameter in the IN block or choose an engine that has it");
                    }
                }
            } else if (t.engine) {
                info = engineInfo(*t.engine);  // unknown track engines are reported by the track rule
            }
            if (!o.params.empty() && !o.engine && !t.engine) {
                sink.error("mgl.sem.params_without_engine", "PARAM given in IN " + o.section + " without an engine", op + "/params", t.loc,
                           "add ENGINE <id> to the track or the IN block");
            } else if (info && engineOk) {
                for (const auto& [name, value] : o.params) {
                    const gen::ParamSpec densityMode{kDensityModeParam, 0.0, 1.0, 0.0, "DENSITY mode", true};
                    const gen::ParamSpec* spec = name == kDensityModeParam ? &densityMode : hasParam(*info, name);
                    if (!spec) {
                        sink.error("mgl.sem.unknown_param", "engine '" + info->id + "' has no parameter '" + name + "'", op + "/params/" + name,
                                   nameSpan(doc, op + "/params/" + name, t.loc),  // MG-881: the parameter name
                                   "check the engine's parameter list");
                    } else if (!std::isfinite(value) || value < spec->min || value > spec->max) {
                        sink.error("mgl.sem.param_range", "parameter '" + name + "' = " + fmt(value) + " is outside " + fmt(spec->min) + ".." + fmt(spec->max),
                                   op + "/params/" + name, nameSpan(doc, op + "/params/" + name, t.loc), "default is " + fmt(spec->def));  // MG-881
                    } else if (spec->integer && value != std::floor(value)) {  // MG-621
                        sink.error("mgl.sem.param_integer", "parameter '" + name + "' = " + fmt(value) + " must be a whole number", op + "/params/" + name, t.loc,
                                   "use " + fmt(std::max(spec->min, std::floor(value))) + " or " + fmt(std::min(spec->max, std::ceil(value))));
                    } else if (spec->truncated && value != std::floor(value)) {  // mismatch item 15: rounded down, never silently
                        sink.warning("mgl.sem.param_truncated", "parameter '" + name + "' = " + fmt(value) + " is played as " + fmt(std::floor(value)) +
                                     " (the engine rounds it down to a whole number)", op + "/params/" + name, t.loc,
                                     "write " + fmt(std::max(spec->min, std::floor(value))) + " or " + fmt(std::min(spec->max, std::ceil(value))));
                    }
                }
            }
        }
    }
    // Channel exhaustion is a warning here so that plans valid before MG-154 (e.g. many tracks without channels) stay
    // valid; compileArrangement refuses them with the same code as an error.
    for (auto& d : assignChannels(doc).diagnostics) {
        d.severity = Severity::Warning;
        sink.report(std::move(d));
    }
    return sink.take();
}

// MG-1972: a REGISTER the track's engine refuses is named by the plan check, with the narrowest span it accepts and an
// engine of the role that plays the written band. Pitched tracks with REGISTER only; the plan still compiles (the
// compiler's engine fallback or the engine's own refusal decides what plays). One probe per (engine, role, band).
std::vector<Diagnostic> checkRegisterFit(const Document& doc, const gen::GeneratorRegistry& reg) {
    DiagnosticSink sink(200);
    ProbeCache probes;
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const TrackRole role = resolveRole(t);
        if (isDrumRole(role) || !t.registerLow || !t.registerHigh) continue;
        const auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh);
        if (!lo.ok() || !hi.ok() || lo.value() > hi.value()) continue;  // a bad REGISTER has its own error
        std::vector<std::string> engines;
        if (t.engine) engines.push_back(*t.engine);
        for (const auto& o : t.overrides)
            if (o.engine && std::find(engines.begin(), engines.end(), *o.engine) == engines.end()) engines.push_back(*o.engine);
        for (const auto& e : engines) {
            if (!reg.contains(e)) continue;  // unknown engines are their own error
            const RegisterFit fit = registerFit(e, role, lo.value(), hi.value(), reg, probes);
            if (!fit.known || fit.feasible) continue;
            Diagnostic d{Severity::Warning, kRegisterEngineFitCode, registerFitMessage(t.name, fit), tpath(i) + "/register", t.loc,
                         "widen REGISTER or choose another ENGINE; the plan still compiles"};
            d.place = WarningPlace{};  // MG-4024: only where the track plays this engine
            d.place->engine = e;
            sink.report(std::move(d));
        }
    }
    return sink.take();
}

std::optional<double> Arrangement::energyAtBar(int bar) const {
    if (bar < 1 || static_cast<std::size_t>(bar) > barEnergy.size()) return std::nullopt;
    return barEnergy[static_cast<std::size_t>(bar - 1)];
}

const ArrangementCell* Arrangement::cell(const std::string& track, const std::string& section) const {
    for (const auto& c : cells)
        if (tracks[c.track].name == track && sections[c.section].name == section) return &c;
    return nullptr;
}

ArrangementResult compileArrangement(const Document& doc, const MusicalTimeline& tl) {
    ArrangementResult out;
    DiagnosticSink sink(200);
    ChannelAssignment ch = assignChannels(doc);
    for (auto& d : ch.diagnostics) sink.report(std::move(d));
    for (std::size_t i = 0; i < doc.tracks.size(); ++i)
        if (doc.tracks[i].instrument && !theory::findInstrument(*doc.tracks[i].instrument).ok())
            sink.error("mgl.arr.unknown_instrument", "unknown instrument '" + *doc.tracks[i].instrument + "'", tpath(i) + "/instrument", doc.tracks[i].loc,
                       "validate the plan first (validateSemantics)");
    if (sink.hasErrors()) {
        out.diagnostics = sink.take();
        return out;
    }
    Arrangement a;
    const TimeMap tm = tl.timeMap();
    int bar = 1;
    for (const auto& s : doc.sections) {
        ArrangementSection row;
        row.name = s.name;
        row.type = s.type.value_or("");
        row.startBar = bar;
        row.bars = s.bars;
        auto start = tl.barStart(bar);
        auto end = tl.barStart(bar + s.bars);
        if (!start.ok() || !end.ok()) {
            sink.error("mgl.time.bar_range", "section '" + s.name + "' lies outside the timeline", "/sections", s.loc, "shorten the plan");
            out.diagnostics = sink.take();
            return out;
        }
        row.startTick = start.value();
        row.endTick = end.value();
        row.startSeconds = tm.tickToSeconds(row.startTick);
        row.endSeconds = tm.tickToSeconds(row.endTick);
        row.energyStart = s.energy;
        row.energyEnd = s.energyTo ? s.energyTo : s.energy;
        row.tension = s.tension;
        row.harmony = s.harmony;
        for (int k = 0; k < s.bars; ++k) {
            std::optional<double> e;
            if (s.energy) {
                const double a0 = *s.energy, b0 = row.energyEnd.value_or(a0);
                e = (k == 0 || s.bars == 1) ? a0 : (k == s.bars - 1) ? b0 : a0 + (b0 - a0) * static_cast<double>(k) / static_cast<double>(s.bars - 1);
            }
            a.barEnergy.push_back(e);
        }
        a.sections.push_back(std::move(row));
        bar += s.bars;
    }
    a.endTick = a.sections.empty() ? 0 : a.sections.back().endTick;
    a.endSeconds = tm.tickToSeconds(a.endTick);
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        ArrangementTrack row;
        row.name = t.name;
        row.role = resolveRole(t);
        row.instrument = resolveInstrument(t).name;
        row.channel = ch.channels[i];
        row.program = resolveProgram(t);
        row.engine = t.engine.value_or("");
        row.density = t.density;
        a.tracks.push_back(std::move(row));
        for (std::size_t j = 0; j < doc.sections.size(); ++j) {
            const std::string& sec = doc.sections[j].name;
            if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), sec) == t.sections.end()) continue;
            const SectionOverride* o = nullptr;
            for (const auto& ov : t.overrides)
                if (ov.section == sec) { o = &ov; break; }
            ArrangementCell cell;
            cell.track = i;
            cell.section = j;
            // MG-617: an override THEME replaces the track's engine in that section; an override ENGINE still wins.
            cell.engine = (o && o->engine) ? *o->engine : (o && o->theme) ? std::string() : t.engine.value_or("");
            cell.theme = (o && o->theme) ? *o->theme : t.theme.value_or("");
            if (o && o->theme) cell.themeTransforms = o->themeTransforms;  // MG-2370
            if (o && !o->anchors.empty()) {  // MG-3812: like an override THEME, the anchored melody replaces the track's material
                cell.engine.clear();
                cell.theme.clear();
                const std::string op = tpath(i) + "/overrides/" + std::to_string(o - t.overrides.data());
                cell.anchors = resolveAnchors(doc, t, *o, op, &doc.sections[j], a.sections[j].startBar, &tl, sink);
            }
            cell.density = (o && o->density) ? o->density : t.density;
            cell.params = t.params;
            if (o) for (const auto& [k, v] : o->params) cell.params[k] = v;
            cell.variation = (o && o->variation) ? o->variation : t.variation;
            cell.muted = o && o->mute;
            cell.energyStart = a.sections[j].energyStart;
            cell.energyEnd = a.sections[j].energyEnd;
            a.cells.push_back(std::move(cell));
        }
    }
    if (sink.hasErrors()) {  // MG-3812: a wrong anchor
        out.diagnostics = sink.take();
        return out;
    }
    out.arrangement = std::move(a);
    out.diagnostics = sink.take();
    return out;
}

Composition arrangementSkeleton(const Arrangement& a, const Document& doc, const MusicalTimeline& tl) {
    Composition c;
    if (doc.title) c.title = *doc.title;
    c.timeMap = tl.timeMap();
    if (doc.key) {
        auto pc = theory::pitchClassFromName(doc.key->tonic);
        if (pc.ok()) c.key.tonic = pc.value();
        c.key.scale = doc.key->mode;
    }
    if (doc.scale) c.key.scale = *doc.scale;  // MG-1404: for the engines; the finished song has the mode of KEY
    for (const auto& s : a.sections) {
        Section sec;
        sec.label = s.name;
        sec.type = s.type.empty() ? "custom" : s.type;
        sec.startBar = tl.scoreBar(s.startBar);
        sec.bars = s.bars;
        sec.energy = s.energyStart.value_or(0.5);
        sec.tension = s.tension.value_or(0.5);
        c.sections.push_back(sec);
    }
    for (const auto& t : a.tracks) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t.name;
        tr.role = t.role;
        tr.channel = t.channel - 1;
        tr.program = t.program;
        tr.engine = t.engine;
        c.tracks.push_back(std::move(tr));
    }
    return c;
}

}  // namespace mg::mgl
