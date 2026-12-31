// MG-720 (R6-011): lab command facade (see include/midigenesis/evolution/lab_commands.h). Qt-free, offline, no I/O.
#include "midigenesis/evolution/lab_commands.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <sstream>

#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/fault_injection_provider.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/evolution/diversity_search.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/retry_policy.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::labcmd {

// MG-3466: highest note per onset (the top voice) of a note list, onset order; zero-length notes dropped. A stable sort
// keeps notes of one onset and pitch in the track's stored order, so the first written of them is the one kept.
std::vector<Note> labTopVoice(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch > b.pitch; });
    std::vector<Note> out;
    for (const auto& n : notes)
        if (n.duration > 0 && (out.empty() || out.back().start != n.start)) out.push_back(n);
    return out;
}

namespace {

template <class T>
Result<T> usage(const std::string& what, const std::string& message) {
    return Result<T>::fail("lab.usage." + what, message);
}

Json optNumber(const std::optional<double>& v) { return v ? Json(*v) : Json(); }
Json optString(const std::optional<std::string>& v) { return v ? Json(*v) : Json(); }

Json constraintSetJson(const ai::ConstraintSet& c) {
    Json j = Json::object();
    j["genre"] = optString(c.genre);
    j["tempo"] = optNumber(c.tempo);
    j["key"] = c.key ? Json(ai::describeKey(*c.key)) : Json();
    j["meter"] = c.meter ? Json(std::to_string(c.meter->first) + "/" + std::to_string(c.meter->second)) : Json();
    j["duration_seconds"] = optNumber(c.durationSeconds);
    j["mood"] = optString(c.mood);
    Json roles = Json::array();
    for (auto r : c.instruments) roles.push(roleName(r));
    j["instruments"] = roles;
    Json conflicts = Json::array();
    for (const auto& s : c.conflicts) conflicts.push(s);
    j["conflicts"] = conflicts;
    return j;
}

Json defaultedJson(const ai::ConstraintSet& c) {
    Json d = Json::array();
    if (!c.genre) d.push("genre");
    if (!c.tempo) d.push("tempo");
    if (!c.key) d.push("key");
    if (!c.meter) d.push("meter");
    return d;
}

std::string smfBytes(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3));
    return std::string(bytes.begin(), bytes.end());
}

std::uint64_t noteCount(const Composition& c) {
    std::uint64_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}


double round6(double v) { return std::round(v * 1e6) / 1e6; }

const evo::ScoreFn& fitness() {
    static const evo::ScoreFn f = [](const Composition& x) { return bench::offlineFitness(x); };
    return f;
}

Json searchRunJson(const evo::SearchRun& r) {
    Json j = Json::object();
    j["arm"] = r.arm;
    j["seed"] = static_cast<std::int64_t>(r.seed);
    j["initial"] = round6(r.initial);
    j["final"] = round6(r.final);
    j["improvement"] = round6(r.improvement);
    j["proposals"] = r.proposals;
    j["evaluations"] = r.evaluations;
    j["accepted"] = r.accepted;
    j["refused"] = r.refused;
    j["stop_reason"] = r.stopReason;
    Json ops = Json::array();
    for (const auto& o : r.acceptedOps) ops.push(o);
    j["accepted_ops"] = ops;
    return j;
}

}  // namespace

const std::vector<std::string>& armNames() {
    static const std::vector<std::string> a = {"A0", "A1", "A2", "A3", "P-text", "P-hint"};
    return a;
}

Result<Composition> generateLikeCli(const std::string& prompt, std::uint64_t seed, std::optional<double> tempo, std::optional<std::string> preset,
                                    ai::TempoWordRoute route, gen::ComposeReport* made) {
    // The request `midigenesis generate --prompt T --seed S [--preset P] [--tempo B]` builds (src/cli/main.cpp
    // requestFrom), in the same order: plan from the prompt (no model), preset override, tempo override, seed.
    // MG-2603: requestFrom reads the prompt's tempo words before the plan, so this does too.
    auto pc = ai::compilePrompt(prompt);
    ai::applyTempoWords(pc, prompt, route);  // MG-1405: Ranges for a stamped (new) request, PresetBand when missing
    auto plan = ai::planFromConstraints(pc, seed);
    if (!plan) return plan.error();
    gen::ComposeRequest r = ai::requestFromPlan(plan.value(), seed);
    if (preset) {
        r.preset = *preset;
        r.sections.clear();
        r.roles.clear();
        r.strategyOverride.clear();
        if (auto gp = gen::findGenreProfile(r.preset)) {
            const auto pr = gen::profileRequest(gp.value(), seed);
            r.meterNumerator = pr.meterNumerator;
            r.meterDenominator = pr.meterDenominator;
        }
    }
    if (tempo) r.tempo = *tempo;
    r.seed = seed;
    // MG-3844 FR-004: a stored request without tempo_words is older than the theme entry rule, so it replays the earlier route.
    r.themeBelowEntryEnergy = route == ai::TempoWordRoute::PresetBand;
    return gen::composeSong(r, made);
}

namespace {
// MG-889: the declared key of the constraint set next to the realised song's stored key, the MG-736 notes-only estimate
// (the module and mode `studio adherence` uses for KeyEvidence::NotesOnly, default profile and input) and the
// duration-weighted pitch-class histogram of the pitched tracks, so a mode miss can be traced to the notes or to the
// estimator. Agreement is against the estimate's canonical key; null when either key is missing or undefined.
Json keyReportJson(const ai::ConstraintSet& cs, const Composition& c) {
    Json r = Json::object();
    r["declared"] = cs.key ? Json(ai::describeKey(*cs.key)) : Json();
    r["stored"] = c.keyDeclared ? Json(ai::describeKey(c.key)) : Json();
    analysis::KeyOptions o;
    o.mode = analysis::KeyMode::NotesOnly;
    const auto est = analysis::estimateKeyWith(c, o);  // default options are valid, so this never refuses
    r["notes_only"] = est ? analysis::toJson(est.value()) : Json();
    std::array<double, 12> pc{};
    double total = 0.0;
    // MG-2830: the same loop also keeps integer ticks, so the report names its denominator and every pitched track.
    std::int64_t totalTicks = 0;
    Json excluded = Json::array();
    Json tracks = Json::array();
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) {
            excluded.push(Json(t.name));
            continue;
        }
        std::array<std::int64_t, 12> trackPc{};
        std::int64_t trackTicks = 0;
        for (const auto& n : t.notes) {
            const double d = static_cast<double>(n.duration);
            const auto cls = static_cast<std::size_t>(((n.pitch % 12) + 12) % 12);
            pc[cls] += d;
            total += d;
            trackPc[cls] += static_cast<std::int64_t>(n.duration);
            trackTicks += static_cast<std::int64_t>(n.duration);
        }
        totalTicks += trackTicks;
        Json tj = Json::object();
        tj["name"] = t.name;
        tj["role"] = roleName(t.role);
        tj["program"] = static_cast<std::int64_t>(t.program);
        tj["ticks"] = trackTicks;
        Json pcj = Json::array();
        for (const auto v : trackPc) pcj.push(Json(v));
        tj["pc_ticks"] = pcj;
        tracks.push(tj);
    }
    Json h = Json::array();
    for (double v : pc) h.push(total > 0.0 ? std::round(v / total * 1e6) / 1e6 : 0.0);
    r["pc_histogram"] = h;
    const bool have = cs.key && est && est.value().defined && est.value().key;
    r["mode_agrees"] = have ? Json(cs.key->scale == est.value().key->scale) : Json();
    r["tonic_agrees"] = have ? Json(cs.key->tonic == est.value().key->tonic) : Json();
    Json den = Json::object();
    den["basis"] = "note duration in ticks of the pitched tracks (drums and percussion excluded)";
    den["total_ticks"] = totalTicks;
    den["excluded_tracks"] = excluded;
    r["denominator"] = den;
    r["tracks"] = tracks;
    return r;
}
}  // namespace

Result<ArmOutput> runArm(const ArmRequest& q) {
    using R = Result<ArmOutput>;
    const auto& names = armNames();
    if (std::find(names.begin(), names.end(), q.arm) == names.end())
        return usage<ArmOutput>("arm", "unknown arm '" + q.arm + "' (A0, A1, A2, A3, P-text, P-hint)");
    if (q.budget < 1 || q.budget > 10000) return usage<ArmOutput>("budget", "--budget must be 1..10000");
    if (q.prompt.empty()) return usage<ArmOutput>("prompt", "--prompt must not be empty");
    if (q.tempoWords && *q.tempoWords != "ranges")  // MG-1405
        return usage<ArmOutput>("tempo_words", "tempo_words must be \"ranges\" or absent, not '" + *q.tempoWords + "'");
    const ai::TempoWordRoute route = q.tempoWords ? ai::TempoWordRoute::Ranges : ai::TempoWordRoute::PresetBand;
    const bool parserOnly = q.arm == "P-text" || q.arm == "P-hint";
    ai::ConstraintSet cs;
    Result<Composition> comp = Result<Composition>::fail("lab.arm", "not generated");
    bench::Cell cell;
    std::optional<double> tempoUsed;
    std::optional<std::string> presetUsed;
    if (parserOnly) {
        cs = ai::compilePrompt(q.prompt);
        if (q.arm == "P-hint") {
            tempoUsed = q.tempoHint;
            if (q.genreHint && gen::findPreset(*q.genreHint)) presetUsed = q.genreHint;
        }
        gen::ComposeReport made;
        comp = generateLikeCli(q.prompt, q.seed, tempoUsed, presetUsed, route, &made);
        cell.engineSwaps = gen::engineSwaps(made);
    } else {
        bench::Prompt p{q.promptId, q.prompt, q.genreHint, q.tempoHint};
        cs = bench::constraintsForPrompt(p);
        bench::BenchConfig cfg;
        cfg.critiqueBudget = q.budget;
        comp = bench::generateArm(q.arm, p, q.seed, cfg, &cell);
    }
    if (!comp) return R::fail("lab.arm", "arm " + q.arm + " did not realise: " + comp.error().code + ": " + comp.error().message);
    ArmOutput out;
    out.smf = smfBytes(comp.value());
    Json j = Json::object();
    j["arm"] = q.arm;
    j["constraint_set"] = constraintSetJson(cs);
    j["defaulted"] = defaultedJson(cs);
    // midi_sha256 is comparable with the source it reproduces: the MG-286 cell hash (SMF export version 1) for A0-A3,
    // the `midigenesis generate` file (SMF export version 3) for P-text and P-hint. smf_sha256 is always the V3 bytes
    // that --out writes.
    j["midi_sha256"] = parserOnly ? sha256Hex(out.smf) : cell.midiSha256;
    j["midi_hash_basis"] = parserOnly ? "smf_v3 (midigenesis generate)" : "smf_v1 (MG-286 report cell)";
    j["smf_sha256"] = sha256Hex(out.smf);
    j["bars"] = comp.value().totalBars();
    j["tracks"] = static_cast<std::uint64_t>(comp.value().tracks.size());
    j["notes"] = noteCount(comp.value());
    gen::addEngineSwapList(j, cell.engineSwaps);  // MG-4274
    if (q.keyReport) j["key_report"] = keyReportJson(cs, comp.value());
    Json m = Json::object();
    m["arm"] = q.arm;
    m["prompt"] = q.prompt;
    m["prompt_id"] = q.promptId;
    m["seed"] = static_cast<std::int64_t>(q.seed);
    m["tempo_hint"] = optNumber(q.tempoHint);
    m["genre_hint"] = optString(q.genreHint);
    if (parserOnly) {
        m["generate_tempo"] = optNumber(tempoUsed);
        m["generate_preset"] = optString(presetUsed);
        if (q.tempoWords) m["tempo_words"] = *q.tempoWords;  // MG-1405: only when present, so a stored request replays unchanged
    } else {
        m["critique_budget"] = q.budget;
    }
    m["grammar"] = parserOnly ? "current" : "round1";
    m["engine_version"] = std::string(ws::kEngineVersion);
    m["provider_calls"] = 0;
    if (q.arm == "A1" || q.arm == "A3") m["catalog_version"] = evo::kMutationCatalogVersion;  // the operators of the refinement
    j["manifest"] = m;
    out.result = std::move(j);
    return out;
}

Result<ArmRequest> armRequestFromManifest(const Json& m) {
    using R = Result<ArmRequest>;
    if (!m.isObject() || !m["arm"].isString() || !m["prompt"].isString() || !m["seed"].isInt() || m["seed"].asInt() < 0)
        return R::fail("lab.request", "a stored arm manifest needs arm, prompt and a whole seed >= 0");
    ArmRequest q;
    q.tempoWords.reset();  // the stored request decides: a missing field is the MG-2603 reading
    q.arm = m["arm"].asString();
    q.prompt = m["prompt"].asString();
    q.seed = static_cast<std::uint64_t>(m["seed"].asInt());
    if (m["prompt_id"].isString()) q.promptId = m["prompt_id"].asString();
    if (m["tempo_hint"].isNumber()) q.tempoHint = m["tempo_hint"].asDouble();
    if (m["genre_hint"].isString()) q.genreHint = m["genre_hint"].asString();
    if (m["critique_budget"].isInt()) q.budget = static_cast<int>(m["critique_budget"].asInt());
    if (m["tempo_words"].isString()) q.tempoWords = m["tempo_words"].asString();
    return q;
}

Result<Json> replayA0(const Json& report, const bench::PromptSet& prompts, int budget) {
    if (!report.isObject() || !report["cells"].isArray()) return Result<Json>::fail("lab.report", "not an MG-286 comparative report (no cells array)");
    std::map<std::string, const bench::Prompt*> byId;
    for (const auto& p : prompts.prompts) byId[p.id] = &p;
    bench::BenchConfig cfg;
    cfg.critiqueBudget = budget;
    Json cells = Json::array();
    int match = 0, drift = 0, missing = 0;
    for (const auto& c : report["cells"].asArray()) {
        if (!c.isObject() || c["arm"].asString() != "A0" || c["status"].asString() != "ok") continue;
        if (!c["seed"].isInt() || !c["prompt"].isString() || !c["midi_sha256"].isString())
            return Result<Json>::fail("lab.report", "an A0 cell lacks prompt, seed or midi_sha256");
        Json x = Json::object();
        const std::string id = c["prompt"].asString();
        const auto seed = static_cast<std::uint64_t>(c["seed"].asInt());
        x["prompt_id"] = id;
        x["seed"] = static_cast<std::int64_t>(seed);
        x["recorded_sha256"] = c["midi_sha256"].asString();
        auto it = byId.find(id);
        if (it == byId.end()) {
            x["realised_sha256"] = Json();
            x["status"] = "prompt_missing";
            ++missing;
        } else {
            bench::Cell cell;
            auto g = bench::generateArm("A0", *it->second, seed, cfg, &cell);
            const std::string realised = g.ok() ? cell.midiSha256 : std::string();
            x["realised_sha256"] = realised.empty() ? Json() : Json(realised);
            const bool same = !realised.empty() && realised == c["midi_sha256"].asString();
            x["status"] = same ? "match" : "drift";
            (same ? match : drift) += 1;
        }
        cells.push(x);
    }
    Json j = Json::object();
    j["outcome"] = (drift == 0 && missing == 0 && match > 0) ? "match" : (match + drift + missing == 0 ? "not_available" : "drift");
    Json counts = Json::object();
    counts["match"] = match;
    counts["drift"] = drift;
    counts["prompt_missing"] = missing;
    j["counts"] = counts;
    j["cells"] = cells;
    j["prompt_set"] = prompts.set;
    j["prompt_set_sha256"] = prompts.sha256;
    j["engine_version"] = std::string(ws::kEngineVersion);
    return j;
}

const std::vector<std::string>& plantTransformNames() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> v;
        for (auto t : analysis::plantTransforms()) v.push_back(analysis::plantTransformName(t));
        for (const auto& c : analysis::copyTransformNames()) v.push_back(c);
        return v;
    }();
    return names;
}

Result<PlantOutput> plant(const Composition& song, const std::string& songId, const std::string& transform, int level, std::uint64_t seed) {
    const bool copy = analysis::isCopyTransform(transform);  // chore C57: exact, section_transplant
    if (!copy && !analysis::plantTransformFromName(transform)) {
        std::string list;
        for (const auto& n : plantTransformNames()) list += (list.empty() ? "" : ", ") + n;
        return usage<PlantOutput>("transform", "unknown transform '" + transform + "' (" + list + ")");
    }
    if (level < 1 || level > analysis::kPlantLevels) return usage<PlantOutput>("level", "--level must be 1..4");
    const analysis::PlantRequest request{songId, transform, level, seed};
    auto p = copy ? analysis::plantCopy(song, request) : analysis::plantTransform(song, request);
    if (!p) return p.error();
    PlantOutput out;
    out.output = std::move(p.value().output);
    Json labels = Json::array();
    for (const auto& o : p.value().label["occurrences"].asArray()) {
        Json l = Json::object();
        l["type"] = o["type"];
        l["track"] = o["track"];
        l["bar"] = o["bar"];
        l["beat"] = o["beat"];
        labels.push(l);
    }
    Json j = Json::object();
    j["transform"] = transform;
    j["level"] = level;
    j["seed"] = static_cast<std::int64_t>(seed);
    j["song_id"] = songId;
    j["output_sha256"] = analysis::compositionSha256(out.output);
    j["labels"] = labels;
    j["label"] = p.value().label;
    out.result = std::move(j);
    return out;
}

Result<Json> detect(const Composition& song, const std::string& detector, const MotifSource& src) {
    if (detector != "motif" && detector != "development") return usage<Json>("detector", "unknown detector '" + detector + "' (motif, development)");
    std::vector<Note> motif;
    Json source = Json::object();
    if (src.label) {
        const Json& notes = (*src.label)["source"]["notes"];
        if (!notes.isArray() || notes.asArray().empty()) return Result<Json>::fail("lab.motif", "the label document has no source notes");
        for (const auto& n : notes.asArray()) {
            if (!n["start"].isInt() || !n["duration"].isInt() || !n["pitch"].isInt()) return Result<Json>::fail("lab.motif", "a source note lacks start, duration or pitch");
            Note x;
            x.start = n["start"].asInt();
            x.duration = n["duration"].asInt();
            x.pitch = static_cast<int>(n["pitch"].asInt());
            x.velocity = 90;
            motif.push_back(x);
        }
        source["kind"] = "label";
        source["track"] = (*src.label)["source"]["track"];
        source["bar"] = (*src.label)["source"]["bar"];
    } else {
        if (src.track.empty() || src.bar < 1 || src.bars < 1) return usage<Json>("motif", "give --labels FILE or --motif-track NAME --motif-bar B --motif-bars K");
        const Track* t = nullptr;
        for (const auto& x : song.tracks)
            if (x.name == src.track) t = &x;
        if (!t) return Result<Json>::fail("lab.motif", "no track named '" + src.track + "'");
        const Tick a = song.timeMap.barToTick(src.bar - 1), b = song.timeMap.barToTick(src.bar - 1 + src.bars);
        std::vector<Note> in;
        for (const auto& n : t->notes)
            if (n.start >= a && n.start < b) in.push_back(n);
        motif = labTopVoice(in);
        source["kind"] = "window";
        source["track"] = src.track;
        source["bar"] = src.bar;
        source["bars"] = src.bars;
    }
    source["notes"] = static_cast<std::uint64_t>(motif.size());
    analysis::DevelopmentOptions opt;
    Json matches = Json::array();
    Json report;
    auto add = [&](const analysis::DevelopmentOccurrence& o, const std::string& voice) {
        Json m = Json::object();
        m["track"] = o.track;
        m["voice"] = voice;
        m["type"] = o.type;
        m["source"] = o.source;
        m["bar"] = o.bar;
        m["beat"] = o.beat;
        m["bar_last"] = o.barLast;
        m["span_ticks"] = static_cast<std::int64_t>(o.endTick - o.startTick);
        m["score"] = o.motifNotes > 0 ? round6(static_cast<double>(o.matchedNotes) / o.motifNotes) : 0.0;
        matches.push(m);
    };
    if (detector == "motif") {
        auto r = analysis::searchMotifAllVoices(song, motif, opt);
        if (!r) return r.error();
        for (const auto& h : r.value().hits) add(h.occurrence, h.voice);
        report = analysis::motifSearchReportJson(r.value(), opt);
    } else {
        auto r = analysis::detectDevelopments(song, motif, opt);
        if (!r) return r.error();
        for (const auto& o : r.value().occurrences) add(o, "top1");
        report = analysis::developmentReportJson(r.value(), opt);
    }
    Json th = Json::object();
    th["min_fragment_notes"] = opt.minFragmentNotes;
    th["onset_tolerance_div"] = opt.onsetToleranceDiv;
    th["max_added_per_note"] = opt.maxAddedPerNote;
    th["stretch_max_den"] = opt.stretchMaxDen;
    th["min_stretch"] = std::to_string(opt.minStretch.num) + "/" + std::to_string(opt.minStretch.den);
    th["max_stretch"] = std::to_string(opt.maxStretch.num) + "/" + std::to_string(opt.maxStretch.den);
    th["stretch_tick_tolerance"] = opt.stretchTickTolerance;
    th["min_motif_notes"] = analysis::kDevelopmentMinMotifNotes;
    th["max_motif_notes"] = analysis::kDevelopmentMaxMotifNotes;
    Json j = Json::object();
    j["detector"] = detector;
    j["motif"] = source;
    j["matches"] = matches;
    j["threshold"] = th;
    j["report"] = report;
    return j;
}

namespace {
// "id[:more|less][:weight],..." (empty = the fitness metrics, sense more, weight 1).
Result<std::vector<analysis::Objective>> parseObjectives(const std::string& objectives, const std::string& field, const std::string& option) {
    std::vector<analysis::Objective> out;
    if (objectives.empty()) {
        for (const auto& id : bench::fitnessMetrics()) out.push_back({id, analysis::ObjectiveSense::More, 1.0});
        return out;
    }
    std::stringstream ss(objectives);
    std::string item;
    while (std::getline(ss, item, ',')) {
        std::vector<std::string> parts;
        std::stringstream is(item);
        std::string part;
        while (std::getline(is, part, ':')) parts.push_back(part);
        if (parts.empty() || parts[0].empty() || parts.size() > 3)
            return usage<std::vector<analysis::Objective>>(field, "--" + option + " items are id[:more|less][:weight]");
        analysis::Objective ob{parts[0], analysis::ObjectiveSense::More, 1.0};
        if (parts.size() >= 2) {
            if (parts[1] == "less") ob.sense = analysis::ObjectiveSense::Less;
            else if (parts[1] != "more") return usage<std::vector<analysis::Objective>>(field, "objective sense must be more or less, got '" + parts[1] + "'");
        }
        if (parts.size() == 3) {
            try {
                std::size_t used = 0;
                ob.weight = std::stod(parts[2], &used);
                if (used != parts[2].size() || !std::isfinite(ob.weight) || ob.weight < 0) throw std::invalid_argument("w");
            } catch (...) {
                return usage<std::vector<analysis::Objective>>(field, "objective weight must be a finite number >= 0, got '" + parts[2] + "'");
            }
        }
        out.push_back(ob);
    }
    if (out.empty()) return usage<std::vector<analysis::Objective>>(field, "--" + option + " names no objective");
    return out;
}

// MG-1551: a genre weight profile as objectives (weights > 0, sense more, sorted by metric id).
std::vector<analysis::Objective> profileObjectives(const analysis::WeightProfile& p) {
    std::vector<analysis::Objective> out;
    for (const auto& [metric, w] : p.weights)  // std::map: sorted by metric id
        if (w > 0.0) out.push_back({metric, analysis::ObjectiveSense::More, w});
    return out;
}

Json objectivesJson(const std::vector<analysis::Objective>& objectives) {
    Json obj = Json::array();
    for (const auto& ob : objectives) {
        Json x = Json::object();
        x["metric"] = ob.metricId;
        x["sense"] = analysis::senseName(ob.sense);
        x["weight"] = ob.weight;
        obj.push(x);
    }
    return obj;
}

std::string weightText(double w) {
    std::ostringstream os;
    os << w;
    return os.str();
}

// MG-2310: genre names compared without case, with spaces and hyphens as underscores.
std::string normaliseGenre(std::string g) {
    for (char& ch : g) {
        if (ch == ' ' || ch == '-') ch = '_';
        else if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return g;
}

// MG-2310: the genre a profile name stands for: no leading "range-" and no trailing "-v<digits>".
std::string profileGenre(std::string name) {
    if (name.rfind("range-", 0) == 0) name = name.substr(6);
    const auto v = name.rfind("-v");
    if (v != std::string::npos && v + 2 < name.size() &&
        name.find_first_not_of("0123456789", v + 2) == std::string::npos)
        name = name.substr(0, v);
    return normaliseGenre(name);
}
}  // namespace

Result<Json> rank(const std::vector<std::pair<std::string, Composition>>& candidates, const std::string& ranker, const std::string& objectives) {
    return rank(candidates, ranker, objectives, RankPresentation{});
}

Result<Json> resolveRanks(const Json& saved, const std::string& ranker, const Json& members, const Json& excluded) {
    const auto refuse = [](const std::string& why) { return Result<Json>::fail("lab.rank_result", "the saved ranking cannot be resolved: " + why); };
    const Json& result = saved.contains("result") ? saved["result"] : saved;
    const Json& order = result["ranking"]["order"];
    const Json& pool = result["pool"]["members"];
    if (!order.isArray() || order.size() == 0 || !pool.isArray()) return refuse("it is not an answer of lab rank (no ranking.order or pool.members)");
    if (result["ranker"].asString() != ranker)
        return refuse("it was made with --ranker " + result["ranker"].asString() + ", not " + ranker);
    const auto find = [](const Json& rows, const std::string& id) -> const Json* {
        for (const auto& row : rows.asArray())
            if (row["id"].asString() == id) return &row;
        return nullptr;
    };
    std::set<std::string> ids;
    std::set<std::int64_t> ranks;
    Json rows = Json::array();
    std::int64_t stale = 0;
    for (const auto& ranked : order.asArray()) {
        const std::string id = ranked["id"].asString();
        if (id.empty() || !ranked["rank"].isInt()) return refuse("a row has no id or no rank");
        if (!ids.insert(id).second) return refuse("candidate '" + id + "' has two ranks");
        if (!ranks.insert(ranked["rank"].asInt()).second) return refuse("rank " + std::to_string(ranked["rank"].asInt()) + " is given twice");
        const Json* then = find(pool, id);
        if (!then) return refuse("candidate '" + id + "' is not in its pool list");
        const Json* now = find(members, id);
        std::string reason;
        if (!now) reason = find(excluded, id) ? "does_not_compile" : "not_in_pool";
        else if ((*now)["sha256"] != (*then)["sha256"]) reason = "song_changed";
        else if ((*now)["seed"] != (*then)["seed"]) reason = "seed_changed";
        Json row = Json::object();
        row["rank"] = ranked["rank"];
        row["id"] = id;
        row["state"] = std::string(reason.empty() ? "current" : "stale");
        if (reason.empty()) {
            for (const char* key : {"file", "seed", "sha256"}) row[key] = (*now)[key];
        } else {
            row["reason"] = reason;
            ++stale;
        }
        rows.push(row);
    }
    Json j = Json::object();
    j["ranker"] = ranker;
    j["resolved"] = rows;
    j["stale"] = stale;
    return j;
}

Result<Json> rank(const std::vector<std::pair<std::string, Composition>>& candidates, const std::string& ranker, const std::string& objectives,
                  const RankPresentation& presentation) {
    auto kind = analysis::rankerFromName(ranker);
    if (!kind) return usage<Json>("ranker", "unknown ranker '" + ranker + "' (pareto, composite, chebyshev, sweep)");
    if (candidates.empty()) return Result<Json>::fail("lab.pool", "the pool has no candidate songs (.mgl files)");
    analysis::SelectionOptions o;
    o.ranker = kind.value();
    std::optional<analysis::WeightProfile> profile;
    if (!presentation.weightProfile.empty()) {
        if (!objectives.empty()) return usage<Json>("weight_profile", "give --weight-profile or --objectives, not both");
        auto p = analysis::weightProfileFor(presentation.weightProfile);
        if (!p) return usage<Json>("weight_profile", "unknown genre weight profile '" + presentation.weightProfile + "'");
        profile = p.value();
        o.ranking.objectives = profileObjectives(*profile);
        if (o.ranking.objectives.empty()) return usage<Json>("weight_profile", "the profile '" + profile->name + "' has no weight above 0");
    } else {
        auto parsed = parseObjectives(objectives, "objectives", "objectives");
        if (!parsed) return parsed.error();
        o.ranking.objectives = parsed.value();
    }
    std::optional<std::vector<analysis::Objective>> previous;
    std::string previousSource, previousName;
    if (!presentation.previousObjectives.empty() && !presentation.previousProfile.empty())
        return usage<Json>("previous", "give --previous-weights or --previous-profile, not both");
    if (!presentation.previousObjectives.empty()) {
        auto parsed = parseObjectives(presentation.previousObjectives, "previous", "previous-weights");
        if (!parsed) return parsed.error();
        previous = parsed.value();
        previousSource = "weights";
    } else if (!presentation.previousProfile.empty()) {
        auto p = analysis::weightProfileFor(presentation.previousProfile);
        if (!p) return usage<Json>("previous", "unknown genre weight profile '" + presentation.previousProfile + "'");
        previous = profileObjectives(p.value());
        if (previous->empty()) return usage<Json>("previous", "the profile '" + p.value().name + "' has no weight above 0");
        previousSource = "profile";
        previousName = p.value().name;
    }
    std::vector<analysis::RankCandidate> rc;
    for (const auto& [id, c] : candidates) rc.push_back({id, analysis::computeSymbolicMetrics(c)});
    auto sel = analysis::selectCandidates(rc, o);
    if (!sel) return sel.error();
    auto ranking = Json::parse(analysis::selectionJson(sel.value(), o));
    if (!ranking.ok()) return Result<Json>::fail("lab.rank", "the selection report is not valid JSON");
    Json missing = Json::array();
    for (const auto& s : sel.value().order)
        if (!s.unknownObjectives.empty()) {
            Json m = Json::object();
            m["id"] = s.id;
            Json ids = Json::array();
            for (const auto& u : s.unknownObjectives) ids.push(u);
            m["objectives"] = ids;
            missing.push(m);
        }
    Json ids = Json::array();
    for (const auto& c : candidates) ids.push(c.first);
    Json j = Json::object();
    j["ranker"] = analysis::rankerName(kind.value());
    j["objectives"] = objectivesJson(o.ranking.objectives);
    j["candidates"] = ids;
    j["ranking"] = ranking.value();
    j["missing_objectives"] = missing;
    if (!profile && !previous) return j;  // unchanged report without the MG-1551 options

    Json summary = Json::array();
    if (profile) {
        Json wp = Json::object();
        wp["name"] = profile->name;
        wp["version"] = analysis::profileVersion(*profile);
        wp["label"] = std::string(kWeightProfileLabel);
        Json ws = Json::array();
        for (const auto& [metric, w] : profile->weights) {
            Json x = Json::object();
            x["metric"] = metric;
            x["weight"] = w;
            ws.push(x);
        }
        wp["weights"] = ws;
        j["weight_profile"] = wp;
        summary.push("ranked with the genre weight profile \"" + profile->name + "\" (" + kWeightProfileLabel + ")");
        for (const auto& [metric, w] : profile->weights) summary.push("weight " + metric + " = " + weightText(w));
    }
    if (previous) {
        std::vector<std::string> current;
        for (const auto& s : sel.value().order) current.push_back(s.id);
        analysis::SelectionOptions po = o;
        po.ranking.objectives = *previous;
        auto before = analysis::selectCandidates(rc, po);
        if (!before) return before.error();
        std::vector<std::string> earlier;
        for (const auto& s : before.value().order) earlier.push_back(s.id);
        Json pv = Json::object();
        pv["source"] = previousSource;
        if (!previousName.empty()) pv["name"] = previousName;
        pv["objectives"] = objectivesJson(*previous);
        Json po_ = Json::array();
        for (const auto& id : earlier) po_.push(id);
        pv["order"] = po_;
        j["previous"] = pv;
        Json co = Json::array();
        for (const auto& id : current) co.push(id);
        j["current_order"] = co;
        Json rev = Json::array();
        const auto reversals = analysis::rankReversals(earlier, current);
        for (const auto& r : reversals) {
            Json x = Json::object();
            x["a"] = r.a;
            x["b"] = r.b;
            Json p = Json::array();
            p.push(r.previousA);
            p.push(r.previousB);
            Json c = Json::array();
            c.push(r.currentA);
            c.push(r.currentB);
            x["previous"] = p;
            x["current"] = c;
            rev.push(x);
        }
        j["rank_reversals"] = rev;
        if (reversals.empty()) {
            summary.push("no pair changed order");
        } else {
            summary.push(std::to_string(reversals.size()) + " pair(s) changed order:");
            for (const auto& r : reversals)
                summary.push(r.a + " and " + r.b + " swapped (was " + std::to_string(r.previousA) + ", " + std::to_string(r.previousB) +
                             "; now " + std::to_string(r.currentA) + ", " + std::to_string(r.currentB) + ")");
        }
    }
    if (profile) {  // MG-2310: name each candidate whose song records another GENRE (advice only)
        const std::string want = profileGenre(profile->name);
        std::size_t warned = 0;
        for (const auto& [id, c] : candidates) {
            const auto g = c.metadata.find("mgl.genre");
            if (g == c.metadata.end() || g->second.empty() || normaliseGenre(g->second) == want) continue;
            summary.push("warning: " + id + " records GENRE " + g->second + ", but the weight profile is \"" + profile->name +
                         "\" (its weights may not fit this genre)");
            ++warned;
        }
        if (warned > 0)
            summary.push(std::to_string(warned) + " of " + std::to_string(candidates.size()) + " candidates record a GENRE other than the profile's");
    }
    j["summary"] = summary;
    return j;
}

Result<Json> criticAblation(const Composition& song, std::uint64_t seed, int budget, int seeds) {
    if (budget < 1 || budget > 100000) return usage<Json>("budget", "--budget must be 1..100000");
    if (seeds < 1 || seeds > 64) return usage<Json>("seeds", "--seeds must be 1..64");
    evo::CriticSearchConfig cfg;
    cfg.budget = budget;
    cfg.seeds.clear();
    for (int i = 0; i < seeds; ++i) cfg.seeds.push_back(seed + static_cast<std::uint64_t>(i));
    cfg.fitnessLabel = "mean of the MG-286 conformance metrics (bench::fitnessMetrics)";
    auto r = evo::runCriticAblation(song, evo::offlineCritique(song), cfg, fitness());
    if (!r) return r.error();
    Json j = Json::object();
    j["ablation"] = evo::ablationToJson(r.value());
    Json m = Json::object();
    m["seed"] = static_cast<std::int64_t>(seed);
    m["seeds"] = seeds;
    m["budget"] = budget;
    m["critique"] = "offline";
    m["catalog_version"] = evo::kMutationCatalogVersion;
    m["early_notes"] = kEarlyNotesRule;  // MG-5404
    j["manifest"] = m;
    return j;
}

Result<Json> critiqueLoop(const mgl::Project& project, const std::string& mode, std::uint64_t seed, int rounds, int budget) {
    return critiqueLoop(project, mode, seed, rounds, budget, RefineSource{});
}

Result<Json> critiqueLoop(const mgl::Project& project, const std::string& mode, std::uint64_t seed, int rounds, int budget,
                          const RefineSource& source) {
    if (mode != "loop" && mode != "a1") return usage<Json>("mode", "unknown mode '" + mode + "' (loop, a1)");
    Json j = Json::object();
    j["mode"] = mode;
    j["seed"] = static_cast<std::int64_t>(seed);
    if (mode == "a1") {
        if (budget < 1 || budget > 100000) return usage<Json>("budget", "--budget must be 1..100000");
        const Composition& c = project.score;
        auto run = evo::critiqueGuidedSearch(c, evo::critiqueToOperators(evo::offlineCritique(c), c), budget, seed, fitness());
        if (!run) return run.error();
        j["budget"] = budget;
        j["catalog_version"] = evo::kMutationCatalogVersion;
        Json refinement = searchRunJson(run.value());
        refinement["early_notes"] = kEarlyNotesRule;  // MG-5404: the rule of its targets
        j["refinement"] = std::move(refinement);
        // MG-1551: how many notes the refine really changed; a zero-change refine offers to regenerate instead.
        auto diff = orch::diffNotes(c, run.value().best, "song", "refined");
        if (!diff) return diff.error();
        const auto& d = diff.value();
        const std::int64_t total = static_cast<std::int64_t>(d.added + d.removed + d.changed);
        Json cn = Json::object();
        cn["added"] = static_cast<std::int64_t>(d.added);
        cn["removed"] = static_cast<std::int64_t>(d.removed);
        cn["changed"] = static_cast<std::int64_t>(d.changed);
        cn["total"] = total;
        j["changed_notes"] = cn;
        Json summary = Json::array();
        if (total == 0) {
            const std::string song = source.songPath.empty() ? std::string("FILE") : source.songPath;
            Json offer = Json::object();
            offer["message"] = "the refine changed no note; regenerate the song instead";
            offer["command"] = "studio lab critique-loop --song " + song + " --mode a1 --compile-seed " +
                               std::to_string(source.compileSeed + 1) + " --seed " + std::to_string(seed);
            j["regenerate_offer"] = offer;
            summary.push("the refine changed no note (accepted proposals: " + std::to_string(run.value().accepted) + ")");
            summary.push("regenerate instead: " + offer["command"].asString());
        } else {
            summary.push("the refine changed " + std::to_string(total) + " notes (" + std::to_string(d.added) + " added, " +
                         std::to_string(d.removed) + " removed, " + std::to_string(d.changed) + " changed)");
        }
        j["summary"] = summary;
        return j;
    }
    if (rounds < 1 || rounds > orch::kMaxIterationRounds) return usage<Json>("rounds", "--rounds must be 1..8");
    auto st = orch::CompositionState::create(project);
    if (!st.ok()) return Result<Json>::fail("lab.loop", "the song cannot open a composition state: " + st.error.message);
    orch::IterationOptions o;
    o.maxRounds = rounds;
    o.seed = seed;
    o.provider = nullptr;
    const auto r = orch::iterateCritique(*st.state->current(), o);
    if (!r.ok()) return Result<Json>::fail("orch.iter.bad_request", r.error);
    j["rounds"] = rounds;
    j["iteration"] = orch::iterationResultToJson(r);
    return j;
}

Result<Json> qd(const Composition& song, const std::string& method, int evaluations, std::uint64_t seed,
                const std::vector<analysis::ScreenSource>& references, evo::ReferencePolicy policy) {
    auto m = evo::diversityMethodFromName(method);
    if (!m) return usage<Json>("method", "unknown method '" + method + "' (quality_diversity, novelty, crowding)");
    if (evaluations < 1 || evaluations > 100000) return usage<Json>("evaluations", "--evaluations must be 1..100000");
    evo::DiversityConfig cfg;
    cfg.method = m.value();
    cfg.evaluations = evaluations;
    cfg.seed = seed;
    cfg.gridLow = {0.0, 0.0};
    cfg.gridHigh = {1.0, 1.0};
    cfg.gridBins = {4, 4};
    evo::CompositionSearchOptions opt;
    opt.references = references;  // MG-1245
    opt.referencePolicy = policy;
    auto r = evo::diversitySearchCompositions(song, cfg, fitness(), opt);
    if (!r) return r.error();
    Json finalSet = Json::array();
    for (const auto& ind : r.value().finalSet) {
        Json x = Json::object();
        x["id"] = ind.id;
        x["parent"] = ind.parent;
        x["fitness"] = round6(ind.fitness);
        Json d = Json::array();
        for (double v : ind.descriptor) d.push(round6(v));
        x["descriptor"] = d;
        finalSet.push(x);
    }
    Json j = Json::object();
    j["method"] = evo::diversityMethodName(m.value());
    j["evaluations"] = evaluations;
    j["seed"] = static_cast<std::int64_t>(seed);
    j["catalog_version"] = evo::kMutationCatalogVersion;
    Json desc = Json::array();
    for (const auto& id : opt.descriptorMetrics) desc.push(id);
    j["descriptor_metrics"] = desc;
    j["report"] = r.value().report.toJson();
    j["final_set"] = finalSet;
    return j;
}

Result<Json> retry(const Json& script, int automaticAttempts, int maxAttempts) {
    using R = Result<Json>;
    ws::RetryLimits limits{automaticAttempts, maxAttempts};
    if (auto s = ws::validateRetryLimits(limits); !s) return s.error();
    if (!script.isObject() || script["format"].asString() != "mg.mock_script" || !script["version"].isInt() || script["version"].asInt() != 1)
        return R::fail("lab.script", "expected {\"format\":\"mg.mock_script\",\"version\":1,\"replies\":{...},\"faults\"?:{...}}");
    auto replies = ai::authoredRepliesFromJson(script["replies"]);
    if (!replies) return R::fail("lab.script", "replies: " + replies.error().message);
    if (replies.value().empty()) return R::fail("lab.script", "at least one authored reply is needed");
    ai::FaultSchedule schedule;
    schedule.id = "none";
    if (script.contains("faults")) {
        auto s = ai::faultScheduleFromJson(script["faults"]);
        if (!s) return R::fail("lab.script", "faults: " + s.error().message);
        schedule = std::move(s).take();
    }
    const std::string scheduleId = schedule.id;
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    const auto replyCount = replies.value().size();
    auto inner = std::make_unique<ai::ScriptedModelProvider>("lab-retry-mock", caps, std::move(replies).take());
    ai::FaultInjectionProvider provider(std::move(inner), std::move(schedule));

    // An in-memory workspace with one session and one task: the journal and policy need them; nothing is printed of it.
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "lab retry");
    if (!svc) return svc.error();
    ws::IdGenerator& g = ws::processIdGenerator();
    auto head = svc.value().snapshot("main");
    if (!head) return head.error();
    auto txr = store.write();
    if (!txr) return txr.error();
    auto tx = std::move(txr).take();
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord session{g.next<ws::IdKind::Session>().value(), head.value().branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                       ws::SessionStatus::Active, t, t};
    ws::TaskRecord task;
    task.id = g.next<ws::IdKind::Task>().value();
    task.session = session.id;
    task.role = "lab";
    task.baseRevision = head.value().revision.id;
    task.providerProfile = "prof_mock_lab";
    task.createdAt = task.updatedAt = t;
    if (auto s = tx->insertSession(session); !s) return s.error();
    if (auto s = tx->insertTask(task); !s) return s.error();
    if (auto s = tx->commit(); !s) return s.error();

    ws::RequestJournal journal(store);
    ws::RetryPolicy policy(journal, limits);
    ai::StructuredRequest request;
    request.system = "lab retry runner (offline mock)";
    request.turns.push_back({"user", "ping", {}, {}});
    ws::IntentInput first;
    first.task = task.id;
    first.reserveMicros = 0;
    first.billable = false;
    first.requestDigest = sha256Hex(request.system + "\n" + request.turns.front().text);
    auto run = ws::runWithRetryPolicy(policy, provider, request, first);
    if (!run) return run.error();
    Json steps = Json::array();
    for (const auto& s : run.value().steps) {
        Json x = Json::object();
        x["attempt_number"] = s.attemptNumber;
        x["failure_class"] = std::string(ws::failureClassName(s.classification.cls));
        x["proven_unsent"] = s.classification.provenUnsent;
        x["action"] = std::string(ws::retryActionName(s.action));
        x["explanation"] = s.explanation;
        steps.push(x);
    }
    std::string outcome = "failed";
    if (run.value().succeeded) outcome = "succeeded";
    else if (run.value().stoppedBy) outcome = "stopped";
    else if (!run.value().steps.empty() && run.value().steps.back().action == ws::RetryAction::Exhausted) outcome = "exhausted";
    else if (!run.value().steps.empty() && run.value().steps.back().action == ws::RetryAction::Pause) outcome = "paused";
    Json lim = Json::object();
    lim["automatic_attempts"] = limits.automaticAttempts;
    lim["max_attempts"] = limits.maxAttempts;
    Json j = Json::object();
    j["outcome"] = outcome;
    j["requests_sent"] = run.value().requestsSent;
    j["attempts"] = static_cast<std::uint64_t>(run.value().attempts.size());
    j["steps"] = steps;
    j["limits"] = lim;
    j["fault_schedule"] = scheduleId;
    j["authored_replies"] = static_cast<std::uint64_t>(replyCount);
    j["provider"] = "lab-retry-mock";
    j["is_mock"] = true;
    j["cost_usd"] = 0;
    return j;
}

}  // namespace mg::labcmd
