// MG-3653: the factory brief, pool and pool check in the Qt-free core. A typed request keeps its given fields and
// derives the rest (listed as derived); the same seed gives the same bytes; a 1000-brief pool passes the check; one
// planted fault per code is refused with its code and brief number. Synthetic data only; no file, no model.
#include "mg_test_main.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"

using namespace mg;
using namespace mg::factory;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_brief_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

bool hasProblem(const std::vector<Problem>& ps, int number, const std::string& code) {
    for (const auto& p : ps)
        if (p.number == number && p.code == code) return true;
    return false;
}

Json reparse(const Json& j) { return Json::parse(j.dump()).value(); }

// Re-hash brief n (1-based) and the pool, so only the planted fault remains.
Json rehash(Json pool, int n) {
    auto b = briefFromJson(pool["briefs"].asArray()[static_cast<std::size_t>(n - 1)]);
    if (b) pool["briefs"].mutArray()[static_cast<std::size_t>(n - 1)]["sha256"] = briefHash(b.value());
    pool.mutObject().erase("sha256");
    pool["sha256"] = sha256Hex(pool.dump());
    return pool;
}

int caseRequest() {
    BriefRequest q;
    q.profile = "funk";
    q.seed = 7;
    q.tempo = 102;
    q.tonic = "A";
    q.mode = "mixolydian";
    auto b = buildBrief(q);
    CHECK(b);
    const FactoryBrief& x = b.value();
    CHECK(x.profile == "funk@1" && x.tempo == 102 && x.tonic == "A" && x.mode == "mixolydian");
    const std::vector<std::string> want = {"metre", "swing", "family", "front_lanes", "riff_grid", "hook", "form",
                                           "title", "surprise", "ending"};
    CHECK(x.derived == want);
    CHECK(rangeProblems(x).empty());
    CHECK(x.sha256 == briefHash(x) && x.sha256.size() == 64);
    // every field present
    CHECK(!x.title.empty() && !x.metre.empty() && !x.family.empty() && x.frontLanes.size() >= 2 && !x.riffGrid.empty());
    CHECK(x.hook.notes.size() >= 3 && !x.hook.top.empty() && x.form.sections.size() >= 3 && !x.surprise.empty() && !x.ending.empty());
    // same request, same bytes; another seed, another brief
    CHECK(briefToJson(buildBrief(q).value()).dump() == briefToJson(x).dump());
    q.seed = 8;
    CHECK(buildBrief(q).value().sha256 != x.sha256);
    // a full request derives nothing
    BriefRequest all;
    all.profile = "funk@1";
    all.seed = 1;
    all.title = "Test Title";
    all.tempo = 100;
    all.metre = "4/4";
    all.swing = 56;
    all.tonic = "E";
    all.mode = "dorian";
    all.family = "deep pocket";
    all.frontLanes = std::vector<std::string>{"BASS", "KICK"};
    all.riffGrid = "X..g .o.. x..X ..g. | ..g. .o.x X... g.o-";
    all.hook = parseHook("EP:B3/2,D4/2,E4/4^F#4").value();
    all.form = parseForm("sparse:intro=4,vamp=8,outro=4").value();
    all.surprise = "A surprise.";
    all.ending = "An ending.";
    auto full = buildBrief(all);
    CHECK(full);
    CHECK(full.value().derived.empty());
    return 0;
}

int caseDerivedRules() {
    for (std::uint64_t seed = 1; seed <= 300; ++seed) {
        for (const char* profile : {"funk", "industrial_metal"}) {
            BriefRequest q;
            q.profile = profile;
            q.seed = seed;
            auto b = buildBrief(q);
            CHECK(b);
            CHECK(rangeProblems(b.value()).empty());
            CHECK(b.value().derived.size() == fillOrder().size());
        }
    }
    BriefRequest q;
    q.profile = "funk";
    q.seed = 3;
    q.metre = "7/8";
    auto b = buildBrief(q);
    CHECK(b);
    std::string bar;
    for (char c : b.value().riffGrid.substr(0, b.value().riffGrid.find('|')))
        if (c != ' ') bar += c;
    CHECK(bar.size() == 14);
    CHECK(b.value().tempoText == 1 && !briefToJson(b.value()).contains("tempo_text"));
    q.metre = "12/8";
    CHECK(buildBrief(q).value().swing == 50);
    // MG-4204: a new compound brief carries tempo text 2 in its stored form and hash; without the field it is text 1.
    const FactoryBrief c = buildBrief(q).value();
    Json j = briefToJson(c);
    CHECK(c.tempoText == 2 && j["tempo_text"].asInt() == 2);
    CHECK(briefFromJson(j).value().tempoText == 2 && briefHash(briefFromJson(j).value()) == c.sha256);
    FactoryBrief old = c;
    old.tempoText = 1;
    CHECK(briefHash(old) != c.sha256 && rangeProblems(old).empty());
    CHECK(briefFromJson(briefToJson(old)).value().tempoText == 1);
    j["tempo_text"] = 1;  // planted: a stored value that is not 2
    const auto bad = briefFromJson(j);
    CHECK(!bad && bad.error().code == "factory.pool_range");
    old.metre = "4/4";
    old.tempoText = 2;  // planted: the new text on a metre that is not compound
    bool named = false;
    for (const auto& p : rangeProblems(old)) named = named || p.rfind("tempo_text: 2 is for a compound metre", 0) == 0;
    CHECK(named);
    return 0;
}

int caseRefusals() {
    BriefRequest q;
    q.profile = "funk";
    q.seed = 1;
    q.tempo = 300;
    auto r = buildBrief(q);
    CHECK(!r && r.error().code == "factory.brief_range" && r.error().message.find("tempo") != std::string::npos);
    q.tempo.reset();
    q.tonic = "A";
    q.mode = "phrygian";  // funk does not accept phrygian
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("scale") != std::string::npos);
    q.tonic.reset();
    q.mode.reset();
    q.frontLanes = std::vector<std::string>{"BASS", "NOPE"};
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("front_lanes") != std::string::npos);
    q.frontLanes.reset();
    q.metre = "6/8";
    q.swing = 57;
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("swing") != std::string::npos);
    q.swing.reset();
    q.metre = "4/4";
    q.riffGrid = "X... ....";  // 8 steps, 4/4 wants 16
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("riff_grid") != std::string::npos);
    q.riffGrid.reset();
    q.tonic = "A";
    q.mode = "dorian";
    q.hook = parseHook("EP:A3/2,C#4/2,E4/4^G4").value();  // C#4 is not in A dorian
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("hook") != std::string::npos);
    q.hook = parseHook("KICK:A3/2,C4/2,E4/4^G4").value();  // a drum lane cannot lead
    r = buildBrief(q);
    CHECK(!r && r.error().message.find("pitched") != std::string::npos);
    q.hook.reset();
    q.profile = "nope";
    r = buildBrief(q);
    CHECK(!r && r.error().code == "factory.profile");
    CHECK(!parseHook("EP A3/2"));
    CHECK(!parseForm("medium:intro=x"));
    return 0;
}

int casePool() {
    const auto t0 = std::chrono::steady_clock::now();
    auto p = makePool("funk", 1000, 2701);
    CHECK(p);
    const Json j = poolToJson(p.value());
    CHECK(checkPool(j).empty());
    auto q = makePool("industrial_metal", 1000, 2701);
    CHECK(q);
    CHECK(checkPool(poolToJson(q.value())).empty());
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::printf("factory_brief_check: two 1000-brief pools written and checked in %lld ms\n", static_cast<long long>(ms));
    CHECK(ms < 10000);  // MG-3653 SC-004 gives one pool 10 s; both took 0.6 s in a gate run under load (2026-12-29)
    // determinism
    CHECK(poolToJson(makePool("funk", 50, 2701).value()).dump() == poolToJson(makePool("funk", 50, 2701).value()).dump());
    CHECK(poolToJson(makePool("funk", 50, 2701).value()).dump() != poolToJson(makePool("funk", 50, 2702).value()).dump());
    // a pool brief rebuilds from its recorded seed
    const FactoryBrief& b5 = p.value().briefs[4];
    BriefRequest rq;
    rq.profile = b5.profile;
    rq.seed = b5.seed;
    rq.number = 5;
    CHECK(buildBrief(rq).value().sha256 == b5.sha256);
    CHECK(!makePool("funk", 0, 1) && !makePool("funk", 1001, 1));
    return 0;
}

int casePlanted() {
    const Json base = poolToJson(makePool("funk", 20, 99).value());
    CHECK(checkPool(base).empty());
    // missing: brief 3 without a title
    {
        Json j = reparse(base);
        j["briefs"].mutArray()[2].mutObject().erase("title");
        j = rehash(j, 3);
        auto ps = checkPool(j);
        CHECK(hasProblem(ps, 3, "factory.pool_missing"));
    }
    // range: brief 4 at tempo 20
    {
        Json j = reparse(base);
        j["briefs"].mutArray()[3]["tempo"] = 20;
        j = rehash(j, 4);
        auto ps = checkPool(j);
        CHECK(hasProblem(ps, 4, "factory.pool_range") && ps.size() == 1);
    }
    // duplicate title: brief 2 takes brief 1's title (other case)
    {
        Json j = reparse(base);
        std::string t = j["briefs"].asArray()[0]["title"].asString();
        for (auto& c : t) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        j["briefs"].mutArray()[1]["title"] = t;
        j = rehash(j, 2);
        CHECK(hasProblem(checkPool(j), 2, "factory.pool_duplicate"));
    }
    // duplicate pocket by rotation: brief 6 takes brief 5's grid shifted by one step
    {
        Json j = reparse(base);
        const std::string g = j["briefs"].asArray()[4]["riff_grid"].asString();
        const std::string metre = j["briefs"].asArray()[4]["metre"].asString();
        std::string flat;
        for (char c : g)
            if (c != ' ' && c != '|') flat += c;
        const std::string rotated = flat.substr(flat.size() - 1) + flat.substr(0, flat.size() - 1);
        CHECK(nearPockets(flat, rotated) || flat.find_first_of("XxOo") == std::string::npos);
        const bool twoBars = g.find('|') != std::string::npos;
        j["briefs"].mutArray()[5]["riff_grid"] =
            twoBars ? rotated.substr(0, rotated.size() / 2) + " | " + rotated.substr(rotated.size() / 2) : rotated;
        j["briefs"].mutArray()[5]["metre"] = metre;
        j["briefs"].mutArray()[5]["swing"] = j["briefs"].asArray()[4]["swing"].asInt();
        j = rehash(j, 6);
        auto ps = checkPool(j);
        CHECK(hasProblem(ps, 6, "factory.pool_duplicate"));
    }
    // hash: brief 7 changed without re-hashing
    {
        Json j = reparse(base);
        j["briefs"].mutArray()[6]["ending"] = "A different ending.";
        j.mutObject().erase("sha256");
        j["sha256"] = sha256Hex(j.dump());
        auto ps = checkPool(j);
        CHECK(hasProblem(ps, 7, "factory.pool_hash") && ps.size() == 1);
    }
    // pool hash
    {
        Json j = reparse(base);
        j["sha256"] = std::string(64, '0');
        CHECK(hasProblem(checkPool(j), 0, "factory.pool_hash"));
    }
    // name guard: brief 9's ending names a band
    {
        Json j = reparse(base);
        j["briefs"].mutArray()[8]["ending"] = "Ends the way Daft Punk would.";
        j = rehash(j, 9);
        auto ps = checkPool(j);
        CHECK(hasProblem(ps, 9, "factory.pool_names_artist") && ps.size() == 1);
    }
    // schema and count
    {
        Json j = reparse(base);
        j["schema"] = "mg.factory.pool/0";
        CHECK(hasProblem(checkPool(j), 0, "factory.pool_schema"));
        Json k = reparse(base);
        k["count"] = 21;
        k.mutObject().erase("sha256");
        k["sha256"] = sha256Hex(k.dump());
        CHECK(hasProblem(checkPool(k), 0, "factory.pool_schema"));
    }
    return 0;
}

int caseImport() {
    const std::string head = "number\ttitle\ttempo\tmetre\ttuning\tscale\tfamily\tfront_lanes\triff_grid\thook\tform\tsurprise\tending\n";
    const std::string row = "001\tA Test\t100\t4/4\tswing 57 (SWING 57)\tA mixolydian\tany\t08+13\tX..g .o.. x..X ..g.\t"
                            "Clav plays A3 C#4 E4\tMedium density: intro 4\tA stop.\tA fade.\n";
    auto p = importPool(head + row, "funk");
    CHECK(p);
    const FactoryBrief& b = p.value().briefs[0];
    CHECK(b.origin == "imported" && b.swing == 57 && b.frontLanes == (std::vector<std::string>{"BASS", "CLAV"}) && b.form.density == "medium");
    CHECK(checkPool(poolToJson(p.value())).empty());
    auto bad = importPool("number\ttitle\n", "funk");
    CHECK(!bad && bad.error().code == "factory.import");
    auto off = importPool(head + "001\tA Test\t100\t4/4\tstraight\tA dorian\tany\t08\tX... ....\tC#4 then E4\tSparse\tx\ty\n", "funk");
    CHECK(off);
    const auto ps = checkPool(poolToJson(off.value()));
    CHECK(hasProblem(ps, 1, "factory.pool_range"));  // C#4 outside A dorian; 8-step grid; one front lane
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_brief_check) {
    if (int rc = caseRequest()) return rc;
    if (int rc = caseDerivedRules()) return rc;
    if (int rc = caseRefusals()) return rc;
    if (int rc = casePool()) return rc;
    if (int rc = casePlanted()) return rc;
    if (int rc = caseImport()) return rc;
    std::printf("factory_brief_check: OK\n");
    return 0;
}
