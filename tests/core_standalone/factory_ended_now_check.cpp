// MG-4848 core.factory_ended_now: what the runner makes of an ended song, and how soon its waits see a Stop. A planted route; no
// program, no model, no connection.
#include "mg_test_main.h"
#include <chrono>
#include <atomic>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

const std::string kProgram(64, 'e');
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << s;
}

struct Planted {
    int sent = 0;
    bool endedNow = false;  // the send was ended by the person
    std::shared_ptr<RunControl> control = std::make_shared<RunControl>();
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Planted& p) : p_(p) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            Planted& p;
            explicit Sender(Planted& planted) : p(planted) {}
            SendOutcome send(const StructuredRequest&, const fs::path&) override {
                ++p.sent;
                SendOutcome o;
                if (p.endedNow) {
                    p.control->stop = true;
                    o.response.failure = makeFailure(FailureKind::Cancelled, "cli.ended_now", "ended");
                    o.reachedModel = true;
                } else {
                    o.response.ok = true;
                    o.response.text = "x";
                }
                return o;
            }
        };
        return std::make_unique<Sender>(p_);
    }

private:
    Planted& p_;
};

struct Rig {
    fs::path run;
    Arm arm;
    std::vector<Cell> cells{Cell{1, "Song 1", "a funk song", 1}, Cell{2, "Song 2", "another funk song", 2}};
    Planted planted;
    explicit Rig(const fs::path& root, std::size_t songs = 2, const Json& caps = Json()) : run(root / "run") {
        cells.resize(songs);
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        arm = parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
        RunOptions plan;
        plan.dryRun = true;
        plan.caps = caps;
        const std::string sha = go(plan).value().planSha256;
        check(writeConsent(run, sha, static_cast<std::int64_t>(std::time(nullptr)), kProgram).ok(), "consent recorded");
    }
    Result<RunResult> go(RunOptions o) {
        o.runDir = run;
        o.programSha256 = kProgram;
        o.jobs = 1;
        o.control = planted.control;
        if (!o.usage) o.usage = [] { return std::optional<UsageReading>(UsageReading{1, 1, static_cast<std::int64_t>(std::time(nullptr)), "reader"}); };
        return runFactory(arm, cells, "pool-sha",
                          [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> { return std::unique_ptr<Route>(new PlantedRoute(planted)); }, o);
    }
};
bool stopAsked(const Result<RunResult>& r) {
    if (r.ok() && r.value().code == "factory.stop_asked" && r.value().exitCode == 5) return true;
    std::printf("  ended as %s\n", r.ok() ? (r.value().code + ": " + r.value().message).c_str() : r.error().message.c_str());
    return false;
}
}  // namespace

MG_TEST_MAIN(factory_ended_now_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_ended_now_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    {
        StructuredResponse r;
        r.failure = makeFailure(FailureKind::Cancelled, "cli.ended_now", "ended");
        const Outcome sent = classify(r, 1, false, true), before = classify(r, 1, false, false);
        check(sent.state == "uncertain" && sent.cls == "ended_now" && sent.nextAction.find("may have been charged") != std::string::npos,
              "an ended song is uncertain");
        check(before.state == "refused" && before.nextAction.find("nothing was sent") == 0, "a song that never started was not sent");
        check(sent.runEffect.empty() && before.runEffect.empty(), "the run's own Stop names the end");
    }
    {  // the ended song, and the next start
        Rig r(root / "ended");
        r.planted.endedNow = true;
        check(stopAsked(r.go({})) && r.planted.sent == 1, "ended: the run stops after the ended song");
        const auto states = cellStates(r.run);
        check(states.ok() && states.value()[0].state == "uncertain" && states.value()[1].state == "pending", "ended: song 1 uncertain, song 2 not sent");
        r.planted.endedNow = false;
        r.planted.control = std::make_shared<RunControl>();
        const auto again = r.go({});
        check(again.ok() && again.value().sends == 1 && r.planted.sent == 2, "ended: the next start sends song 2 only");
    }
    {  // the money booked for the ended song stays booked: a cap that has room for one song has none left
        Rig r(root / "booked", 2, usdCaps("1", "0.6").value());
        r.planted.endedNow = true;
        check(stopAsked(r.go({})) && r.planted.sent == 1, "booked: ended");
        r.planted.endedNow = false;
        r.planted.control = std::make_shared<RunControl>();
        const auto again = r.go({});
        check(again.ok() && again.value().code == "factory.cap_usd" && r.planted.sent == 1, "booked: the ended song counts against the cap");
    }
    {  // the only song: still a stop
        Rig r(root / "only", 1);
        r.planted.endedNow = true;
        check(stopAsked(r.go({})) && r.planted.sent == 1, "only: the run is called stopped, too");
        RunOptions again;
        again.rerunCell = 1;
        const auto asked = r.go(again);
        check(!asked.ok() && asked.error().code == "factory.rerun_uncertain" && r.planted.sent == 1, "only: an ended song is sent again only with a yes");  // MG-4409
        again.acceptUncertain = true;
        check(stopAsked(r.go(again)), "only: an ended rerun as well");
    }
    {  // the quiet wait of 30 seconds ends within two
        Rig r(root / "quiet");
        writeFile(root / "quiet" / "tokens" / "QUIET", "x");
        RunOptions o;
        o.quietDir = root / "quiet" / "tokens";
        std::thread key([&r] {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            r.planted.control->stop = true;
        });
        const auto from = std::chrono::steady_clock::now();
        check(stopAsked(r.go(o)) && r.planted.sent == 0, "quiet: stopped, nothing sent");
        check(std::chrono::steady_clock::now() - from < std::chrono::seconds(5), "quiet: seen within five seconds");
        key.join();
    }
    {  // Stop comes while the usage is read, which then gives no figure
        Rig r(root / "usage");
        RunOptions o;
        o.usage = [&r]() -> std::optional<UsageReading> {
            r.planted.control->stop = true;
            return std::nullopt;
        };
        check(stopAsked(r.go(o)) && r.planted.sent == 0, "usage: the end is called Stop, not a missing figure");
    }
    {  // the key's own object: without a press nothing is asked
        std::atomic<bool> stop{false};
        {
            platform::StopKey key(stop, "first", "second");
            check(!platform::StopKey::asked() && !platform::StopKey::endNow(), "key: no press");
            using Press = platform::StopKey::Press;
            platform::StopKey::pressed(Press::Key);
            platform::StopKey::pressed(Press::Key);  // at once: the key is held down
            check(stop && platform::StopKey::asked() && !platform::StopKey::endNow(), "key: the first press stops");
            std::this_thread::sleep_for(std::chrono::milliseconds(1200));
            platform::StopKey::pressed(Press::Key);
            check(platform::StopKey::endNow(), "key: the second press ends");
            platform::StopKey::pressed(Press::Close);  // would end this test if it counted as a third press
        }
        check(!platform::StopKey::asked() && !platform::StopKey::endNow(), "key: released");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_ended_now_check: OK\n");
    return failures == 0 ? 0 : 1;
}
