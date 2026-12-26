// MG-4024: see warning_place.h.
#include "midigenesis/mgl/warning_place.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <set>
#include <utility>

#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/theme_tiles.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

namespace {

constexpr const char* kWholeSong = "whole_song";
constexpr const char* kNotPlayed = "not_played";
constexpr const char* kPlanHasErrors = "plan_has_errors";
constexpr const char* kListCut = "list_cut";
constexpr const char* kJsonPlan = "json_plan";

bool isClosingLine(const std::string& code) { return code == "mgl.too_many_diagnostics" || code == "lint.too_many_findings"; }

bool startsLikeJson(std::string_view text) {
    std::size_t i = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) ++i;
    return i < text.size() && text[i] == '{';
}

// "/tracks/0/overrides/1" -> tracks, 0, overrides, 1
std::vector<std::string> pointerParts(const std::string& path) {
    std::vector<std::string> out;
    for (std::size_t at = 0; at < path.size() && path[at] == '/';) {
        const std::size_t next = std::min(path.find('/', at + 1), path.size());
        out.push_back(path.substr(at + 1, next - at - 1));
        at = next;
    }
    return out;
}

// The list index at parts[k], when it is one and below `size`.
std::optional<std::size_t> indexAt(const std::vector<std::string>& parts, std::size_t k, std::size_t size) {
    if (k >= parts.size() || parts[k].empty() || parts[k].size() > 6) return std::nullopt;
    std::size_t v = 0;
    for (const char c : parts[k]) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        v = v * 10 + static_cast<std::size_t>(c - '0');
    }
    return v < size ? std::optional<std::size_t>(v) : std::nullopt;
}

int expandedBars(const HarmonyBar& bar) {
    if (!bar.isGroup()) return 1;
    int n = 0;
    for (const auto& b : bar.group) n += expandedBars(b);
    return n * std::max(bar.repeat, 1);
}

// The first bar (from 1) of the played harmony that /harmonies/i/bars/k[/group/j...] stands for.
int harmonyBarAt(const HarmonyStmt& h, const std::vector<std::string>& parts) {
    int bar = 1;
    const std::vector<HarmonyBar>* bars = &h.bars;
    for (std::size_t at = 3; at < parts.size(); at += 2) {
        const auto k = indexAt(parts, at, bars->size());
        if (!k) break;
        for (std::size_t i = 0; i < *k; ++i) bar += expandedBars((*bars)[i]);
        const HarmonyBar& here = (*bars)[*k];
        if (!here.isGroup()) break;
        bars = &here.group;
    }
    return bar;
}

// A message on these fields is about the track as a whole.
bool isTrackField(const std::string& field) {
    static const std::set<std::string> kFields = {"name", "role", "instrument", "channel", "program", "register", "drum_map", "max_leap"};
    return kFields.count(field) != 0;
}

}  // namespace

struct PlanPlaces::Layout {
    const Document* doc = nullptr;
    std::optional<MusicalTimeline> timeline;
    std::optional<Arrangement> arrangement;
    MotifResolution motifs;
    bool ready() const { return timeline && arrangement; }

    explicit Layout(const Document* d) : doc(d) {
        if (!doc || !validateSemantics(*doc).ok()) return;
        auto t = buildTimeline(*doc);
        if (!t.ok()) return;
        auto a = compileArrangement(*doc, *t.timeline);
        if (!a.ok()) return;
        MotifOptions options;
        options.reportThemeGraph = false;
        motifs = resolveMotifs(*doc, options);
        timeline = std::move(t.timeline);
        arrangement = std::move(a.arrangement);
    }

    void addBar(std::set<Tick>& ticks, int bar) const {
        if (const auto t = timeline->barStart(bar); t.ok()) ticks.insert(t.value());
    }

    void addPosition(std::set<Tick>& ticks, const std::optional<BeatPosition>& at) const {
        if (!at) return;
        if (const auto t = timeline->positionToTick(*at); t.ok()) ticks.insert(t.value());
    }

    // The sections in which a track plays: only `section` or `engine` when they are given.
    std::set<Tick> trackTicks(std::size_t track, const std::string& section, const std::string& engine) const {
        std::set<Tick> ticks;
        for (const auto& c : arrangement->cells) {
            const auto& sec = arrangement->sections[c.section];
            if (c.track != track || (!section.empty() && sec.name != section) || (!engine.empty() && c.engine != engine)) continue;
            if (c.muted && section.empty()) continue;  // an IN block with MUTE is still a place of the song
            ticks.insert(sec.startTick);
        }
        return ticks;
    }

    // Where a theme or phrase begins: played by a track, inside a played phrase, or as the source of a played theme.
    std::set<Tick> themeTicks(const std::string& name) const {
        std::set<std::string> names = {name};
        for (bool grew = true; grew;) {
            grew = false;
            for (const auto& t : doc->themes)
                if (t.from && names.count(*t.from) && names.insert(t.name).second) grew = true;
        }
        std::set<Tick> ticks;
        for (const auto& c : arrangement->cells) {
            if (c.muted || !c.engine.empty() || c.theme.empty() || !c.anchors.empty()) continue;
            const auto& sec = arrangement->sections[c.section];
            if (names.count(c.theme)) {
                ticks.insert(sec.startTick);
                continue;
            }
            const auto phrase = motifs.phrases.find(c.theme);
            if (phrase == motifs.phrases.end()) continue;
            for (const auto& r : phrase->second.recurrences) {
                if (!names.count(r.ref)) continue;
                // The transforms of an IN block may move what is inside the phrase; then the phrase's own start is given.
                const Rational offset = c.themeTransforms.empty() ? r.offset * Rational(static_cast<std::int64_t>(timeline->ppq()) * 4, 1) : Rational(0, 1);
                const Tick at = sec.startTick + offset.num / offset.den;
                if (at < sec.endTick) ticks.insert(at);
            }
        }
        return ticks;
    }

    // Item `item` of a phrase, in each section that plays the phrase itself.
    std::set<Tick> phraseItemTicks(const std::string& name, std::size_t item) const {
        std::set<Tick> ticks;
        const auto phrase = motifs.phrases.find(name);
        if (phrase == motifs.phrases.end()) return ticks;
        for (const auto& c : arrangement->cells) {
            if (c.muted || !c.engine.empty() || c.theme != name || !c.themeTransforms.empty()) continue;
            const auto& sec = arrangement->sections[c.section];
            for (const auto& r : phrase->second.recurrences) {
                if (r.depth != 0 || r.item != item) continue;
                const Rational offset = r.offset * Rational(static_cast<std::int64_t>(timeline->ppq()) * 4, 1);
                const Tick at = sec.startTick + offset.num / offset.den;
                if (at < sec.endTick) ticks.insert(at);
            }
        }
        return ticks;
    }

    // Every time the note `item` of a theme sounds as written, in the sections that play the theme.
    std::set<Tick> themeNoteTicks(const std::string& name, std::size_t item) const {
        std::set<Tick> ticks;
        const std::vector<MotifNote>* written = nullptr;
        if (const auto m = motifs.motifs.find(name); m != motifs.motifs.end()) written = &m->second.notes;
        else if (const auto p = motifs.phrases.find(name); p != motifs.phrases.end()) written = &p->second.notes;
        if (!written) return ticks;
        const std::string* development = nullptr;
        for (const auto& t : doc->themes)
            if (t.name == name && t.development && *t.development != "none") development = &*t.development;
        for (const auto& c : arrangement->cells) {
            if (c.muted || !c.engine.empty() || !c.anchors.empty() || c.theme != name) continue;
            std::vector<MotifNote> notes = *written;
            std::optional<std::size_t> at = item;  // where the note stands after the transforms of the IN block
            for (const auto& t : c.themeTransforms) {
                if (t.op == "retrograde" && *at < notes.size()) at = notes.size() - 1 - *at;
                if (t.op == "fragment" && t.from && t.to) {
                    const auto from = static_cast<std::size_t>(std::max(*t.from, 1)), to = static_cast<std::size_t>(std::max(*t.to, 0));
                    at = *at + 1 >= from && *at + 1 <= to ? std::optional<std::size_t>(*at + 1 - from) : std::nullopt;
                }
                auto moved = applyTransform(notes, t);
                if (!moved.ok()) at.reset();
                if (!at) break;
                notes = std::move(moved.value());
            }
            if (!at) continue;
            const auto tiles = tileTheme(*doc, motifs, name, notes, arrangement->sections[c.section], *timeline, development);
            if (!tiles) continue;
            for (const auto& tile : *tiles)
                if (tile.item == *at && tile.asWritten) ticks.insert(tile.start);
        }
        return ticks;
    }

    // Bar `bar` (from 1) of a harmony in the sections that use it; the harmony repeats to the section's end. Without `bar`: the
    // starts of those sections.
    std::set<Tick> harmonyTicks(const std::string& name, std::optional<int> bar) const {
        std::set<Tick> ticks;
        int bars = 0;
        for (const auto& h : doc->harmonies)
            if (h.name == name) bars = static_cast<int>(expandHarmonyBars(h).size());
        for (const auto& sec : arrangement->sections) {
            if (sec.harmony.value_or("main") != name) continue;
            if (!bar) {
                addBar(ticks, sec.startBar);
                continue;
            }
            for (int b = *bar; bars > 0 && b >= 1 && b <= sec.bars; b += bars) addBar(ticks, sec.startBar + b - 1);
        }
        return ticks;
    }
};

PlanPlaces::PlanPlaces(const Document* doc, std::string_view text) : doc_(doc), json_(startsLikeJson(text)) {}
PlanPlaces::~PlanPlaces() = default;

const PlanPlaces::Layout& PlanPlaces::layout() {
    if (!layout_) layout_ = std::make_unique<Layout>(doc_);
    return *layout_;
}

void PlanPlaces::complete(WarningPlace& p, const std::string& code, const std::string& path, const SourceLocation& location) {
    if (isClosingLine(code)) {
        p = WarningPlace{};
        p.scope = "song";
        p.barReason = kListCut;
        p.lineReason = kListCut;
        return;
    }
    if (p.lineReason.empty() && !location.known() && json_) p.lineReason = kJsonPlan;
    if (p.songBar || !p.barReason.empty()) return;  // already complete
    const auto without = [&](const char* reason) {
        p.tick.reset();
        p.places = 0;
        p.section.clear();
        p.barReason = reason;
    };
    if (!doc_) {
        p.scope = "song";
        return without(kPlanHasErrors);
    }

    std::set<Tick> ticks;
    if (p.tick) {
        if (!layout().ready()) return without(kPlanHasErrors);
    } else {
        const Document& d = *doc_;
        const auto parts = pointerParts(path);
        const std::string kind = parts.empty() ? std::string() : parts[0];
        const std::string field = parts.size() > 2 ? parts[2] : std::string();
        const auto item = [&](std::size_t size) { return indexAt(parts, 1, size); };
        const bool named = !p.namesKind.empty();
        const auto section = kind == "sections" ? item(d.sections.size()) : std::nullopt;
        const auto track = kind == "tracks" ? item(d.tracks.size()) : std::nullopt;
        const auto theme = kind == "themes" ? item(d.themes.size()) : std::nullopt;
        const auto phrase = kind == "phrases" ? item(d.phrases.size()) : std::nullopt;
        const auto harmony = kind == "harmonies" ? item(d.harmonies.size()) : std::nullopt;
        const auto patch = kind == "patches" ? item(d.patches.size()) : std::nullopt;
        const auto tempo = kind == "tempos" ? item(d.tempos.size()) : std::nullopt;
        const auto meter = kind == "meters" ? item(d.meters.size()) : std::nullopt;
        if (track) p.lane = d.tracks[*track].name;
        if (patch) p.lane = d.patches[*patch].track;
        if (track && p.section.empty() && p.engine.empty() && (field.empty() || isTrackField(field))) p.scope = "track";
        const bool wholeTempo = tempo && !d.tempos[*tempo].at;
        const bool wholeMeter = meter && !d.meters[*meter].bar;
        if (!named && !section && !track && !theme && !phrase && !harmony && !patch && kind != "pickup" && (!tempo || wholeTempo) && (!meter || wholeMeter)) {
            p.scope = "song";
            return without(kWholeSong);
        }
        const Layout& l = layout();
        if (!l.ready()) return without(kPlanHasErrors);
        if (named) {
            ticks = p.namesKind == "harmony" ? l.harmonyTicks(p.namesName, p.namesBar) : l.themeNoteTicks(p.namesName, p.themeItem.value_or(0));
        } else if (section) {
            const auto level = field == "levels" ? indexAt(parts, 3, d.sections[*section].levels.size()) : std::nullopt;
            l.addBar(ticks, l.arrangement->sections[*section].startBar + (level ? d.sections[*section].levels[*level].from - 1 : 0));
        } else if (track) {
            std::string in = p.section;
            if (const auto o = field == "overrides" ? indexAt(parts, 3, d.tracks[*track].overrides.size()) : std::nullopt) in = d.tracks[*track].overrides[*o].section;
            if (const auto s = field == "sections" ? indexAt(parts, 3, d.tracks[*track].sections.size()) : std::nullopt) in = d.tracks[*track].sections[*s];
            ticks = l.trackTicks(*track, in, p.engine);
        } else if (theme) {
            ticks = l.themeTicks(d.themes[*theme].name);
        } else if (phrase) {
            if (const auto k = field == "items" ? indexAt(parts, 3, d.phrases[*phrase].items.size()) : std::nullopt) ticks = l.phraseItemTicks(d.phrases[*phrase].name, *k);
            if (ticks.empty()) ticks = l.themeTicks(d.phrases[*phrase].name);
        } else if (harmony) {
            const HarmonyStmt& h = d.harmonies[*harmony];
            std::optional<int> bar;
            if (field == "bars") bar = harmonyBarAt(h, parts);
            if (const auto k = field == "cadences" ? indexAt(parts, 3, h.cadences.size()) : std::nullopt)
                bar = h.cadences[*k].bar.value_or(static_cast<int>(expandHarmonyBars(h).size()));
            if (const auto k = field == "modulations" ? indexAt(parts, 3, h.modulations.size()) : std::nullopt) bar = h.modulations[*k].bar;
            if (const auto k = field == "locks" ? indexAt(parts, 3, h.locks.size()) : std::nullopt) bar = h.locks[*k].from;
            if (field == "cadences" && parts.size() == 3) {  // about all its cadences: the bars that some section reaches
                for (const auto& g : h.cadences) ticks.merge(l.harmonyTicks(h.name, g.bar.value_or(static_cast<int>(expandHarmonyBars(h).size()))));
            } else {
                ticks = l.harmonyTicks(h.name, bar);
            }
        } else if (patch) {
            const auto op = field == "ops" ? indexAt(parts, 3, d.patches[*patch].ops.size()) : std::nullopt;
            if (op) l.addPosition(ticks, d.patches[*patch].ops[*op].at);
            if (ticks.empty()) l.addBar(ticks, d.patches[*patch].from);
        } else if (tempo) {
            l.addPosition(ticks, d.tempos[*tempo].at);
        } else if (meter) {
            l.addBar(ticks, *d.meters[*meter].bar);
        } else {
            l.addBar(ticks, l.timeline->firstBar());  // /pickup
        }
        if (ticks.empty()) return without(kNotPlayed);
        p.tick = *ticks.begin();
        p.places = ticks.size();
    }

    const Layout& l = layout();
    const auto at = l.timeline->tickToPosition(*p.tick);
    if (!at.ok()) return without(kNotPlayed);  // past the end of the song
    p.songBar = at.value().bar;
    p.places = std::max<std::size_t>(p.places, 1);
    p.section.clear();
    for (const auto& sec : l.arrangement->sections)
        if (*p.songBar >= sec.startBar && *p.songBar < sec.startBar + sec.bars) {
            p.section = sec.name;
            p.sectionBar = *p.songBar - sec.startBar + 1;
        }
}

void PlanPlaces::apply(std::vector<Diagnostic>& diagnostics) {
    for (auto& d : diagnostics) {
        if (!d.place) d.place = WarningPlace{};
        complete(*d.place, d.code, d.path, d.location);
    }
}

void PlanPlaces::apply(std::vector<LintFinding>& findings) {
    for (auto& f : findings) {
        if (!f.place) f.place = WarningPlace{};
        complete(*f.place, f.rule, f.path, f.location);
    }
}

void placeClosingLine(std::vector<Diagnostic>& diagnostics) {
    if (diagnostics.empty() || !isClosingLine(diagnostics.back().code)) return;
    WarningPlace p;
    p.scope = "song";
    p.barReason = kListCut;
    p.lineReason = kListCut;
    diagnostics.back().place = std::move(p);
}

Json placeJson(const WarningPlace& p) {
    Json j = Json::object();
    if (!p.lane.empty()) j["lane"] = Json(p.lane);
    if (p.songBar && !p.section.empty()) {
        j["section"] = Json(p.section);
        j["section_bar"] = Json(p.sectionBar);
    }
    if (p.songBar) {
        j["song_bar"] = Json(*p.songBar);
        j["tick"] = Json(static_cast<std::int64_t>(p.tick.value_or(0)));
        j["places"] = Json(static_cast<std::int64_t>(p.places));
    }
    j["scope"] = Json(p.scope);
    if (!p.barReason.empty()) j["bar_reason"] = Json(p.barReason);
    if (!p.lineReason.empty()) j["line_reason"] = Json(p.lineReason);
    if (!p.namesKind.empty()) {
        Json n = Json::object();
        n["kind"] = Json(p.namesKind);
        n["name"] = Json(p.namesName);
        n["own_bar"] = Json(p.namesBar);
        j["names"] = std::move(n);
    }
    return j;
}

const char* placeSchema() {
    return R"({"type":"object","additionalProperties":false,"required":["scope"],
    "description":"where in the song the message holds; the tick counts from the start of the song","properties":{
    "lane":{"type":"string","description":"the track"},"section":{"type":"string"},"section_bar":{"type":"integer","minimum":1},
    "song_bar":{"type":"integer","minimum":0,"description":"first bar, from 1; 0 is a pickup"},"tick":{"type":"integer","minimum":0},
    "places":{"type":"integer","minimum":1,"description":"number of places"},
    "scope":{"type":"string","enum":["construct","track","song"]},
    "bar_reason":{"type":"string","enum":["whole_song","not_played","plan_has_errors","list_cut"],"description":"why there is no bar"},
    "line_reason":{"type":"string","enum":["json_plan","list_cut"],"description":"why there is no source line"},
    "names":{"type":"object","additionalProperties":false,"required":["kind","name","own_bar"],
      "description":"the message counts the bars of this theme or harmony","properties":{
      "kind":{"type":"string","enum":["theme","harmony"]},"name":{"type":"string"},"own_bar":{"type":"integer"}}}}})";
}

std::string placeText(const WarningPlace& p) {
    if (p.barReason == kListCut) return "(no bar and no line: the list was cut)";
    std::string s;
    if (p.songBar) {
        const bool named = !p.namesKind.empty();
        const std::string bar = (named ? "song bar " : "bar ") + std::to_string(*p.songBar) + ", tick " + std::to_string(p.tick.value_or(0));
        if (p.scope == "track") s = "whole track, from " + bar;
        else if (p.places > 1) s = "first at " + bar + "; " + std::to_string(p.places) + " places";
        else s = bar;
    } else if (p.barReason == kWholeSong) {
        s = "whole song, no bar";
    } else if (p.barReason == kNotPlayed) {
        s = "never played, no bar";
    } else {
        s = "bar not known: the plan has errors";
    }
    if (!p.namesKind.empty()) s += "; the message means bar " + std::to_string(p.namesBar) + " of " + p.namesKind + " " + p.namesName;
    if (p.lineReason == kJsonPlan) s += "; no MGL line: the plan is JSON";
    return "(" + sanitizeText(s) + ")";
}

bool printsPlace(Severity severity, const WarningPlace& p) { return severity == Severity::Warning || p.barReason == kListCut || p.songBar.has_value(); }

}  // namespace mg::mgl
