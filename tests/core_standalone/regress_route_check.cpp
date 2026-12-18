// MG-3681 follow-up, regress.route_fallback: a real route other than the arm's never serves the arm's cells. A host that
// resolves route "api" for a "mock" arm is refused with factory.route_mismatch before any sender is made, and nothing
// is sent; a real route of the arm's own name runs. Planted routes and a temporary run folder only.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

#define EXPECT_ROUTE(x) do { if (!(x)) { std::fprintf(stderr, "regress.route_fallback failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)

std::atomic<int> senders{0}, sends{0};

struct CountingSender : RouteSender {
    SendOutcome send(const StructuredRequest&, const fs::path&) override {
        ++sends;
        return SendOutcome{};
    }
};
struct RealRoute : Route {  // not a mock: it stands for a real provider route of the given name
    std::string n;
    explicit RealRoute(std::string name) : n(std::move(name)) {}
    std::string name() const override { return n; }
    bool isMock() const override { return false; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json(n)}, {"planted", Json(true)}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        ++senders;
        return std::make_unique<CountingSender>();
    }
};

Result<RunResult> runWith(const fs::path& run, const Arm& arm, const std::string& routeName) {
    std::vector<Cell> cells{Cell{1, "Song 1", "a funk song number 1", 2701}};
    RunOptions o;
    o.runDir = run;
    o.clock = [] { return std::int64_t{1800000000}; };
    RouteResolver r = [routeName](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
        return std::unique_ptr<Route>(new RealRoute(routeName));
    };
    return runFactory(arm, cells, "pool-sha", r, o);
}
}  // namespace

MG_TEST_MAIN_ARGS(regress_route_check, int argc, char** argv) {
    const fs::path root = fs::path(argc > 1 ? argv[1] : "regress_route") ;
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    {
        std::ofstream m(root / "mock.json", std::ios::binary);
        m << R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})";
    }
    const Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock-model")}, {"mock", Json("mock.json")}});
    auto arm = parseArm(j, root);
    EXPECT_ROUTE(arm.ok());

    auto refused = runWith(root / "fallback", arm.value(), "api");
    if (refused.ok()) std::fprintf(stderr, "regress.route_fallback: the fallback route ran (state %s)\n", refused.value().state.c_str());
    EXPECT_ROUTE(!refused.ok() && refused.error().code == "factory.route_mismatch");
    EXPECT_ROUTE(senders == 0 && sends == 0);

    auto same = runWith(root / "same", arm.value(), "mock");
    if (!same.ok()) std::fprintf(stderr, "regress.route_fallback: same route refused %s %s\n", same.error().code.c_str(), same.error().message.c_str());
    EXPECT_ROUTE(same.ok() && senders >= 1 && sends == 1);
    std::puts("regress.route_fallback: OK");
    return 0;
}
