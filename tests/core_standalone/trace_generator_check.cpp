// MG-3692: catalogue generator ids in the MG-3649 edit trace, on the committed synthetic chart
// tests/fixtures/chart/funk-002.mgchart. Qt-free, offline. Usage: trace_generator_check CHART_DIR
//   write    chart-write with every note declared (one generator directive, no `write`, every occurrence stamped,
//            removals included), partly declared (`write` kept for the rest), undeclared (no generator anywhere and the
//            same trace an editTrace call without generators gives), equal source and MIDI with and without a
//            declaration, and the refusals of the contract.
//   replace  chart-replace scope entry fully declared (no `replace` directive), a lane entry over two sections (each
//            section's trace stamps its own notes), and a refused declaration.
//   morph    a catalogue strategy (basis ran, its occurrences stamped), strategy plus explicit changes (only the
//            strategy's), input policy only and explicit changes only (no generator).
//   reader   the MG-3691 rule: a generator directive's op is the strategy id, never a non-generator op, and every
//            stamped occurrence names a generator directive.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/edit_trace.h"

namespace {
using namespace mg;

int failures = 0;
std::string dumpDir;  // optional second argument: write the planted write traces there (for a by-hand reader check)
void fail(const std::string& what) {
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

const std::set<std::string> kNonGenerator{"write", "replace", "changes", "policy", "input_policy"};

bool hasGenerator(const Json& trace) { return trace.dump().find("\"generator\"") != std::string::npos; }

// Every occurrence of a generator directive is stamped "strategy@version"; no other occurrence is. Returns the number
// of stamped occurrences.
int checkStamps(const std::string& tag, const Json& trace) {
    std::map<std::int64_t, std::string> gen;
    for (const auto& d : trace["directives"].asArray()) {
        const auto& g = d["generator"];
        if (!g.isObject()) {
            if (!kNonGenerator.count(d["op"].asString())) fail(tag + ": directive without generator has op " + d["op"].asString());
            continue;
        }
        if (d["op"].asString() != g["strategy"].asString() || kNonGenerator.count(d["op"].asString()))
            fail(tag + ": generator directive op " + d["op"].asString());
        if (g["catalogue_sha256"].asString() != gen::catalogueSha256(gen::GeneratorRegistry::builtin()))
            fail(tag + ": catalogue digest");
        auto info = gen::GeneratorRegistry::builtin().info(g["strategy"].asString());
        if (!info || info.value().version != g["strategy_version"].asInt()) fail(tag + ": strategy version");
        gen[d["index"].asInt()] = g["strategy"].asString() + "@" + std::to_string(g["strategy_version"].asInt());
    }
    int stamped = 0;
    for (const auto& o : trace["occurrences"].asArray()) {
        auto it = gen.find(o["directive"].asInt());
        if (it == gen.end()) {
            if (o.contains("generator")) fail(tag + ": stamped occurrence of a non-generator directive " + o.dump());
        } else if (o["generator"].asString() != it->second) {
            fail(tag + ": occurrence not stamped " + it->second + ": " + o.dump());
        } else {
            ++stamped;
        }
    }
    return stamped;
}

const Json* directiveOp(const Json& trace, const std::string& op) {
    for (const auto& d : trace["directives"].asArray())
        if (d["op"].asString() == op) return &d;
    return nullptr;
}

int run(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) {
        fail("fixture unreadable");
        return 1;
    }
    const auto& reg = gen::GeneratorRegistry::builtin();
    // A strategy known to the catalogue and enabled, for declarations.
    const std::string S = "gv_ghost_variation";
    if (!reg.contains(S) || !reg.enabled(S)) {
        fail("fixture strategy missing");
        return 1;
    }
    Json query = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "CLAV"}, {"section", 2}, {"boundary_policy", "preserve"}};
    auto part = chart::extractChart(query);
    if (!part) {
        fail("extract " + part.error().message);
        return 1;
    }
    const Json base = part.value()["request"];
    const auto& notes = base["notes"].asArray();
    const std::size_t n = notes.size();
    if (n < 8) {
        fail("fixture lane too small");
        return 1;
    }
    // The planted write: remove note 2, repitch note 4 by +2, add one note.
    Json w = base;
    w["source"] = source.value();
    JsonArray out;
    for (std::size_t i = 0; i < n; ++i) {
        Json x = notes[i];
        if (i == 1) continue;
        if (i == 3) x["pitch"] = x["pitch"].asInt() + 2;
        out.push_back(x);
    }
    out.push_back(JsonObject{{"start", 7}, {"duration", 60}, {"pitch", 33}, {"velocity", 77}});
    w["notes"] = Json(out);
    const std::size_t m = out.size();
    Json all = Json::array();
    for (std::size_t i = 1; i <= m; ++i) all.push(static_cast<std::int64_t>(i));

    // ---- write ----
    auto plain = chart::writeChart(w);
    if (!plain) {
        fail("write: plain refused " + plain.error().message);
        return 1;
    }
    {
        const auto& t = plain.value()["edit_trace"];
        if (hasGenerator(t)) fail("write: undeclared trace carries a generator");
        chart::TraceRequest q;  // the pre-MG-3692 trace of the same write
        q.dialect = chart::Dialect::Funk;
        q.lane = "CLAV";
        q.section = 2;
        q.before = source.value();
        q.after = plain.value()["source"].asString();
        q.scopeSha256 = w["scope_sha256"].asString();
        q.directives = Json::parse(R"([{"op":"write","request_index":0}])").value();
        auto ref = chart::editTrace(q);
        if (!ref || ref.value().dump() != t.dump()) fail("write: undeclared trace differs from the plain trace");
        if (!dumpDir.empty()) (void)writeTextAtomic(dumpDir + "/write-undeclared.json", t.dump(1) + "\n", false);
    }
    {
        Json d = w;
        d["generated"] = Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", all}})});
        auto r = chart::writeChart(d);
        if (!r) fail("write: full declaration refused " + r.error().code + " " + r.error().message);
        else {
            const auto& t = r.value()["edit_trace"];
            if (r.value()["source"].asString() != plain.value()["source"].asString()) fail("write: declared source differs");
            Json a = r.value(), b = plain.value();
            a.mutObject().erase("edit_trace");
            b.mutObject().erase("edit_trace");
            if (a.dump() != b.dump()) fail("write: declared result differs outside the trace");
            if (t["directives"].size() != 1 || directiveOp(t, "write") || !directiveOp(t, S))
                fail("write: full declaration directives " + t["directives"].dump());
            const auto& g = t["directives"].asArray()[0]["generator"];
            if (g["basis"].asString() != "declared" || g["declared_notes"].asInt() != static_cast<std::int64_t>(m) ||
                g["traced_notes"].asInt() != static_cast<std::int64_t>(m))
                fail("write: generator object " + g.dump());
            const int stamped = checkStamps("write full", t);
            if (stamped != static_cast<int>(t["occurrences"].size())) fail("write: not every occurrence stamped");
            bool removal = false;
            for (const auto& o : t["occurrences"].asArray()) removal = removal || o["kind"].asString() == "removed";
            if (!removal) fail("write: the removal is not in the trace");
            auto again = chart::writeChart(d);
            if (!again || again.value()["edit_trace"].dump() != t.dump()) fail("write: declared trace not byte-identical");
            std::printf("write full: %d stamped, generator %s\n", stamped, g.dump().c_str());
            if (!dumpDir.empty()) (void)writeTextAtomic(dumpDir + "/write-declared.json", t.dump(1) + "\n", false);
        }
    }
    {
        Json d = w;  // declare only the added note (the last one) and the repitched note (position 3)
        d["generated"] = Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", Json(JsonArray{Json(static_cast<std::int64_t>(m)), Json(3)})}})});
        auto r = chart::writeChart(d);
        if (!r) fail("write: partial declaration refused " + r.error().message);
        else {
            const auto& t = r.value()["edit_trace"];
            if (!directiveOp(t, "write") || !directiveOp(t, S) || t["directives"].size() != 2)
                fail("write: partial directives " + t["directives"].dump());
            const int stamped = checkStamps("write partial", t);
            if (stamped != 2) fail("write: partial stamped " + std::to_string(stamped) + " " + t.dump());
            for (const auto& o : t["occurrences"].asArray())
                if (o["kind"].asString() == "removed" && o.contains("generator")) fail("write: partial removal stamped");
            std::printf("write partial: %d stamped\n", stamped);
        }
    }
    {
        auto refuse = [&](const std::string& tag, const Json& generated) {
            Json d = w;
            d["generated"] = generated;
            auto r = chart::writeChart(d);
            if (r || r.error().code != "chart.write.generator")
                fail("write refusal " + tag + ": " + (r ? std::string("accepted") : r.error().code));
        };
        auto one = [&](const std::string& id, const Json& positions) {
            return Json(JsonArray{Json(JsonObject{{"strategy", id}, {"notes", positions}})});
        };
        refuse("unknown", one("no_such_strategy", Json(JsonArray{Json(1)})));
        refuse("silence", one("silence", Json(JsonArray{Json(1)})));
        refuse("input_policy", one("input_policy", Json(JsonArray{Json(1)})));
        refuse("write", one("write", Json(JsonArray{Json(1)})));
        refuse("range", one(S, Json(JsonArray{Json(static_cast<std::int64_t>(m + 1))})));
        refuse("zero", one(S, Json(JsonArray{Json(0)})));
        refuse("empty", one(S, Json::array()));
        refuse("twice", Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", Json(JsonArray{Json(1)})}}),
                                       Json(JsonObject{{"strategy", S}, {"notes", Json(JsonArray{Json(1)})}})}));
        refuse("extra field", Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", Json(JsonArray{Json(1)})}, {"seed", 1}})}));
        refuse("not a list", Json(JsonObject{{"strategy", S}}));
        JsonArray many;
        for (int i = 0; i < 65; ++i) many.push_back(JsonObject{{"strategy", S}, {"notes", Json(JsonArray{Json(1)})}});
        refuse("65 entries", Json(std::move(many)));
        for (const auto& s : reg.list(true))
            if (!reg.enabled(s.id)) {
                refuse("disabled " + s.id, one(s.id, Json(JsonArray{Json(1)})));
                break;
            }
        std::printf("write refusals checked\n");
    }

    // ---- replace ----
    {
        Json scopeNotes = Json::array();
        for (const auto& x : out) scopeNotes.push(x);
        Json rq = JsonObject{{"schema", "mg.chart.replace/1"}, {"dialect", "funk"}, {"source", source.value()},
                             {"source_sha256", sha256Hex(source.value())}};
        rq["scopes"] = Json(JsonArray{Json(JsonObject{{"lane", "CLAV"}, {"section", 2}, {"notes", scopeNotes},
                                                      {"generated", Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", all}})})}})});
        auto r = chart::replaceChart(rq);
        if (!r) fail("replace: scope refused " + r.error().code + " " + r.error().message);
        else {
            bool seen = false;
            for (const auto& s : r.value()["scopes"].asArray()) {
                const auto& t = s["edit_trace"];
                seen = true;
                if (directiveOp(t, "replace") || !directiveOp(t, S)) fail("replace: scope directives " + t["directives"].dump());
                if (checkStamps("replace scope", t) != static_cast<int>(t["occurrences"].size())) fail("replace: scope not all stamped");
            }
            if (!seen) fail("replace: no scope written " + r.value().dump());
        }
        Json plainRq = rq;
        plainRq["scopes"].mutArray()[0].mutObject().erase("generated");
        auto p = chart::replaceChart(plainRq);
        if (!p || !r || p.value()["source"].asString() != r.value()["source"].asString()) fail("replace: declared source differs");
        if (p)
            for (const auto& s : p.value()["scopes"].asArray())
                if (hasGenerator(s["edit_trace"]) || !directiveOp(s["edit_trace"], "replace")) fail("replace: undeclared scope trace");
        Json bad = rq;
        bad["scopes"].mutArray()[0]["generated"] = Json(JsonArray{Json(JsonObject{{"strategy", "silence"}, {"notes", Json(JsonArray{Json(1)})}})});
        auto b = chart::replaceChart(bad);
        if (b || b.error().code != "chart.replace.generator") fail("replace: silence accepted");
    }
    {
        // A lane entry: every CLAV note of the parent (absolute), the first note of sections 1 and 2 re-voiced, all
        // declared. Crossing notes stay as they are.
        auto built = chart::compileChart(source.value(), chart::Dialect::Funk);
        const int li = chart::dialectInfo(chart::Dialect::Funk).laneIndex("CLAV");
        Json q1 = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "CLAV"}, {"section", 1}, {"boundary_policy", "preserve"}};
        auto e1 = chart::extractChart(q1);
        if (!built || li < 0 || !e1) fail("replace lane: fixture");
        else {
            const auto score = chart::toComposition(built->song, built->doc);
            const long long end2 = part.value()["end_tick"].asInt();
            const long long begin1 = e1.value()["begin_tick"].asInt();
            const long long begin2 = part.value()["begin_tick"].asInt();
            bool done1 = false, done2 = false;
            Json laneNotes = Json::array();
            for (const auto& x : score.tracks[static_cast<std::size_t>(li)].notes) {
                Json y = JsonObject{{"start", static_cast<std::int64_t>(x.start)}, {"duration", static_cast<std::int64_t>(x.duration)},
                                    {"pitch", x.pitch}, {"velocity", x.velocity}};
                const long long st = static_cast<long long>(x.start), en = st + static_cast<long long>(x.duration);
                const bool in1 = st >= begin1 && en <= begin2, in2 = st >= begin2 && en <= end2;
                if ((in1 && !done1) || (in2 && !done2)) {
                    y["velocity"] = x.velocity > 60 ? x.velocity - 5 : x.velocity + 5;
                    (in1 ? done1 : done2) = true;
                }
                laneNotes.push(y);
            }
            Json positions = Json::array();
            for (std::size_t i = 1; i <= laneNotes.size(); ++i) positions.push(static_cast<std::int64_t>(i));
            Json rq = JsonObject{{"schema", "mg.chart.replace/1"}, {"dialect", "funk"}, {"source", source.value()},
                                 {"source_sha256", sha256Hex(source.value())}};
            rq["lanes"] = Json(JsonArray{Json(JsonObject{{"lane", "CLAV"}, {"notes", laneNotes},
                                                         {"generated", Json(JsonArray{Json(JsonObject{{"strategy", S}, {"notes", positions}})})}})});
            auto r = chart::replaceChart(rq);
            if (!done1 || !done2) fail("replace lane: fixture sections lack notes");
            else if (!r) fail("replace lane: refused " + r.error().code + " " + r.error().message);
            else {
                std::size_t written = 0;
                for (const auto& sc : r.value()["scopes"].asArray()) {
                    ++written;
                    const auto& t = sc["edit_trace"];
                    const int stamped = checkStamps("replace lane", t);
                    if (stamped < 1 || directiveOp(t, "replace")) fail("replace lane: section " + sc["section"].dump() + " " + t["directives"].dump());
                }
                if (written != 2) fail("replace lane: expected two written sections, got " + std::to_string(written));
                std::printf("replace: lane entry over %zu written sections\n", written);
            }
        }
    }

    // ---- morph ----
    {
        // The first of a few catalogue strategies that edits this lane (so its occurrences can be stamped).
        Json m1 = base;
        m1["source"] = source.value();
        std::string M;
        Result<Json> r = Result<Json>::fail("morph", "no strategy edits the lane");
        for (const char* id : {"ex_accent_shaping", "vl_register_aware", "comp_block", "gv_ghost_variation"}) {
            m1["morph"] = JsonObject{{"strategy", id}, {"seed", 7}};
            auto tryIt = chart::morphChart(m1);
            if (tryIt && tryIt.value()["edit_trace"]["occurrences"].size() > 0) {
                M = id;
                r = std::move(tryIt);
                break;
            }
        }
        if (!r) fail("morph: " + r.error().message);
        else {
            const auto& t = r.value()["edit_trace"];
            const Json* d = directiveOp(t, M);
            if (!d || (*d)["generator"]["basis"].asString() != "ran" || (*d)["generator"].contains("declared_notes"))
                fail("morph: strategy directive " + t["directives"].dump());
            const int stamped = checkStamps("morph strategy", t);
            if (stamped < 1) fail("morph: no stamped occurrence");
            std::printf("morph strategy %s: %d stamped of %zu occurrences\n", M.c_str(), stamped, t["occurrences"].size());
        }
        Json m2 = m1;
        m2["morph"]["changes"] = Json::parse(R"([{"index":3,"pitch":40}])").value();
        auto r2 = chart::morphChart(m2);
        if (!r2) fail("morph: strategy plus changes refused " + r2.error().code + " " + r2.error().message);
        else {
            const auto& t = r2.value()["edit_trace"];
            if (!directiveOp(t, M.empty() ? S : M) || !directiveOp(t, "changes")) fail("morph: mixed directives " + t["directives"].dump());
            const int stamped = checkStamps("morph mixed", t);
            int changes = 0;
            for (const auto& o : t["occurrences"].asArray())
                if (t["directives"].asArray()[static_cast<std::size_t>(o["directive"].asInt())]["op"].asString() == "changes") ++changes;
            if (changes < 1) fail("morph: mixed has no changes occurrence");
            std::printf("morph mixed: %d stamped, %d changes occurrences unstamped\n", stamped, changes);
        }
        Json m3 = base;
        m3["source"] = source.value();
        m3["morph"] = JsonObject{{"input_policy", JsonObject{{"transpose", 2}}}};
        auto r3 = chart::morphChart(m3);
        if (!r3) fail("morph: input policy refused " + r3.error().code);
        else if (hasGenerator(r3.value()["edit_trace"])) fail("morph: input policy carries a generator");
        Json m4 = base;
        m4["source"] = source.value();
        m4["morph"] = JsonObject{{"changes", Json::parse(R"([{"index":3,"pitch":40}])").value()}};
        auto r4 = chart::morphChart(m4);
        if (!r4) fail("morph: changes refused " + r4.error().code);
        else if (hasGenerator(r4.value()["edit_trace"])) fail("morph: explicit changes carry a generator");
    }
    if (!failures) std::printf("trace_generator_check: OK\n");
    return failures ? 1 : 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(trace_generator_check, int argc, char** argv) {
    if (argc != 2 && argc != 3) {
        std::printf("usage: trace_generator_check CHART_DIR [DUMP_DIR]\n");
        return 2;
    }
    if (argc == 3) dumpDir = argv[2];
    return run(argv[1]);
}
