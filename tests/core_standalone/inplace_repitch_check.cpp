// MG-3645 in-place re-pitch mode for the vl_*, search_*, expect_* and adapter-less motif_* ops. Qt-free, offline,
// synthetic lanes and the committed synthetic chart tests/fixtures/chart/funk-002.mgchart only.
// Usage: inplace_repitch_check fields | replay | chart_morph CHART_DIR | params CHART_DIR | policy_noop CHART_DIR | clavinet_noops
//   fields          every op on a four-voice chord lane and a single-note line lane (catalogue fixture context, seeds
//                   1..3): count, order, onsets and velocities equal; durations only shortened (overlap trims); every
//                   pitch in key; no same-pitch overlap; a refusal is edit.repitch. vl_register_aware and
//                   vl_spacing_targets change at least one pitch on both lanes.
//   replay          per op, the combined fingerprint over both lanes and seeds 1..3, run twice, equals the pinned value.
//   chart_morph     chart-morph on the funk fixture: CLAV (Verse 1) and ORGAN (Refrain 1); every op is accepted or
//                   refuses edit.repitch; accepted runs keep count, onsets and velocities, durations change only as
//                   reported trims, pitches stay in key; the two vl ops change at least one pitch on both lanes.
//   params          Music's T1-T4: every parameter of every op at its default reproduces the no-parameter answer (3
//                   seeds, repeated); min, max and an interior value are accepted with the in-place invariants or
//                   refused edit.repitch; parameters that change no pitch on the fixtures are listed; out-of-range,
//                   unknown and non-number parameters are named refusals.
//   policy_noop     policy-only mode (input_policy with no strategy, and with strength 0): transpose +2 moves every
//                   pitch by 2 and nothing else; silence over the whole section omits every note; both repeat
//                   byte-identically. A morph with no effect reports no_op (op, code, reason): comp_block on a lane
//                   whose attacks miss its pattern, and an input_policy silence window that contains no note.
//   clavinet_noops  ot_register_partition and comp_block on a synthetic clavinet lane (short single-note stabs on
//                   sixteenth positions): prints the fields each changes (MG-3645 AC-4).
#include "mg_test_main.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/inplace_repitch.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/performance_edit.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;
using namespace mg::gen;

int failures = 0;
void fail(const std::string& what) {
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

StrategyInput sectionInput(const std::string& id) {
    auto in = catalogFixtureInput(GeneratorRegistry::builtin().info(id).value());
    in.startBar = 0;
    in.bars = 8;
    return in;
}

std::vector<Note> chordLane(const Context& ctx) {
    std::vector<Note> v;
    const int voicings[4][4] = {{50, 57, 62, 65}, {46, 53, 58, 62}, {53, 57, 60, 65}, {48, 55, 60, 64}};
    StableId id = 1;
    for (int b = 0; b < 8; ++b)
        for (int h = 0; h < 2; ++h)
            for (int p : voicings[b % 4]) v.push_back({id++, ctx.barTick(b) + h * 960, 900, p, 80 + h * 10});
    return v;
}

std::vector<Note> lineLane(const Context& ctx) {
    std::vector<Note> v;
    const int line[] = {62, 65, 69, 67, 65, 64, 62, 60, 58, 60, 62, 64, 65, 67, 69, 70};
    StableId id = 1;
    for (int b = 0; b < 8; ++b)
        for (int i = 0; i < 4; ++i) v.push_back({id++, ctx.barTick(b) + i * 480, 400, line[(b * 4 + i) % 16], 70 + 5 * i});
    return v;
}

bool inKey(const Context& ctx, int pitch) { return theory::inScale(pitch, ctx.key.tonic, ctx.scale()); }

// Checks the in-place rule between input and output; returns the number of pitches changed (-1 on a violation).
int compare(const std::string& tag, const Context& ctx, const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) { fail(tag + ": note count changed"); return -1; }
    int changed = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].id != b[i].id || a[i].start != b[i].start || a[i].velocity != b[i].velocity || b[i].duration > a[i].duration || b[i].duration < 1) {
            fail(tag + ": note " + std::to_string(i + 1) + " changed a field other than pitch or a trim");
            return -1;
        }
        if (a[i].pitch != b[i].pitch) {
            ++changed;
            if (!inKey(ctx, b[i].pitch)) fail(tag + ": pitch " + std::to_string(b[i].pitch) + " out of key");
        }
    }
    for (std::size_t i = 0; i < b.size(); ++i)
        for (std::size_t j = 0; j < b.size(); ++j)
            if (i != j && b[i].pitch == b[j].pitch && b[i].start <= b[j].start && b[j].start < b[i].end() && (b[i].start < b[j].start || i < j)) {
                fail(tag + ": same-pitch overlap at tick " + std::to_string(b[j].start));
                return -1;
            }
    return changed;
}

int compareGroups(const std::string& tag, const Context& ctx, const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) { fail(tag + ": note count changed"); return -1; }
    std::map<Tick, std::vector<const Note*>> ga, gb;
    for (const auto& n : a) ga[n.start].push_back(&n);
    for (const auto& n : b) gb[n.start].push_back(&n);
    int changed = 0;
    for (const auto& [t, xs] : ga) {
        const auto it = gb.find(t);
        if (it == gb.end() || it->second.size() != xs.size()) { fail(tag + ": onsets changed at tick " + std::to_string(t)); return -1; }
        std::vector<int> va, vb, pa, pb;
        std::vector<Tick> da, db;
        for (auto* n : xs) { va.push_back(n->velocity); da.push_back(n->duration); pa.push_back(n->pitch); }
        for (auto* n : it->second) {
            vb.push_back(n->velocity); db.push_back(n->duration); pb.push_back(n->pitch);
            if (!inKey(ctx, n->pitch) && std::find(pa.begin(), pa.end(), n->pitch) == pa.end())
                fail(tag + ": pitch " + std::to_string(n->pitch) + " out of key at tick " + std::to_string(t));
        }
        for (auto* v : {&va, &vb, &pa, &pb}) std::stable_sort(v->begin(), v->end());
        std::stable_sort(da.begin(), da.end());
        std::stable_sort(db.begin(), db.end());
        if (va != vb) { fail(tag + ": velocities changed at tick " + std::to_string(t)); return -1; }
        for (std::size_t i = 0; i < da.size(); ++i)
            if (db[i] > da[i] || db[i] < 1) { fail(tag + ": duration grew at tick " + std::to_string(t)); return -1; }
        for (std::size_t i = 0; i < pa.size(); ++i) changed += pa[i] != pb[i];
    }
    for (std::size_t i = 0; i < b.size(); ++i)
        for (std::size_t j = 0; j < b.size(); ++j)
            if (i != j && b[i].pitch == b[j].pitch && b[i].start <= b[j].start && b[j].start < b[i].end() && (b[i].start < b[j].start || i < j)) {
                fail(tag + ": same-pitch overlap at tick " + std::to_string(b[j].start));
                return -1;
            }
    return changed;
}

bool mustChange(const std::string& id) { return id == "vl_register_aware" || id == "vl_spacing_targets"; }

int caseFields() {
    const auto& reg = GeneratorRegistry::builtin();
    int runs = 0, refusals = 0;
    for (const auto& id : repitchIds()) {
        if (!performanceEditor(id)) { fail(id + ": no existing-part adapter"); continue; }
        const auto in = sectionInput(id);
        for (const auto& [lane, notes] : {std::pair{std::string("chords"), chordLane(in.ctx)}, std::pair{std::string("line"), lineLane(in.ctx)}})
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                RandomStream rng(seed);
                const std::string tag = id + " " + lane + " seed " + std::to_string(seed);
                auto r = editPerformance(reg, id, notes, in, rng, nullptr);
                if (!r) {
                    if (r.error().code != "edit.repitch") fail(tag + ": refused " + r.error().code + " " + r.error().message);
                    else std::printf("%s: refused %s\n", tag.c_str(), r.error().message.c_str());
                    ++refusals;
                    if (mustChange(id)) fail(tag + ": must be accepted");
                    continue;
                }
                ++runs;
                const int changed = compare(tag, in.ctx, notes, r.value());
                if (changed == 0 && mustChange(id)) fail(tag + ": no pitch changed");
            }
    }
    std::printf("fields: %zu ops, %d runs, %d refusals, %d failures\n", repitchIds().size(), runs, refusals, failures);
    if (!failures) std::printf("inplace_repitch_check fields: OK\n");
    return failures ? 1 : 0;
}

std::string combined(const std::string& id) {
    const auto in = sectionInput(id);
    std::string s;
    for (const auto& notes : {chordLane(in.ctx), lineLane(in.ctx)})
        for (std::uint64_t seed = 1; seed <= 3; ++seed) {
            RandomStream rng(seed);
            auto r = editPerformance(GeneratorRegistry::builtin(), id, notes, in, rng, nullptr);
            s += r ? catalogFingerprint(r.value()) : r.error().code;
            s += ";";
        }
    return sha256Hex(s);
}

// Pinned combined fingerprints (first 16 hex digits), in repitchIds() order.
const std::map<std::string, std::string>& pinned() {
    static const std::map<std::string, std::string> m{
        {"expect_controlled_surprise", "931ad9fedf874b86"},
        {"expect_implication_realization", "381f2646a40cd29e"},
        {"expect_leap_compensation", "b599aa4113439351"},
        {"expect_phrase_arch", "7210663741d8876d"},
        {"expect_repetition_avoidance", "10c57733e27760a3"},
        {"motif_fragmentation", "15727a2fe37f3325"},
        {"motif_interpolation", "ba64a88900c3b566"},
        {"motif_interval_contraction", "519ffc0fd2b43eb9"},
        {"motif_interval_expansion", "bbf0729cec4539ff"},
        {"motif_inversion_answer", "86dd268e623e7ac8"},
        {"motif_pitch_rotation", "1dab7724762ec5ab"},
        {"motif_recombination", "72d5008adab1ee80"},
        {"motif_repetition", "4723ce85087bba6c"},
        {"motif_retrograde_answer", "650d258f3b89f866"},
        {"motif_sequence_down", "f8d9d534fe48c482"},
        {"motif_sequence_up", "f21e09e90f8551ee"},
        {"search_bidirectional_phrase", "5ec801b86aa15535"},
        {"search_cadence_target", "4ea2668f3030cf87"},
        {"search_dp_smooth", "3f16d76c278bc2a7"},
        {"search_exact_endpoint", "d0015d71ad5db526"},
        {"search_forward_check", "7723806913bea5e9"},
        {"search_interval_budget", "b5b974ad0ea7e0ed"},
        {"search_rhythm_conditioned", "6a797756ab229365"},
        {"vl_assignment_motion", "0e5445b018d257f9"},
        {"vl_common_tone", "391c9cf4d8b14fe6"},
        {"vl_contrary_outer", "305f8a1f310e620e"},
        {"vl_register_aware", "c7a8cc37d2d27a5d"},
        {"vl_shortest_path", "7fb1780bb215d2ff"},
        {"vl_spacing_targets", "fef440054ff8da7a"}};
    return m;
}

int caseReplay() {
    for (const auto& id : repitchIds()) {
        const auto a = combined(id), b = combined(id);
        std::printf("replay %s %s\n", id.c_str(), a.substr(0, 16).c_str());
        if (a != b) fail(id + ": two runs differ");
        const auto it = pinned().find(id);
        if (it == pinned().end() || it->second != a.substr(0, 16)) fail(id + ": differs from the pinned fingerprint");
    }
    if (!failures) std::printf("inplace_repitch_check replay: OK\n");
    return failures ? 1 : 0;
}

std::vector<Note> notesOf(const Json& request) {
    std::vector<Note> v;
    StableId id = 1;
    for (const auto& n : request["notes"].asArray())
        v.push_back({id++, n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
    return v;
}

int caseChartMorph(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) { fail("fixture unreadable"); return 1; }
    Context key;  // A mixolydian, as the chart declares (KEY A B C# D E F# G)
    key.key = {9, "mixolydian"};
    int accepted = 0, refused = 0;
    for (const auto& [lane, section] : {std::pair{std::string("CLAV"), 2}, std::pair{std::string("ORGAN"), 3}}) {
        Json query = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", lane}, {"section", section}, {"boundary_policy", "preserve"}};
        auto part = chart::extractChart(query);
        if (!part) { fail(lane + ": extract " + part.error().message); continue; }
        auto request = part.value()["request"];
        request["source"] = source.value();
        const auto before = notesOf(request);
        for (const auto& id : repitchIds()) {
            auto morph = request;
            morph["morph"] = JsonObject{{"strategy", id}, {"seed", 1}};
            const std::string tag = lane + " " + id;
            auto r = chart::morphChart(morph);
            if (!r) {
                if (r.error().code != "edit.repitch") fail(tag + ": refused " + r.error().code + " " + r.error().message);
                else std::printf("%s: refused %s\n", tag.c_str(), r.error().message.c_str());
                ++refused;
                if (mustChange(id)) fail(tag + ": must be accepted");
                continue;
            }
            ++accepted;
            auto again = query;
            again["source"] = r.value()["source"];
            auto after = chart::extractChart(again);
            if (!after) { fail(tag + ": re-extract " + after.error().message); continue; }
            auto out = notesOf(after.value()["request"]);
            // The chart lists simultaneous notes by pitch, so compare per onset: the same count and velocities,
            // durations only shortened (reported trims), pitches in key, no same-pitch overlap.
            const int changed = compareGroups(tag, key, before, out);
            int trims = static_cast<int>(r.value()["repitch_trims"].size());
            // MG-3649 FR-006: the trace of this morph names exactly the notes of the two lists, with their reason.
            for (const auto& [kind, list, reason] : {std::array<std::string, 3>{"trimmed", "repitch_trims", "same_pitch_trim"},
                                                     std::array<std::string, 3>{"reverted", "repitch_reverted", "locked_overlap"}}) {
                std::set<std::int64_t> listed, traced;
                for (const auto& x : r.value()[list].asArray()) listed.insert(x["index"].asInt());
                for (const auto& o : r.value()["edit_trace"]["occurrences"].asArray())
                    if (o["kind"].asString() == kind) {
                        traced.insert(o["ids"]["scope_index"].asInt());
                        if (o["reason"].asString() != reason) fail(tag + ": the trace gives a " + kind + " note the reason " + o["reason"].dump());
                    }
                if (listed != traced) fail(tag + ": the trace and " + list + " name different notes");
            }
            if (changed == 0 && mustChange(id)) fail(tag + ": no pitch changed");
            if (mustChange(id)) std::printf("%s: %d pitches changed, %d trims\n", tag.c_str(), changed, trims);
        }
    }
    // FR-012: indices keep every other note unchanged; an input policy combines with the re-pitch.
    {
        Json q = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "CLAV"}, {"section", 2}, {"boundary_policy", "preserve"}};
        auto part = chart::extractChart(q);
        if (!part) fail("indices: extract");
        else {
            auto m = part.value()["request"];
            m["source"] = source.value();
            m["morph"] = JsonObject{{"strategy", "vl_register_aware"}, {"seed", 1}, {"indices", Json::parse("[1,2,3]").value()}};
            auto r = chart::morphChart(m);
            if (!r) fail("indices: refused " + r.error().message);
            else
                for (const auto& c : r.value()["event_changes"].asArray())
                    if (c["index"].asInt() > 3) fail("indices: note " + std::to_string(c["index"].asInt()) + " outside the selection changed");
            m["morph"] = JsonObject{{"strategy", "vl_register_aware"}, {"seed", 1}, {"input_policy", JsonObject{{"transpose", 2}}}};
            auto p2 = chart::morphChart(m);
            if (!p2) fail("input_policy: refused " + p2.error().message);
            else if (p2.value()["event_changes"].size() == 0) fail("input_policy: nothing changed");
            else std::printf("chart_morph: indices and input_policy combine (%zu changes)\n", p2.value()["event_changes"].size());
        }
    }
    std::printf("chart_morph: %d accepted, %d refused, %d failures\n", accepted, refused, failures);
    if (!failures) std::printf("inplace_repitch_check chart_morph: OK\n");
    return failures ? 1 : 0;
}

int casePolicyNoop(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) { fail("fixture unreadable"); return 1; }
    Json query = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "BASS"}, {"section", 3}, {"boundary_policy", "preserve"}};
    auto part = chart::extractChart(query);
    if (!part) { fail("extract " + part.error().message); return 1; }
    auto request = part.value()["request"];
    request["source"] = source.value();
    const auto before = request["notes"];
    auto readBack = [&](const Json& result) {
        auto again = query;
        again["source"] = result["source"];
        auto after = chart::extractChart(again);
        return after ? after.value()["request"]["notes"] : Json();
    };
    // Policy-only transpose, without a strategy and with strength 0 next to a strategy.
    for (int variant = 0; variant < 2; ++variant) {
        auto m = request;
        m["morph"] = JsonObject{{"input_policy", JsonObject{{"transpose", 2}}}};
        if (variant == 1) {
            m["morph"]["strategy"] = "vl_register_aware";
            m["morph"]["seed"] = 1;
            m["morph"]["strength"] = 0;
        }
        auto r = chart::morphChart(m);
        auto r2 = chart::morphChart(m);
        const std::string tag = variant ? "strength 0" : "policy only";
        if (!r) { fail(tag + ": refused " + r.error().code + " " + r.error().message); continue; }
        if (!r2 || r2.value().dump() != r.value().dump()) fail(tag + ": not repeatable");
        if (!r.value().contains("source_sha256")) fail(tag + ": no source_sha256 for approval");
        const auto after = readBack(r.value());
        if (!after.isArray() || after.size() != before.size()) { fail(tag + ": note count changed"); continue; }
        for (std::size_t i = 0; i < before.size(); ++i) {
            const auto& a = before.asArray()[i];
            const auto& b = after.asArray()[i];
            if (b["pitch"].asInt() != a["pitch"].asInt() + 2 || b["start"].asInt() != a["start"].asInt() ||
                b["duration"].asInt() != a["duration"].asInt() || b["velocity"].asInt() != a["velocity"].asInt())
                fail(tag + ": note " + std::to_string(i + 1) + " is not the policy's transpose alone");
        }
        std::printf("policy_noop %s: %zu notes transposed by 2\n", tag.c_str(), before.size());
    }
    // No-op reports.
    {
        auto m = request;
        m["morph"] = JsonObject{{"input_policy", JsonObject{{"silence", Json::parse("[[0,1]]").value()}}}};
        auto r = chart::morphChart(m);
        if (!r) fail("empty silence: refused " + r.error().code + " " + r.error().message);
        else if (!r.value().contains("no_op") || r.value()["no_op"]["code"].asString() != "no_matching_notes")
            fail("empty silence: no no_op report");
        else std::printf("policy_noop: %s\n", r.value()["no_op"]["message"].asString().c_str());
    }
    {
        auto m = request;
        m["morph"] = JsonObject{{"strategy", "comp_block"}, {"seed", 1}};
        auto r = chart::morphChart(m);
        if (!r) std::printf("policy_noop: comp_block refused %s\n", r.error().code.c_str());
        else if (r.value()["event_changes"].size() == 0 && !r.value().contains("no_op")) fail("comp_block: unchanged without a no_op report");
        else if (r.value().contains("no_op")) std::printf("policy_noop: %s (%s)\n", r.value()["no_op"]["message"].asString().c_str(),
                                                          r.value()["no_op"]["reason"].asString().c_str());
        else std::printf("policy_noop: comp_block changed %zu notes on BASS\n", r.value()["event_changes"].size());
    }
    if (!failures) std::printf("inplace_repitch_check policy_noop: OK\n");
    return failures ? 1 : 0;
}

// Music's acceptance tests T1-T4 (R7 part b §3) on the synthetic funk chart: CLAV (section 2) and ORGAN (section 3).
int caseParams(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) { fail("fixture unreadable"); return 1; }
    Context key;
    key.key = {9, "mixolydian"};
    std::vector<std::pair<std::string, Json>> scopes;
    for (const auto& [lane, section] : {std::pair{std::string("CLAV"), 2}, std::pair{std::string("ORGAN"), 3}}) {
        Json q = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", lane}, {"section", section}, {"boundary_policy", "preserve"}};
        auto part = chart::extractChart(q);
        if (!part) { fail(lane + ": extract"); return 1; }
        auto r = part.value()["request"];
        r["source"] = source.value();
        scopes.emplace_back(lane, r);
    }
    auto run = [&](const Json& request, const std::string& id, int seed, const Json* params) {
        auto m = request;
        m["morph"] = JsonObject{{"strategy", id}, {"seed", seed}};
        if (params) m["morph"]["params"] = *params;
        return chart::morphChart(m);
    };
    auto pitches = [](const Json& result) {
        std::string fp;
        for (const auto& c : result["event_changes"].asArray()) fp += std::to_string(c["index"].asInt()) + ":" + std::to_string(c["pitch"].asInt()) + ";";
        return fp;
    };
    const auto& reg = GeneratorRegistry::builtin();
    int t1 = 0, t2changed = 0, t2inert = 0, t4 = 0;
    for (const auto& id : repitchIds()) {
        const auto info = reg.info(id).value();
        for (const auto& p : info.params) {
            bool sensitive = false;
            for (const auto& [lane, request] : scopes) {
                const std::string tag = id + "." + p.name + " " + lane;
                // T2: the default reproduces the no-parameter bytes, in 3 same-seed repeats.
                for (int seed = 1; seed <= 3; ++seed) {
                    const auto plain = run(request, id, seed, nullptr);
                    const Json defParams = JsonObject{{p.name, p.def}};
                    const auto a = run(request, id, seed, &defParams), b = run(request, id, seed, &defParams);
                    if (static_cast<bool>(plain) != static_cast<bool>(a) || (plain && a.value().dump() != plain.value().dump()))
                        fail(tag + " seed " + std::to_string(seed) + ": the default differs from no parameter");
                    if (static_cast<bool>(a) != static_cast<bool>(b) || (a && a.value().dump() != b.value().dump()))
                        fail(tag + " seed " + std::to_string(seed) + ": repeat differs");
                }
                // T1 and T2: min, max and an interior value; accepted (T3 invariants) or a named refusal.
                const auto base = run(request, id, 1, nullptr);
                double interior = p.min + (p.max - p.min) / 2;
                if (p.integer) interior = std::round(interior);
                for (double v : {p.min, p.max, interior}) {
                    const Json params = JsonObject{{p.name, v}};
                    const auto r = run(request, id, 1, &params);
                    ++t1;
                    if (!r) {
                        if (r.error().code != "edit.repitch") fail(tag + "=" + std::to_string(v) + ": refused " + r.error().code);
                        continue;
                    }
                    auto again = JsonObject{{"source", r.value()["source"]}, {"dialect", "funk"}, {"lane", lane},
                                            {"section", lane == "CLAV" ? 2 : 3}, {"boundary_policy", "preserve"}};
                    auto after = chart::extractChart(again);
                    if (!after) { fail(tag + ": re-extract"); continue; }
                    compareGroups(tag + "=" + std::to_string(v), key, notesOf(request), notesOf(after.value()["request"]));
                    if (base && pitches(r.value()) != pitches(base.value())) sensitive = true;
                }
            }
            if (sensitive) ++t2changed;
            else {
                ++t2inert;
                std::printf("params: %s.%s changes no pitch on the CLAV and ORGAN fixture sections (seed 1)\n", id.c_str(), p.name.c_str());
            }
            // T4: out of range, and a fraction of an integer parameter, are named refusals.
            const Json high = JsonObject{{p.name, p.max + 1}};
            const auto r = run(scopes.front().second, id, 1, &high);
            ++t4;
            if (r || r.error().code != "params.range") fail(id + "." + p.name + ": out of range not refused by name");
        }
        const Json unknown = JsonObject{{"zz_unknown", 1}};
        const auto r = run(scopes.front().second, id, 1, &unknown);
        ++t4;
        if (r || r.error().code != "params.unknown") fail(id + ": unknown parameter not refused by name");
        const Json text = JsonObject{{info.params.empty() ? "zz" : info.params.front().name, "x"}};
        const auto r2 = run(scopes.front().second, id, 1, &text);
        if (r2) fail(id + ": a non-number parameter was accepted");
    }
    // T4 (Music P7): params without a strategy have their own code; rg_hemiola's variant is a whole number, so a
    // fraction is a range refusal, while the default (0, or no parameter) keeps its bytes.
    {
        auto m = scopes.front().second;
        m["morph"] = JsonObject{{"params", JsonObject{{"variant", 1}}}};
        const auto r = chart::morphChart(m);
        ++t4;
        if (r || r.error().code != "chart.morph.params_strategy" || r.error().message != "params require a strategy")
            fail("params without a strategy not refused as chart.morph.params_strategy");
        m["morph"] = JsonObject{{"policy", "humanize"}, {"params", JsonObject{{"variant", 1}}}};
        const auto p2 = chart::morphChart(m);
        if (p2 || p2.error().code != "chart.morph.params_strategy") fail("policy-only params not refused as chart.morph.params_strategy");
        const auto spec = reg.info("rg_hemiola").value().params;
        if (spec.size() != 1 || spec.front().name != "variant" || !spec.front().integer || spec.front().min != 0 || spec.front().max != 2)
            fail("rg_hemiola.variant is not an integer 0..2 parameter");
        for (const auto& [lane, request] : scopes) {
            const Json half = JsonObject{{"variant", 0.5}}, zero = JsonObject{{"variant", 0}};
            const auto f = run(request, "rg_hemiola", 1, &half);
            ++t4;
            if (f || f.error().code != "params.integer") fail("rg_hemiola variant 0.5 " + lane + ": not refused as params.integer");
            const auto plain = run(request, "rg_hemiola", 1, nullptr), def = run(request, "rg_hemiola", 1, &zero);
            if (static_cast<bool>(plain) != static_cast<bool>(def) || (plain && plain.value().dump() != def.value().dump()))
                fail("rg_hemiola " + lane + ": the default variant differs from no parameter");
        }
    }
    std::printf("params: %d runs, %d parameters change pitch, %d inert on the fixtures, %d refusal probes, %d failures\n", t1, t2changed,
                t2inert, t4, failures);
    if (!failures) std::printf("inplace_repitch_check params: OK\n");
    return failures ? 1 : 0;
}

int caseClavinet() {
    const auto& reg = GeneratorRegistry::builtin();
    auto in = sectionInput("ot_register_partition");
    in.bars = 4;
    std::vector<Note> clav;
    const int pitches[] = {58, 61, 63, 54, 66, 61};
    const Tick offsets[] = {14, 255, 362, 1013, 1453, 1564};  // sixteenth positions with small human offsets
    StableId id = 1;
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 6; ++i) clav.push_back({id++, in.ctx.barTick(b) + offsets[i], 54, pitches[i], 70 + 4 * i});
    for (const char* op : {"ot_register_partition", "comp_block"}) {
        RandomStream rng(1);
        auto r = editPerformance(reg, op, clav, in, rng, nullptr);
        if (!r) { std::printf("clavinet %s: refused %s\n", op, r.error().code.c_str()); continue; }
        int dur = 0, vel = 0, pit = 0, on = 0;
        for (std::size_t i = 0; i < clav.size(); ++i) {
            dur += r.value()[i].duration != clav[i].duration;
            vel += r.value()[i].velocity != clav[i].velocity;
            pit += r.value()[i].pitch != clav[i].pitch;
            on += r.value()[i].start != clav[i].start;
        }
        std::printf("clavinet %s: %zu notes, changed duration %d, velocity %d, pitch %d, onset %d\n", op, clav.size(), dur, vel, pit, on);
        // The measured cause (research.md R4): velocity only, so a pitch- and timing-based score cannot move.
        if (vel == 0 || dur != 0 || pit != 0 || on != 0) fail(std::string("clavinet ") + op + ": expected velocity-only edits");
    }
    if (!failures) std::printf("inplace_repitch_check clavinet_noops: OK\n");
    return failures ? 1 : 0;
}

int usage() {
    std::fprintf(stderr, "usage: inplace_repitch_check fields | replay | chart_morph CHART_DIR | params CHART_DIR | policy_noop CHART_DIR | clavinet_noops\n");
    return 2;
}
}  // namespace

MG_TEST_MAIN_ARGS(inplace_repitch_check, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "fields" && argc == 2) return caseFields();
    if (cmd == "replay" && argc == 2) return caseReplay();
    if (cmd == "chart_morph" && argc == 3) return caseChartMorph(argv[2]);
    if (cmd == "params" && argc == 3) return caseParams(argv[2]);
    if (cmd == "policy_noop" && argc == 3) return casePolicyNoop(argv[2]);
    if (cmd == "clavinet_noops" && argc == 2) return caseClavinet();
    return usage();
}
