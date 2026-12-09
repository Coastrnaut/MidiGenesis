// Chore C57 (E32, MG-792): whole-song copy plants of the one MG-675 planting library (exact, section_transplant). See
// include/midigenesis/analysis/transform_suite.h. Kept apart from the seven motif transforms so plantTransforms(), the
// frozen seed list and every planted set of the suite stay byte-identical. Labels come from construction only: this
// file includes no metric, evaluation or detector header. Integer arithmetic and the portable RandomStream only.
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

Json noteJson(const Track& t, const Note& n) {
    Json j = Json::object();
    j["start"] = static_cast<std::int64_t>(n.start);
    j["duration"] = static_cast<std::int64_t>(n.duration);
    j["pitch"] = n.pitch;
    j["velocity"] = n.velocity;
    j["track"] = t.name;
    j["track_id"] = static_cast<std::int64_t>(t.id);
    return j;
}

Json chordJson(const ChordEvent& c) {
    Json j = Json::object();
    j["start"] = static_cast<std::int64_t>(c.start);
    j["duration"] = static_cast<std::int64_t>(c.duration);
    j["symbol"] = c.symbol;
    return j;
}

Json baseLabel(const Composition& input, const PlantRequest& request, const std::string& type) {
    Json L = Json::object();
    L["schema"] = kPlantedLabelsSchema;
    L["class"] = "copy";
    Json gen = Json::object();
    gen["name"] = "transform_suite_copies";
    gen["version"] = kCopySuiteVersion;
    L["generator"] = gen;
    L["song"] = request.songId;
    L["transform"] = type;
    L["level"] = request.level;
    L["seed"] = static_cast<std::int64_t>(request.seed);
    Json params = Json::object();
    params["level_effect"] = "none";
    L["params"] = params;
    L["ppq"] = input.timeMap.ppq();
    return L;
}

Json trackNames(const Composition& c) {
    Json a = Json::array();
    for (const auto& t : c.tracks) a.push(t.name);
    return a;
}

Result<PlantResult> plantExact(const Composition& input, const PlantRequest& request) {
    PlantResult res;
    res.output = input;
    const int bars = std::max(1, input.totalBars());
    Json& L = res.label;
    L = baseLabel(input, request, "exact");
    Json src = Json::object();
    src["scope"] = "song";
    src["bar"] = 1;
    src["beat"] = 1;
    src["bars"] = bars;
    src["start_tick"] = 0;
    src["end_tick"] = static_cast<std::int64_t>(input.timeMap.barToTick(bars));
    L["source"] = src;
    Json occ = Json::object();
    occ["type"] = "exact";
    occ["track"] = "*";
    occ["tracks"] = trackNames(input);
    occ["bar"] = 1;
    occ["beat"] = 1;
    occ["bar_last"] = bars;
    occ["start_tick"] = 0;
    occ["end_tick"] = src["end_tick"];
    Json occs = Json::array();
    occs.push(occ);
    L["occurrences"] = occs;
    Json changes = Json::object();
    changes["removed_notes"] = Json::array();
    changes["added_notes"] = Json::array();
    changes["chords_replaced"] = Json::array();
    L["changes"] = changes;
    L["input_sha256"] = compositionSha256(input);
    L["output_sha256"] = compositionSha256(res.output);
    return res;
}

bool overlaps(Tick s, Tick e, Tick a, Tick b) { return s < b && e > a; }

Result<PlantResult> plantSectionTransplant(const Composition& input, const PlantRequest& request) {
    const TimeMap& tm = input.timeMap;
    std::vector<const Section*> sections;
    for (const auto& s : input.sections)
        if (s.bars > 0 && s.startBar >= 0) sections.push_back(&s);
    if (sections.size() < 2) return Result<PlantResult>::fail("transform.no_source", "fewer than two sections to transplant between");
    auto window = [&](const Section& s, int k) { return std::pair<Tick, Tick>{tm.barToTick(s.startBar), tm.barToTick(s.startBar + k)}; };
    auto hasNotes = [&](const Section& s) {
        const auto [a, b] = window(s, s.bars);
        for (const auto& t : input.tracks)
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < b) return true;
        return false;
    };
    std::vector<const Section*> sources;
    for (const auto* s : sections)
        if (hasNotes(*s)) sources.push_back(s);
    if (sources.empty()) return Result<PlantResult>::fail("transform.no_source", "no section holds notes");
    const RandomStream root(request.seed);
    RandomStream srcRng = root.substream("source");
    RandomStream tgtRng = root.substream("target");
    const Section& source = *sources[static_cast<std::size_t>(srcRng.below(sources.size()))];

    // Targets: another section, not overlapping the source, whose first k bars span the same ticks as the source's, with
    // no locked section, note or chord in the window.
    struct Target { const Section* s; int k; };
    std::vector<Target> targets;
    for (const auto* t : sections) {
        if (t == &source || t->locked) continue;
        const int k = std::min(source.bars, t->bars);
        const auto [sa, sb] = window(source, k);
        const auto [ta, tb] = window(*t, k);
        if (sb - sa != tb - ta || overlaps(ta, tb, sa, sb)) continue;
        bool locked = false;
        for (const auto& tr : input.tracks)
            for (const auto& n : tr.notes)
                locked = locked || (n.locked && overlaps(n.start, n.end(), ta, tb));
        for (const auto& c : input.chords) locked = locked || (c.locked && overlaps(c.start, c.start + c.duration, ta, tb));
        if (!locked) targets.push_back(Target{t, k});
    }
    if (targets.empty()) return Result<PlantResult>::fail("transform.no_target", "no other section of the same span free for the transplant");
    const Target target = targets[static_cast<std::size_t>(tgtRng.below(targets.size()))];
    const auto [S, SE] = window(source, target.k);
    const auto [T, E] = window(*target.s, target.k);
    const Tick shift = T - S;

    PlantResult res;
    res.output = input;
    Composition& out = res.output;
    Json removed = Json::array(), added = Json::array(), chordsReplaced = Json::array();
    for (std::size_t i = 0; i < out.tracks.size(); ++i) {
        Track& tr = out.tracks[i];
        if (tr.locked) continue;
        std::vector<Note> kept;
        for (const auto& n : tr.notes) {
            if (overlaps(n.start, n.end(), T, E)) removed.push(noteJson(tr, n));
            else kept.push_back(n);
        }
        for (const auto& n : input.tracks[i].notes) {
            if (n.start < S || n.start >= SE || n.duration <= 0) continue;
            Note c = n;
            c.id = out.allocateId();
            c.start = n.start + shift;
            c.duration = std::min(n.duration, E - c.start);
            c.locked = false;
            kept.push_back(c);
            added.push(noteJson(tr, c));
        }
        tr.notes = std::move(kept);
        tr.sortEvents();
    }
    std::vector<ChordEvent> chords;
    for (const auto& c : out.chords) {
        const Tick s = c.start, e = c.start + c.duration;
        if (!overlaps(s, e, T, E)) { chords.push_back(c); continue; }
        chordsReplaced.push(chordJson(c));
        if (s < T) { ChordEvent p = c; p.duration = T - s; chords.push_back(p); }
        if (e > E) { ChordEvent p = c; p.start = E; p.duration = e - E; chords.push_back(p); }
    }
    Json chordsAdded = Json::array();
    for (const auto& c : input.chords) {
        const Tick s = std::max(c.start, S), e = std::min(c.start + c.duration, SE);
        if (s >= e) continue;
        ChordEvent n = c;
        n.start = s + shift;
        n.duration = e - s;
        n.locked = false;
        chords.push_back(n);
        chordsAdded.push(chordJson(n));
    }
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
    out.chords = std::move(chords);

    Json& L = res.label;
    L = baseLabel(input, request, "section_transplant");
    L["params"]["bars"] = target.k;
    Json src = Json::object();
    src["scope"] = "section";
    src["section"] = source.label;
    src["bar"] = source.startBar + 1;
    src["beat"] = 1;
    src["bars"] = target.k;
    src["start_tick"] = static_cast<std::int64_t>(S);
    src["end_tick"] = static_cast<std::int64_t>(SE);
    L["source"] = src;
    Json occ = Json::object();
    occ["type"] = "section_transplant";
    occ["track"] = "*";
    occ["tracks"] = trackNames(input);
    occ["section"] = target.s->label;
    occ["bar"] = target.s->startBar + 1;
    occ["beat"] = 1;
    occ["bar_last"] = target.s->startBar + target.k;
    occ["start_tick"] = static_cast<std::int64_t>(T);
    occ["end_tick"] = static_cast<std::int64_t>(E);
    Json occs = Json::array();
    occs.push(occ);
    L["occurrences"] = occs;
    Json changes = Json::object();
    changes["removed_notes"] = removed;
    changes["added_notes"] = added;
    changes["chords_replaced"] = chordsReplaced;
    changes["chords_added"] = chordsAdded;
    L["changes"] = changes;
    L["input_sha256"] = compositionSha256(input);
    L["output_sha256"] = compositionSha256(out);
    return res;
}

}  // namespace

const std::vector<std::string>& copyTransformNames() {
    static const std::vector<std::string> names = {"exact", "section_transplant"};
    return names;
}

bool isCopyTransform(std::string_view name) {
    const auto& n = copyTransformNames();
    return std::find(n.begin(), n.end(), name) != n.end();
}

Result<PlantResult> plantCopy(const Composition& input, const PlantRequest& request) {
    if (!isCopyTransform(request.transform))
        return Result<PlantResult>::fail("transform.unknown", "unknown copy transform '" + request.transform + "'");
    if (request.level < 1 || request.level > kPlantLevels)
        return Result<PlantResult>::fail("transform.bad_level", "level must be 1.." + std::to_string(kPlantLevels));
    return request.transform == "exact" ? plantExact(input, request) : plantSectionTransplant(input, request);
}

}  // namespace mg::analysis
