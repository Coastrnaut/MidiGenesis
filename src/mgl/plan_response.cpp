// MG-3331: see plan_response.h.
#include "midigenesis/mgl/plan_response.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {
namespace {

using rewrite::PlanParam;

bool perSection(PlanParam p) { return p == PlanParam::Energy || p == PlanParam::Tension; }

Error refuse(const char* what, std::string message) { return Error{std::string("mgl.response.") + what, std::move(message)}; }

std::string replaceAll(std::string text, const std::string& from, const std::string& to) {
    for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
    return text;
}

// The words that `planSet` writes before the value.
std::string itemOf(PlanParam p) {
    switch (p) {
        case PlanParam::Density: return "DENSITY ";
        case PlanParam::Energy: return "ENERGY ";
        case PlanParam::Tension: return "TENSION ";
        case PlanParam::Velocity: return "PARAM velocity = ";
        case PlanParam::Swing: return "PARAM swing = ";
    }
    return {};
}

struct Planned {
    Document doc;
    Arrangement cells;
};
std::optional<Planned> plannedOf(const std::string& text) {
    auto parsed = parseText(text);
    if (!parsed.ok()) return std::nullopt;
    const auto timeline = buildTimeline(*parsed.document);
    if (!timeline.ok()) return std::nullopt;
    auto arrangement = compileArrangement(*parsed.document, *timeline.timeline);
    if (!arrangement.ok()) return std::nullopt;
    return Planned{std::move(*parsed.document), std::move(*arrangement.arrangement)};
}

// The value the plan writes for the part itself, which a section value never replaces. The plan's DENSITY is the share of notes
// kept; the engine parameter `density` is another thing and is never read here.
std::optional<double> written(const ArrangementCell& cell, PlanParam p) {
    if (p == PlanParam::Density) return cell.density;
    const auto it = cell.params.find(rewrite::planParamName(p));
    return it == cell.params.end() ? std::nullopt : std::optional<double>(it->second);
}
std::optional<double> ofSection(const Arrangement& a, const ArrangementCell& cell, PlanParam p) {
    if (p == PlanParam::Energy) return cell.energyStart;
    if (p == PlanParam::Tension) return a.sections[cell.section].tension;
    return std::nullopt;
}

void addCause(std::vector<ResponseCause>& causes, ResponseCause cause, const std::string& section) {
    for (auto& c : causes)
        if (c.cause == cause.cause && c.engine == cause.engine && c.value == cause.value && c.source == cause.source) {
            c.sections.push_back(section);
            return;
        }
    cause.sections = {section};
    causes.push_back(std::move(cause));
}

// The effective values and the causes of one part, from the two plans.
void explain(const ResponseInput& in, const Planned& a, const Planned& b, const EngineParamFn& engineParam, TrackResponse& t) {
    const std::string name = rewrite::planParamName(in.param);
    std::vector<ResponseCause> found;
    for (const auto& ca : a.cells.cells) {
        if (a.cells.tracks[ca.track].name != t.name) continue;
        const std::string& section = a.cells.sections[ca.section].name;
        if (in.section && section != *in.section) continue;
        const ArrangementCell* cb = nullptr;
        for (const auto& c : b.cells.cells)
            if (b.cells.tracks[c.track].name == t.name && c.section == ca.section) cb = &c;
        if (!cb) continue;
        const auto spec = in.param == PlanParam::Density || ca.engine.empty() ? std::nullopt : engineParam(ca.engine, name);
        const auto ownA = written(ca, in.param), ownB = written(*cb, in.param);
        EffectiveValue value{section, ownA ? ownA : ofSection(a.cells, ca, in.param), ownB ? ownB : ofSection(b.cells, *cb, in.param), ""};
        const auto fit = [&](std::optional<double>& v) {
            if (!v || !spec) return;
            const double asked = *v;
            *v = std::clamp(*v, spec->min, spec->max);
            if (*v != asked) value.step = "clamped";
            if ((spec->integer || spec->truncated) && *v != std::floor(*v)) {
                *v = std::floor(*v);
                value.step = "truncated";
            }
        };
        fit(value.a);
        fit(value.b);
        if (ownA && ownA == ownB) {  // it stays while the control moves
            value.step = "override";
            const TrackStmt& stmt = a.doc.tracks[ca.track];
            bool inBlock = false;
            for (const auto& o : stmt.overrides)
                if (o.section == section) inBlock = in.param == PlanParam::Density ? o.density.has_value() : o.params.count(name) > 0;
            addCause(found, {"overridden", ca.engine, {}, value.a, inBlock ? "in_block" : "track"}, section);
        } else if (in.param != PlanParam::Density && !spec) {
            addCause(found, {"inactive", ca.engine, {}, std::nullopt, ""}, section);
        } else if (value.a == value.b) {
            if (value.a) addCause(found, {"rounded", ca.engine, {}, value.a, ""}, section);
            else addCause(found, {"not_set", ca.engine, {}, std::nullopt, ""}, section);
        } else {
            addCause(found, {"unchanged_at_seed", ca.engine, {}, std::nullopt, ""}, section);
        }
        t.effective.push_back(std::move(value));
    }
    // Beside a change only an override is a cause: the others say why nothing changed.
    for (auto& c : found)
        if (t.result == "same" || c.cause == "overridden") t.causes.push_back(std::move(c));
}

using Place = std::pair<Tick, int>;  // start, pitch
std::map<int, std::map<Place, std::vector<const Note*>>> notesByBar(const Track* t, const TimeMap& time) {
    std::map<int, std::map<Place, std::vector<const Note*>>> out;
    if (t)
        for (const auto& n : t->notes) out[time.tickToBar(n.start).bar][{n.start, n.pitch}].push_back(&n);
    return out;
}

void add(NoteChanges& to, const NoteChanges& c) {
    to.added += c.added;
    to.removed += c.removed;
    to.lengthChanged += c.lengthChanged;
    to.velocityChanged += c.velocityChanged;
    to.articulationChanged += c.articulationChanged;
}

BarResponse compareBar(const std::map<Place, std::vector<const Note*>>& a, const std::map<Place, std::vector<const Note*>>& b, double quarters) {
    BarResponse r;
    int paired = 0;
    long long moved = 0;
    const auto pair = [&](const Note& x, const Note& y) {
        ++paired;
        moved += y.velocity - x.velocity;
        r.changes.lengthChanged += x.duration != y.duration;
        r.changes.velocityChanged += x.velocity != y.velocity;
        r.changes.articulationChanged += x.articulation != y.articulation;
    };
    std::set<Place> places;
    for (const auto& [place, unused] : a) places.insert(place);
    for (const auto& [place, unused] : b) places.insert(place);
    const auto at = [](const auto& notes, const Place& place) {
        const auto it = notes.find(place);
        return it == notes.end() ? std::vector<const Note*>{} : it->second;
    };
    for (const auto& place : places) {
        auto x = at(a, place), y = at(b, place);
        for (std::size_t i = 0; i < x.size();) {  // equal notes first, so that a doubled note does not make two changes of one
            const auto same = std::find_if(y.begin(), y.end(), [&](const Note* n) {
                return n->duration == x[i]->duration && n->velocity == x[i]->velocity && n->articulation == x[i]->articulation;
            });
            if (same == y.end()) {
                ++i;
                continue;
            }
            pair(*x[i], **same);
            y.erase(same);
            x.erase(x.begin() + static_cast<std::ptrdiff_t>(i));
        }
        const std::size_t both = std::min(x.size(), y.size());
        for (std::size_t i = 0; i < both; ++i) pair(*x[i], *y[i]);
        r.changes.removed += static_cast<int>(x.size() - both);
        r.changes.added += static_cast<int>(y.size() - both);
    }
    const auto side = [&](const auto& notes, std::optional<double>& velocity, double& perQuarter, int& atLimit) {
        int count = 0;
        long long sum = 0;
        for (const auto& [place, list] : notes)
            for (const Note* n : list) {
                ++count;
                sum += n->velocity;
                atLimit += n->velocity <= 1 || n->velocity >= 127;
            }
        if (count) velocity = static_cast<double>(sum) / count;
        perQuarter = quarters > 0 ? count / quarters : 0.0;
        return count;
    };
    const int notesA = side(a, r.velocityA, r.notesPerQuarterA, r.atLimitA), notesB = side(b, r.velocityB, r.notesPerQuarterB, r.atLimitB);
    if (paired) r.pairedVelocityChange = static_cast<double>(moved) / paired;
    r.noNotes = notesA == 0 && notesB == 0;
    return r;
}

const Track* named(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

void compareTrack(const Composition& a, const Composition& b, const std::optional<std::string>& section, TrackResponse& t) {
    const Track *x = named(a, t.name), *y = named(b, t.name);
    const auto byBarA = notesByBar(x, a.timeMap), byBarB = notesByBar(y, b.timeMap);
    int last = std::max(a.totalBars(), b.totalBars());
    if (!byBarA.empty()) last = std::max(last, byBarA.rbegin()->first + 1);
    if (!byBarB.empty()) last = std::max(last, byBarB.rbegin()->first + 1);
    bool changed = t.present != "both";
    for (int bar = 0; bar < last; ++bar) {
        const auto ia = byBarA.find(bar), ib = byBarB.find(bar);
        static const std::map<Place, std::vector<const Note*>> kNone;
        const double quarters = static_cast<double>(a.timeMap.ticksPerBar(bar)) / a.timeMap.ppq();
        BarResponse r = compareBar(ia == byBarA.end() ? kNone : ia->second, ib == byBarB.end() ? kNone : ib->second, quarters);
        r.bar = bar + 1;
        r.inSection = !section || std::any_of(a.sections.begin(), a.sections.end(), [&](const Section& s) {
            return s.label == *section && bar >= s.startBar && bar < s.startBar + s.bars;
        });
        add(r.inSection ? t.inside : t.outside, r.changes);
        changed = changed || r.changes.any();
        t.bars.push_back(std::move(r));
    }
    t.controllersChanged = x && y && x->controls != y->controls;
    t.result = changed || t.controllersChanged ? "changed" : "same";
    if (t.result == "same") t.bars.clear();
}

Json number(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

Json changesJson(const NoteChanges& c) {
    Json j = Json::object();
    j["added"] = c.added;
    j["removed"] = c.removed;
    j["length_changed"] = c.lengthChanged;
    j["velocity_changed"] = c.velocityChanged;
    j["articulation_changed"] = c.articulationChanged;
    return j;
}

std::string joined(const std::vector<std::string>& words) {
    std::string out;
    for (const auto& w : words) out += (out.empty() ? "" : ", ") + w;
    return out;
}

std::string causeText(const ResponseCause& c, const std::string& control) {
    const std::string where = " (" + joined(c.sections) + ")";
    if (c.cause == "overridden")
        return "the plan writes " + control + " " + rewrite::formatG(*c.value) + (c.source == "in_block" ? " for this section" : " for this part") + ", which holds instead" + where;
    if (c.cause == "inactive") return (c.engine.empty() ? std::string("no engine writes this part") : "its engine " + c.engine + " has no setting called " + control) + where;
    if (c.cause == "not_set") return "the plan does not set " + control + " on this part" + where;
    if (c.cause == "rounded") return "both values become " + rewrite::formatG(*c.value) + " for this engine" + where;
    return "it read the value and plays the same at this seed" + where;
}

std::string textOf(const ResponseReport& r) {
    const std::string control = rewrite::planParamName(r.input.param);
    std::string out = control + " " + rewrite::formatG(r.input.from) + " against " + rewrite::formatG(r.input.to) + " at seed " + std::to_string(r.input.seed) + "\n";
    if (r.refusal) return out + "Not available: with " + control + " " + rewrite::formatG(*r.failedValue) + " the plan gives no song ([" + r.refusal->code + "] " + r.refusal->message + ").\n";
    for (const auto& t : r.tracks) {
        out += t.name + ": " + t.result;
        if (t.result == "changed") {
            NoteChanges all = t.inside;
            add(all, t.outside);
            out += ", " + std::to_string(all.added) + " notes added, " + std::to_string(all.removed) + " removed, " + std::to_string(all.lengthChanged) +
                   " with another length, " + std::to_string(all.velocityChanged) + " with another velocity";
            if (r.input.section && t.outside.any()) out += "; some of it outside " + *r.input.section;
            if (t.controllersChanged) out += "; its controllers differ";
        }
        out += "\n";
        for (const auto& c : t.causes) out += "  " + causeText(c, control) + "\n";
    }
    return out;
}

}  // namespace

std::optional<gen::ParamSpec> registeredEngineParam(const std::string& engine, const std::string& name) {
    const auto& reg = gen::GeneratorRegistry::builtin();
    if (!reg.contains(engine)) return std::nullopt;
    const auto info = reg.info(engine);
    if (!info.ok()) return std::nullopt;
    for (const auto& p : info.value().params)
        if (p.name == name) return p;
    return std::nullopt;
}

Result<ResponseReport> controlResponse(const ResponseInput& in, const LoadFn& load, const EngineParamFn& engineParam) {
    const std::string name = rewrite::planParamName(in.param);
    const double highest = in.param == PlanParam::Velocity ? 2.0 : 1.0;
    for (const double v : {in.from, in.to})
        if (!(v >= 0.0 && v <= highest))
            return refuse("value", name + " " + rewrite::formatG(v) + " is outside 0 to " + rewrite::formatG(highest) + "; nothing was made");
    if (in.from == in.to) return refuse("same_value", "both values are " + rewrite::formatG(in.from) + ", so there is nothing to compare");
    if (in.section) {
        if (!perSection(in.param)) return refuse("section", name + " is not set per section; a section goes with energy or tension");
        const auto sections = rewrite::planSections(in.text);
        if (!sections) return sections.error();
        if (std::none_of(sections.value().begin(), sections.value().end(), [&](const auto& s) { return s.name == *in.section; }))
            return refuse("section", "the plan has no section called " + *in.section);
    }
    rewrite::PlanSetOptions o;
    o.param = in.param;
    o.section = in.section;
    o.probe = in.probe;
    o.value = in.from;
    const std::string textA = rewrite::planSet(in.text, o).text;
    o.value = in.to;
    const std::string textB = rewrite::planSet(in.text, o).text;
    if (textA == textB) return refuse("no_line", "setting " + name + " changes no line of this plan, so there is nothing to compare");

    ResponseReport r;
    r.input = in;
    const auto linesA = rewrite::splitLines(textA), linesB = rewrite::splitLines(textB);
    const std::string item = itemOf(in.param);
    for (std::size_t i = 0; i < std::max(linesA.size(), linesB.size()); ++i) {
        const std::string a = i < linesA.size() ? linesA[i] : "", b = i < linesB.size() ? linesB[i] : "";
        if (a == b) continue;
        r.lines.push_back({static_cast<int>(i) + 1, a, b});
        r.onlyThisControl = r.onlyThisControl && replaceAll(a, item + rewrite::formatG(in.from), item + rewrite::formatG(in.to)) == b;
    }

    const auto songA = load(textA, in.seed);
    const auto songB = songA ? load(textB, in.seed) : songA;
    if (!songA || !songB) {
        r.refusal = songA ? songB.error() : songA.error();
        r.failedValue = songA ? in.to : in.from;
        return r;
    }
    const Composition &a = songA.value().song, &b = songB.value().song;
    r.swaps = songA.value().swaps;
    for (const auto& s : songB.value().swaps)
        if (std::find(r.swaps.begin(), r.swaps.end(), s) == r.swaps.end()) r.swaps.push_back(s);

    std::vector<std::string> names;
    for (const auto* c : {&a, &b})
        for (const auto& t : c->tracks)
            if (std::find(names.begin(), names.end(), t.name) == names.end()) names.push_back(t.name);
    const auto sameSpan = [](const Section& x, const Section& y) { return x.label == y.label && x.startBar == y.startBar && x.bars == y.bars; };
    r.arrangementSame = std::equal(a.sections.begin(), a.sections.end(), b.sections.begin(), b.sections.end(), sameSpan);

    const auto planA = plannedOf(textA), planB = plannedOf(textB);
    for (const auto& n : names) {
        const Track *x = named(a, n), *y = named(b, n);
        const Track& any = x ? *x : *y;
        TrackResponse t;
        t.name = n;
        t.role = roleName(any.role);
        t.engine = any.engine;
        t.present = x && y ? "both" : x ? "only_a" : "only_b";
        if (t.present != "both" && n != "E03_SWING" && n != "E03_DRUMS") r.arrangementSame = false;
        compareTrack(a, b, in.section, t);
        if (planA && planB) explain(in, *planA, *planB, engineParam, t);
        r.tracks.push_back(std::move(t));
    }
    return r;
}

Json toJson(const ResponseReport& r) {
    Json out = Json::object();
    out["schema"] = "mg.plan.response/1";
    out["param"] = rewrite::planParamName(r.input.param);
    out["from"] = r.input.from;
    out["to"] = r.input.to;
    out["seed"] = Json(r.input.seed);
    out["section"] = r.input.section ? Json(*r.input.section) : Json();
    out["status"] = r.refusal ? "unavailable" : "ok";
    out["failed_value"] = number(r.failedValue);
    out["refusal"] = Json();
    if (r.refusal) {
        out["refusal"] = Json::object();
        out["refusal"]["code"] = r.refusal->code;
        out["refusal"]["message"] = r.refusal->message;
    }
    Json lines = Json::array();
    for (const auto& l : r.lines) {
        Json j = Json::object();
        j["line"] = l.line;
        j["a"] = l.a;
        j["b"] = l.b;
        lines.push(std::move(j));
    }
    out["plan_lines_changed"] = std::move(lines);
    out["only_this_control"] = r.onlyThisControl;
    out["arrangement_same"] = r.refusal ? Json() : Json(r.arrangementSame);
    Json tracks = Json::array();
    for (const auto& t : r.tracks) {
        Json j = Json::object();
        j["name"] = t.name;
        j["role"] = t.role;
        j["engine"] = t.engine.empty() ? Json() : Json(t.engine);
        j["result"] = t.result;
        j["present"] = t.present;
        j["controllers_changed"] = t.controllersChanged;
        Json causes = Json::array();
        for (const auto& c : t.causes) {
            Json one = Json::object();
            one["cause"] = c.cause;
            one["engine"] = c.engine.empty() ? Json() : Json(c.engine);
            Json sections = Json::array();
            for (const auto& s : c.sections) sections.push(s);
            one["sections"] = std::move(sections);
            one["value"] = number(c.value);
            one["source"] = c.source.empty() ? Json() : Json(c.source);
            causes.push(std::move(one));
        }
        j["causes"] = std::move(causes);
        Json effective = Json::array();
        for (const auto& e : t.effective) {
            Json one = Json::object();
            one["section"] = e.section;
            one["effective_a"] = number(e.a);
            one["effective_b"] = number(e.b);
            one["step"] = e.step.empty() ? Json() : Json(e.step);
            effective.push(std::move(one));
        }
        j["effective"] = std::move(effective);
        j["inside"] = changesJson(t.inside);
        j["outside"] = changesJson(t.outside);
        Json bars = Json::array();
        for (const auto& b : t.bars) {
            Json one = changesJson(b.changes);
            one["bar"] = b.bar;
            one["in_section"] = b.inSection;
            one["paired_velocity_change"] = number(b.pairedVelocityChange);
            one["velocity_a"] = number(b.velocityA);
            one["velocity_b"] = number(b.velocityB);
            one["notes_per_quarter_a"] = b.notesPerQuarterA;
            one["notes_per_quarter_b"] = b.notesPerQuarterB;
            one["at_limit_a"] = b.atLimitA;
            one["at_limit_b"] = b.atLimitB;
            one["no_notes"] = b.noNotes;
            bars.push(std::move(one));
        }
        j["bars"] = std::move(bars);
        tracks.push(std::move(j));
    }
    out["tracks"] = std::move(tracks);
    gen::addEngineSwaps(out, r.swaps);
    out["text"] = textOf(r);
    return out;
}

}  // namespace mg::mgl
