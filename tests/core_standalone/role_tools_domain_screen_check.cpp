// MG-1956: the bounded-domain screen of the role tools. Planted schemas give the q9-rule-v2 section 9 domains; the full
// product is used up to 100,000 combinations and a pairwise design above it; every planted collision is reported; a
// real role tool is screened offline on a planted workspace that it leaves unchanged. A planted screen that keeps only
// the first collision must be caught. No provider is called.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/domain_screen.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

using namespace mg;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                              \
    do {                                                                          \
        if (!(cond)) {                                                            \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
            ++g_fail;                                                             \
        }                                                                         \
    } while (0)

Json schema(const char* text) { return Json::parse(text).value(); }
mcp::ParameterDomain dom(const char* name, const char* text, bool required = true, std::uint64_t seed = 7) {
    return mcp::buildDomain(name, schema(text), required, {seed, 0, "planted.tool"});
}
std::set<std::string> valueSet(const mcp::ParameterDomain& d) {
    std::set<std::string> s;
    for (const auto& v : d.values) s.insert(v.absent ? "(absent)" : v.value.dump());
    return s;
}
std::size_t count(const mcp::ParameterDomain& d) { return d.values.size(); }

// A planted domain list of the given sizes (enum parameters named p0, p1, ...).
std::vector<mcp::ParameterDomain> sized(const std::vector<int>& sizes) {
    std::vector<mcp::ParameterDomain> ds;
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        mcp::ParameterDomain d;
        d.name = "p" + std::to_string(i);
        d.kind = "enum";
        d.required = true;
        for (int v = 0; v < sizes[i]; ++v) d.values.push_back({Json(v), false, mcp::SeedRange::None});
        ds.push_back(d);
    }
    return ds;
}
bool coversAllPairs(const std::vector<mcp::ParameterDomain>& ds, const mcp::CombinationSet& c) {
    for (std::size_t i = 0; i < ds.size(); ++i)
        for (std::size_t j = i + 1; j < ds.size(); ++j) {
            std::set<std::pair<std::size_t, std::size_t>> seen;
            for (const auto& r : c.rows) seen.insert({r[i], r[j]});
            if (seen.size() != ds[i].values.size() * ds[j].values.size()) return false;
        }
    return true;
}

ai::ClientTool plantedTool(const std::string& name, const char* inputSchema, std::function<ai::ToolOutcome(const Json&)> h) {
    ai::ClientTool t;
    t.definition.name = name;
    t.definition.inputSchema = schema(inputSchema);
    t.handler = std::move(h);
    return t;
}

// The calls of a screened tool that a check on seeds must flag, from the domains and rows the report states.
std::vector<std::string> expectedCollisions(const mcp::ToolScreen& screen, const std::set<std::int64_t>& seeds) {
    std::vector<std::string> out;
    for (const auto& row : screen.combinations.rows) {
        const Json args = mcp::argumentsFor(screen.domains, row);
        if (args["seed"].isInt() && seeds.count(args["seed"].asInt())) out.push_back(args.dump());
    }
    return out;
}
// "" when the report lists exactly those calls, in order, with their seed ranges and counts; otherwise what is wrong.
std::string collisionDefects(const mcp::ScreenReport& report, const std::string& tool, const std::set<std::int64_t>& seeds) {
    std::vector<std::string> want, got;
    std::uint64_t declared = 0, control = 0;
    for (const auto& t : report.tools)
        if (t.tool == tool) want = expectedCollisions(t, seeds);
    for (const auto& c : report.collisions) {
        if (c.tool != tool) continue;
        got.push_back(c.arguments.dump());
        const bool inControl = c.arguments["seed"].asInt() >= mcp::kScreenSeeds;
        ++(inControl ? control : declared);
        if (c.range != (inControl ? mcp::SeedRange::Control : mcp::SeedRange::Declared)) return "a wrong seed range";
    }
    if (got != want) return std::to_string(got.size()) + " of " + std::to_string(want.size()) + " collisions listed";
    if (report.declaredCollisions != declared || report.controlCollisions != control) return "the range counts are wrong";
    return want.empty() ? "nothing was flagged" : "";
}
// The planted fault: the screen's report with only the first collision of each tool kept.
mcp::ScreenReport firstOnly(mcp::ScreenReport report) {
    std::set<std::string> seen;
    std::vector<mcp::Collision> kept;
    report.declaredCollisions = report.controlCollisions = 0;
    for (auto& c : report.collisions)
        if (seen.insert(c.tool).second) {
            ++(c.range == mcp::SeedRange::Control ? report.controlCollisions : report.declaredCollisions);
            kept.push_back(std::move(c));
        }
    report.collisions = std::move(kept);
    return report;
}
bool noted(const mcp::ParameterDomain& d, const std::string& text) {
    for (const auto& n : d.notes)
        if (n.find(text) != std::string::npos) return true;
    return false;
}
}  // namespace

MG_TEST_MAIN(role_tools_domain_screen_check) {
    // ---- US1: domains by the table ----
    EXPECT(count(dom("b", R"({"type":"boolean"})")) == 2);
    EXPECT(valueSet(dom("e", R"({"type":"string","enum":["a","b","c"]})")) == (std::set<std::string>{"\"a\"", "\"b\"", "\"c\""}));
    {
        auto d = dom("i", R"({"type":"integer","minimum":1,"maximum":128})");  // width 128: every value
        EXPECT(d.kind == "integer" && count(d) == 128 && d.exhaustive);
        auto w = dom("i", R"({"type":"integer","minimum":1,"maximum":129})");  // width 129: wider
        EXPECT(!w.exhaustive && count(w) == 2 + 16 + 16);
        EXPECT(valueSet(w).count("1") && valueSet(w).count("129"));
        bool inRange = true;
        for (const auto& v : w.values) inRange = inRange && v.value.asInt() >= 1 && v.value.asInt() <= 129;
        EXPECT(inRange);
        auto again = dom("i", R"({"type":"integer","minimum":1,"maximum":129})");
        EXPECT(valueSet(again) == valueSet(w));  // same screen seed, same points
        auto other = dom("i", R"({"type":"integer","minimum":1,"maximum":129})", true, 8);
        EXPECT(valueSet(other) != valueSet(w));  // the seeded points follow the screen seed
    }
    {
        auto d = dom("t", R"({"type":"integer","minimum":0,"maximum":1000,"multipleOf":10})");  // 101 steps
        EXPECT(count(d) == 101 && d.exhaustive && valueSet(d).count("1000"));
        auto r = dom("r", R"({"type":"number","minimum":0,"maximum":1,"multipleOf":0.25})");
        EXPECT(count(r) == 5 && r.exhaustive);
        auto c = dom("c", R"({"type":"number","minimum":0.5,"maximum":2.0,"default":1.0})");
        EXPECT(c.kind == "number" && !c.exhaustive && count(c) == 3 + 16 + 16);
        bool hasDefault = false;
        for (const auto& v : c.values) hasDefault = hasDefault || (!v.absent && v.value.asDouble() == 1.0);
        EXPECT(hasDefault);
        auto bad = dom("c", R"({"type":"integer","minimum":0,"maximum":1000,"default":5000})");
        EXPECT(count(bad) == 34 && !bad.notes.empty());  // the default outside the range is not used
        // A default that is off the step or outside the range is noted and not used, however the domain is built.
        auto off = dom("t", R"({"type":"integer","minimum":0,"maximum":1000,"multipleOf":10,"default":15})");
        EXPECT(count(off) == 101 && !valueSet(off).count("15") && noted(off, "default 15 is not on the step"));
        auto outside = dom("t", R"({"type":"integer","minimum":0,"maximum":20,"default":21})");
        EXPECT(count(outside) == 21 && noted(outside, "default 21 is outside the range"));
        auto wide = dom("t", R"({"type":"integer","minimum":0,"maximum":100000,"multipleOf":10,"default":15})");
        EXPECT(!wide.exhaustive && !valueSet(wide).count("15") && noted(wide, "default 15 is not on the step"));
        auto real = dom("r", R"({"type":"number","minimum":0,"maximum":1,"multipleOf":0.25,"default":0.3})");
        EXPECT(count(real) == 5 && noted(real, "is not on the step"));
        auto wideReal = dom("r", R"({"type":"number","minimum":0,"maximum":100,"multipleOf":0.25,"default":0.3})");
        EXPECT(!wideReal.exhaustive && noted(wideReal, "is not on the step"));
        auto good = dom("t", R"({"type":"integer","minimum":0,"maximum":1000,"multipleOf":10,"default":20})");
        auto goodReal = dom("r", R"({"type":"number","minimum":0,"maximum":100,"multipleOf":0.1,"default":0.3})");
        EXPECT(!noted(good, "default") && !noted(goodReal, "default"));
    }
    {
        auto s = dom("seed", R"({"type":"integer","minimum":0,"maximum":4294967295})");
        EXPECT(s.kind == "seed" && count(s) == 64);
        std::set<std::int64_t> declared, control;
        for (const auto& v : s.values) (v.range == mcp::SeedRange::Declared ? declared : control).insert(v.value.asInt());
        EXPECT(declared.size() == 32 && control.size() == 32 && *declared.rbegin() < *control.begin());
    }
    {
        auto both = dom("x", R"({"type":"integer","minimum":0,"maximum":1000,"enum":[3,4]})");
        EXPECT(both.kind == "enum" && count(both) == 2);  // the enum wins over the range
        auto text = dom("x", R"({"type":"string"})", false);
        EXPECT(!text.covered && count(text) == 1 && text.values[0].absent);  // optional: only "absent"
        auto unbounded = dom("x", R"({"type":"integer","minimum":0})");
        EXPECT(!unbounded.covered);
        auto opt = dom("x", R"({"type":"boolean"})", false);
        EXPECT(count(opt) == 3 && opt.values.back().absent);
    }

    // ---- US2: full product or pairwise design ----
    {
        auto ds = sized({100, 1000});  // exactly 100,000
        auto c = mcp::buildCombinations(ds);
        EXPECT(c.mode == "full_product" && c.size() == 100000 && c.productSize == 100000);
        auto big = sized({100, 1001});  // 100,100: above the limit
        auto p = mcp::buildCombinations(big);
        EXPECT(p.mode == "pairwise" && p.productSize == 100100 && coversAllPairs(big, p));
        auto many = sized({40, 40, 30, 20, 10, 5});  // 48,000,000
        auto q = mcp::buildCombinations(many);
        EXPECT(q.mode == "pairwise" && coversAllPairs(many, q) && q.size() < 4000);
        EXPECT(mcp::buildCombinations(many).rows == q.rows);  // deterministic
        std::printf("pairwise design 40x40x30x20x10x5: %llu rows (full product %llu)\n", static_cast<unsigned long long>(q.size()),
                    static_cast<unsigned long long>(q.productSize));
        auto none = mcp::buildCombinations({});
        EXPECT(none.size() == 1 && none.mode == "full_product");  // a tool with no parameters runs once
        const auto t0 = std::chrono::steady_clock::now();
        auto tool = plantedTool("planted.noop", R"({"type":"object","required":["a","b"],"properties":{
            "a":{"type":"integer","minimum":0,"maximum":99},"b":{"type":"string","enum":["0","1","2","3","4","5","6","7","8","9"]},
            "c":{"type":"integer","minimum":0,"maximum":98}}})", [](const Json&) { return ai::ToolOutcome{true, "{}"}; });
        auto r = mcp::screenTools({tool}, [](const std::string&, const Json&, const ai::ToolOutcome&) { return std::optional<std::string>{}; });
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        EXPECT(r.tools.size() == 1 && r.tools[0].combinations.size() == 100000 && r.verdict == "pass");
        std::printf("full product of 100000 planted no-op calls: %.1f s\n", secs);
    }

    // ---- US3: every collision reported ----
    const char* seeded = R"({"type":"object","required":["seed"],"properties":{"seed":{"type":"integer","minimum":0,"maximum":1000},
        "mode":{"type":"string","enum":["a","b"]}}})";
    auto echo = [](const Json& in) { return ai::ToolOutcome{true, in.dump()}; };
    std::vector<ai::ClientTool> planted{plantedTool("planted.seeded", seeded, echo),
                                        plantedTool("planted.fails", R"({"type":"object","properties":{"x":{"type":"boolean"}}})",
                                                    [](const Json& in) { return ai::ToolOutcome{!in.contains("x"), "planted failure"}; })};
    // flags seeds 3, 4 (declared) and 40 (control), in every mode
    mcp::CollisionCheck check = [](const std::string& tool, const Json& args, const ai::ToolOutcome&) -> std::optional<std::string> {
        if (tool != "planted.seeded") return std::nullopt;
        const auto s = args["seed"].asInt();
        if (s == 3 || s == 4 || s == 40) return std::string("planted match at seed ") + std::to_string(s);
        return std::nullopt;
    };
    auto report = mcp::screenTools(planted, check);
    EXPECT(report.collisions.size() == 9);  // 3 seeds x (a, b, absent)
    EXPECT(report.declaredCollisions == 6 && report.controlCollisions == 3);
    EXPECT(report.failedCalls.size() == 2);  // x = false and x = true
    EXPECT(report.verdict == "fail");
    EXPECT(report.toJson().dump() == mcp::screenTools(planted, check).toJson().dump());  // byte-identical rerun
    {
        auto clean = mcp::screenTools({planted[0]}, [](const std::string&, const Json&, const ai::ToolOutcome&) { return std::optional<std::string>{}; });
        EXPECT(clean.verdict == "pass" && clean.collisions.empty());
        auto refused = mcp::screenTools({plantedTool("planted.text", R"({"type":"object","required":["t"],"properties":{"t":{"type":"string"}}})", echo)}, check);
        EXPECT(refused.verdict == "incomplete" && !refused.tools[0].refused.empty() && refused.tools[0].combinations.size() == 0);
    }
    EXPECT(collisionDefects(report, "planted.seeded", {3, 4, 40}).empty());
    // A failed call names the seed range of its row, in the report and in its JSON.
    {
        auto fails = mcp::screenTools({plantedTool("planted.seedfails", seeded, [](const Json& in) {
            const auto s = in["seed"].asInt();
            return ai::ToolOutcome{s != 5 && s != 41, "planted failure"};
        })}, check);
        EXPECT(fails.failedCalls.size() == 6);  // 2 seeds x (a, b, absent)
        const Json calls = fails.toJson()["failed_calls"];
        EXPECT(calls.size() == 6);
        for (const auto& f : fails.failedCalls)
            EXPECT(f.range == (f.arguments["seed"].asInt() == 41 ? mcp::SeedRange::Control : mcp::SeedRange::Declared));
        for (const auto& f : calls.asArray()) EXPECT(f["seed_range"].asString() == (f["arguments"]["seed"].asInt() == 41 ? "control" : "declared"));
        EXPECT(report.toJson()["failed_calls"].asArray()[0]["seed_range"].asString() == "none");  // a tool without a seed
    }
    // planted fault: a screen that keeps only the first collision of a tool is caught
    {
        const std::string why = collisionDefects(firstOnly(report), "planted.seeded", {3, 4, 40});
        EXPECT(!why.empty());
        std::printf("planted first-only screen: %s (%s)\n", why.empty() ? "NOT caught" : "caught", why.c_str());
    }

    // ---- one real role tool, offline, on a planted workspace that it leaves unchanged ----
    {
        ws::MemoryWorkspaceStore store;
        auto created = ws::WorkspaceService::create(store, "Domain screen");
        EXPECT(created.ok());
        if (!created.ok()) return 1;
        auto svc = std::move(created).take();
        Composition c;
        c.title = "Domain screen";
        Track t;
        t.id = c.allocateId();
        t.name = "Bass";
        t.role = TrackRole::Bass;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = 40 + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        auto head = svc.snapshot("main");
        ws::ChangeRequest req{"main", head.value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        EXPECT(svc.commit(req, ws::Actor::user()).ok());
        const std::string before = svc.snapshot("main").value().revision.id.str();
        mcp::RoleToolRun run;
        const auto registry = mcp::inAppRegistry();  // the handlers refer to it: it outlives them
        auto tools = mcp::buildRoleClientTools(registry, "music_theorist", svc, run);
        EXPECT(tools.ok());
        const ai::ClientTool* cadence = nullptr;
        if (tools.ok())
            for (const auto& tool : tools.value())
                if (tool.definition.name == "harmony_cadence") cadence = &tool;
        EXPECT(cadence != nullptr);
        if (cadence) {
            mcp::ScreenOptions o;
            o.limit = 2000;  // keeps the real run short: a pairwise design
            auto real = mcp::screenTools({*cadence}, [](const std::string&, const Json&, const ai::ToolOutcome&) { return std::optional<std::string>{}; }, o);
            EXPECT(real.tools.size() == 1 && real.tools[0].refused.empty());
            for (std::size_t f = 0; f < real.failedCalls.size() && f < 3; ++f)
                std::printf("failed call %s: %s\n", real.failedCalls[f].arguments.dump().c_str(), real.failedCalls[f].content.substr(0, 300).c_str());
            EXPECT(real.failedCalls.empty() && real.verdict == "pass");
            // The same screen with a planted check that flags two declared seeds and one control seed: every such call listed.
            auto flagged = mcp::screenTools({*cadence}, [](const std::string&, const Json& args, const ai::ToolOutcome&) -> std::optional<std::string> {
                const auto s = args["seed"].asInt();
                return s == 5 || s == 6 || s == 40 ? std::optional<std::string>("planted match") : std::nullopt;
            }, o);
            const std::string why = collisionDefects(flagged, "harmony_cadence", {5, 6, 40});
            if (!why.empty()) std::printf("harmony_cadence with the planted check: %s\n", why.c_str());
            EXPECT(why.empty() && flagged.verdict == "fail" && flagged.failedCalls.empty());
            EXPECT(flagged.declaredCollisions > 0 && flagged.controlCollisions > 0);
            EXPECT(!collisionDefects(firstOnly(flagged), "harmony_cadence", {5, 6, 40}).empty());
            bool hasSeed = false;
            for (const auto& d : real.tools[0].domains) hasSeed = hasSeed || d.kind == "seed";
            EXPECT(hasSeed);
            std::printf("harmony_cadence: %s, %llu combinations (full product %llu)\n", real.tools[0].combinations.mode.c_str(),
                        static_cast<unsigned long long>(real.tools[0].combinations.size()),
                        static_cast<unsigned long long>(real.tools[0].combinations.productSize));
        }
        EXPECT(svc.snapshot("main").value().revision.id.str() == before);  // no workspace write
    }

    if (g_fail) return 1;
    std::printf("role_tools_domain_screen_check: OK\n");
    return 0;
}
