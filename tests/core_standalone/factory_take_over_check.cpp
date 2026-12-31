// MG-5386 Qt-free check: a new plan takes the surely unsent songs of an old run folder, and no song can be sent from both folders. Real
// runs over a planted route (no program is started, nothing is sent); every start is counted in one file. The program is ended before the
// note is stored in the old folder, between the note and the approval, and after the approval, and then both folders are started, in both
// orders.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

const std::string kProgram(64, 'e');
std::string self;
std::function<void(int song)> onSend;  // called while a song is being "sent"

std::int64_t nowIs() { return static_cast<std::int64_t>(std::time(nullptr)); }
void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) {
    auto j = Json::parse(readFile(p));
    return j.ok() ? j.value() : Json();
}
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

// Every file and folder below `dir` with its bytes.
std::map<std::string, std::string> snapshot(const fs::path& dir) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) out[pathToUtf8(it->path())] = it->is_regular_file() ? readFile(it->path()) : "folder";
    return out;
}

enum class Answer { Song, Broken, NotStarted, Unknown };  // the last two: refused at the look right before the start; Unknown doesn't say that
struct PlantedRoute : Route {
    fs::path starts;
    std::string folder;
    Answer answer = Answer::Song;
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            const PlantedRoute r;
            explicit Sender(const PlantedRoute& route) : r(route) {}
            SendOutcome send(const StructuredRequest&, const fs::path& attemptDir) override {
                const int song = std::atoi(pathToUtf8(attemptDir.parent_path().filename()).c_str());
                std::ofstream(r.starts, std::ios::app) << r.folder << " " << song << "\n";
                if (onSend) onSend(song);
                SendOutcome o;
                if (r.answer == Answer::NotStarted || r.answer == Answer::Unknown) {
                    const auto refused = lastLook ? lastLook() : std::nullopt;
                    check(refused.has_value(), "the look right before the start refuses song " + std::to_string(song));
                    o.response.failure = makeFailure(FailureKind::PolicyRefused, "cli.planted", "planted");
                    if (r.answer == Answer::NotStarted && refused) {  // as the real route does
                        o.response.failure = makeFailure(FailureKind::PolicyRefused, refused->code, refused->message);
                        o.reachedModel = false;
                    }
                    return o;
                }
                if (r.answer == Answer::Broken) {
                    o.response.failure = makeFailure(FailureKind::Network, "cli.network", "planted");
                } else {
                    o.response.ok = true;
                    o.response.text = "SONG \"x\"\nEND OF SONG\n";
                    o.response.isMock = true;
                }
                o.reachedModel = true;
                return o;
            }
        };
        return std::make_unique<Sender>(*this);
    }
};

// One old folder with four songs: 1 sent, 2 uncertain, 3 and 4 unsent.
struct Place {
    fs::path root;
    fs::path old() const { return root / "old"; }
    fs::path fresh(const std::string& name = "new") const { return root / name; }
    fs::path store() const { return root / "consent-store.json"; }
    Arm arm() const {
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        return parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
    }
    static std::vector<Cell> songs() {
        std::vector<Cell> v;
        for (int i = 1; i <= 4; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 100 + i});
        return v;
    }
    RouteResolver resolver(Answer answer = Answer::Song) const {
        return [this, answer](const Arm&, const fs::path& run) -> Result<std::unique_ptr<Route>> {
            auto r = std::make_unique<PlantedRoute>();
            r->starts = root / "starts.txt";
            r->folder = pathToUtf8(run.filename());
            r->answer = answer;
            return std::unique_ptr<Route>(std::move(r));
        };
    }
    void fill(RunOptions& o) const {
        o.programSha256 = kProgram;
        o.consentStore = store();
        o.usage = [] { return std::optional<UsageReading>(UsageReading{1, 1, nowIs(), "reader"}); };
    }
    Result<RunResult> go(const fs::path& run, RunOptions o = {}, Answer answer = Answer::Song) const {
        o.runDir = run;
        o.jobs = 1;
        fill(o);
        return runFactory(arm(), songs(), "pool-sha", resolver(answer), o);
    }
    Status approve(const fs::path& run) const { return writeConsent(run, planSha256(readJson(run / "run.json")), nowIs(), kProgram, store()); }
    Result<UnsentPlan> unsent(const fs::path& run, const std::string& poolSha = "pool-sha") const { return planUnsentFrom(old(), run, poolSha, songs(), "mock", nowIs()); }
    // `factory plan --unsent-from old --run run`
    bool plan(const fs::path& run) const {
        const auto from = unsent(run);
        if (!from.ok()) return false;
        RunOptions o;
        o.dryRun = true;
        o.takenFrom = from.value().takenFrom;
        return go(run, o).ok();
    }
    std::vector<std::string> starts() const {
        std::vector<std::string> out;
        std::ifstream in(root / "starts.txt");
        for (std::string line; std::getline(in, line);) out.push_back(line);
        return out;
    }
    int startsOf(int song) const {
        int n = 0;
        for (const auto& line : starts()) n += line.substr(line.find(' ') + 1) == std::to_string(song);
        return n;
    }
    int startsIn(const std::string& folder) const {
        int n = 0;
        for (const auto& line : starts()) n += line.substr(0, line.find(' ')) == folder;
        return n;
    }
};

Place place(const fs::path& root) {
    const Place p{root};
    RunOptions dry, one;
    dry.dryRun = true;
    one.capCells = 1;
    check(p.go(p.old(), dry).ok() && p.approve(p.old()).ok(), "the old folder is planned and approved");
    (void)p.go(p.old(), one);
    (void)p.go(p.old(), one, Answer::Broken);
    const SongGroups g = songGroups(p.old(), nowIs());
    check(songRanges(g.sent) == "1" && songRanges(g.uncertain) == "2" && songRanges(g.unsent) == "3-4" && p.starts().size() == 2,
          "the old folder: sent " + songRanges(g.sent) + ", uncertain " + songRanges(g.uncertain) + ", unsent " + songRanges(g.unsent));
    return p;
}
std::string codeOf(const Result<RunResult>& r) { return r.ok() ? r.value().code : r.error().code; }
std::string textOf(const Result<RunResult>& r) { return r.ok() ? r.value().message : r.error().message; }

void planTakesThem(const fs::path& root) {
    const Place p = place(root / "a");
    const fs::path neu = p.fresh();
    const auto untouched = snapshot(p.old());
    const auto from = p.unsent(neu);
    check(from.ok() && songRanges(from.value().uncertain) == "2" && !fs::exists(neu), "the uncertain song is named, and looking makes no plan");
    check(p.plan(neu), "the new plan");
    const Json pin = readJson(neu / "run.json");
    check(pin["cells"].size() == 2 && pin["cells"].asArray()[0]["number"].asInt() == 3 && pin["cells"].asArray()[1]["number"].asInt() == 4,
          "the plan holds songs 3 and 4 only: " + pin["cells"].dump());
    check(pin["taken_from"]["songs"].dump() == "[3,4]" && pin["taken_from"]["plan_sha256"].asString() == planSha256(readJson(p.old() / "run.json")),
          "the plan names the old one: " + pin["taken_from"].dump());
    for (const char* song : {"cells/003/request.txt", "cells/004/request.txt"})
        check(!readFile(neu / song).empty() && readFile(neu / song) == readFile(p.old() / song), std::string("the same text: ") + song);
    check(snapshot(p.old()) == untouched, "looking and planning change no file of the old folder");
    const std::string sha = planSha256(pin);
    RunOptions dry;
    dry.dryRun = true;
    const auto again = p.go(neu, dry);
    check(again.ok() && again.value().planSha256 == sha, "the same song list again keeps the plan: " + textOf(again));
    check(p.plan(neu) && planSha256(readJson(neu / "run.json")) == sha, "the same command again keeps the plan");
    const auto early = p.go(neu);
    check(!early.ok() && early.error().code == "consent.required" && p.starts().size() == 2, "nothing is sent before the new plan is approved: " + textOf(early));
    const Status yes = p.approve(neu);
    check(yes.ok(), "the approval" + (yes.ok() ? std::string() : ": " + yes.error().message));
    (void)p.go(neu);
    check(p.startsIn("new") == 2 && p.startsOf(3) == 1 && p.startsOf(4) == 1, "the new folder sends songs 3 and 4 once each");
    check(p.approve(neu).ok(), "a second approval goes through");
}

void planRefused(const fs::path& root) {
    const auto refused = [&](const std::string& what, const Result<UnsentPlan>& r, const std::string& text) {
        check(!r.ok() && r.error().code == "factory.unsent_from" && has(r.error().message, text), what + ": " + (r.ok() ? "taken" : r.error().code + " " + r.error().message));
    };
    const Place p = place(root / "a");
    refused("another song list", p.unsent(p.fresh(), "other"), "was planned with another song list");
    refused("the same folder", p.unsent(p.old()), "names the new run folder itself");
    refused("no run folder", planUnsentFrom(p.root / "nothing", p.fresh(), "pool-sha", Place::songs(), "mock", nowIs()), "is not a factory run folder");
    auto other = Place::songs();
    other[2].brief += " in a minor key";
    refused("another text", planUnsentFrom(p.old(), p.fresh(), "pool-sha", other, "mock", nowIs()), "song 3");
    const std::string t = std::to_string(nowIs());
    writeFile(p.old() / "runner.lock", R"({"pid":1,"start_time":"s","host":"another-host","owner":"1-1","epoch":9,"started_at":)" + t + R"(,"heartbeat_at":)" + t + "}");
    refused("a folder in use", p.unsent(p.fresh()), "is in use now");
    writeFile(p.old() / "runner.lock", "{");
    refused("a lock that can't be read", p.unsent(p.fresh()), "is in use now");
    const Place real = place(root / "real");
    Json pin = readJson(real.old() / "run.json");
    pin["arm"]["route"] = Json("cli");
    writeFile(real.old() / "run.json", pin.dump());
    refused("a plan with mock answers", real.unsent(real.fresh()), "a mock plan can't take songs from a real one");
    const Place q = place(root / "b");
    (void)q.go(q.old());
    refused("nothing unsent", q.unsent(q.fresh()), "is surely unsent");
}

void approvalRefused(const fs::path& root) {
    const auto refused = [](const Place& p, const fs::path& neu, const std::string& what, const std::string& text) {
        const std::size_t before = p.starts().size();
        const Status s = p.approve(neu);
        check(!s.ok() && s.error().code == "factory.unsent_from" && has(s.error().message, text), what + ": " + (s.ok() ? "approved" : s.error().code + " " + s.error().message));
        const auto r = p.go(neu);
        check(!fs::exists(neu / "consent.json") && codeOf(r) == "consent.required" && p.starts().size() == before, what + ": nothing is approved or sent");
    };
    {
        const Place p = place(root / "sent");
        check(p.plan(p.fresh()), "the plan");
        RunOptions one;
        one.capCells = 1;
        (void)p.go(p.old(), one);
        check(p.startsOf(3) == 1, "the old folder sends song 3 after the plan was made");
        refused(p, p.fresh(), "a song was sent meanwhile", "song 3 of ");
        (void)p.go(p.old());
        check(p.startsOf(4) == 1, "the old folder stays open after a refused approval");
    }
    {
        const Place p = place(root / "two");
        check(p.plan(p.fresh()) && p.plan(p.fresh("second")), "two plans want the same songs");
        check(p.approve(p.fresh()).ok(), "the first one is approved");
        refused(p, p.fresh("second"), "the second one", "are in the plan ");
        std::error_code ec;
        fs::rename(p.fresh(), p.fresh("moved"), ec);
        check(!ec && p.approve(p.fresh("moved")).ok(), "a folder that was approved once can be moved and approved again");
    }
    {
        const Place p = place(root / "place");  // another folder lies where the old one was
        check(p.plan(p.fresh()), "the plan");
        Json pin = readJson(p.old() / "run.json"), id = readJson(p.old() / kRunIdFile);
        const std::string pinText = readFile(p.old() / "run.json"), idText = readFile(p.old() / kRunIdFile);
        pin["pilot"] = Json(1);
        writeFile(p.old() / "run.json", pin.dump());
        refused(p, p.fresh(), "another plan in the old place", "isn't the run folder");
        writeFile(p.old() / "run.json", pinText);
        id["run_id"] = Json("run-other");
        writeFile(p.old() / kRunIdFile, id.dump());
        refused(p, p.fresh(), "the same plan in another folder", "isn't the run folder");
        writeFile(p.old() / kRunIdFile, idText);
        check(p.approve(p.fresh()).ok(), "NOT: the old folder itself");
    }
    {
        const Place p = place(root / "note");
        const std::string consent = readFile(p.old() / "consent.json"), other = R"({"at":1,"plan_sha256":"p","run":"X","run_id":"r","songs":[2]})";
        writeFile(p.old() / kTakenOverFile, R"({"schema":"mg.factory.taken_over/1","plans":[)" + other + "]}");
        check(p.plan(p.fresh()), "the plan");
        const std::string kept = readFile(p.old() / kTakenOverFile);
        writeFile(p.old() / kTakenOverFile, "{");
        refused(p, p.fresh(), "a damaged note", "can't be read");
        check(readFile(p.old() / kTakenOverFile) == "{", "a damaged note is never replaced by a new one");
        writeFile(p.old() / kTakenOverFile, kept);
        check(p.approve(p.fresh()).ok(), "the approval");
        const Json note = readJson(p.old() / kTakenOverFile);
        check(note["plans"].size() == 2 && note["plans"].asArray()[0] == Json::parse(other).value(), "the entry of the other plan stays: " + note.dump());
        check(readFile(p.old() / kTakenOverCopy) == readFile(p.old() / kTakenOverFile), "a copy of the note lies beside it");
        check(!fs::exists(p.old() / "consent.json") && readFile(p.old() / "consent.before-taken-over-1.json") == consent, "the old approval is withdrawn and kept under another name");
        const auto before = snapshot(p.old());
        check(p.approve(p.old()).ok() && p.approve(p.fresh()).ok(), "both folders are approved again");
        auto after = snapshot(p.old());
        check(after.erase(pathToUtf8(p.old() / kApprovalAfterTakeOver)) == 1 && after == before, "approving again when all is in place changes nothing in the old folder");
        check(!fs::exists(p.old() / "consent.json"), "the old folder's new approval has a name that older programs don't read");
        fs::create_directory(p.old() / "runner.lock.claim");  // as in a folder that can only be read: nothing can be claimed
        check(p.approve(p.fresh()).ok(), "approving again needs nothing from the old folder when all is in place");
        std::error_code ec;
        fs::remove(p.old() / "runner.lock.claim", ec);
        fs::remove(p.old() / kTakenOverCopy, ec);
        platform::setSaveFaultForTest(platform::SaveStep::Replace, kTakenOverFile);
        const bool again = p.approve(p.fresh()).ok();
        platform::setSaveFaultForTest(platform::SaveStep::None);
        check(!ec && again && fs::exists(p.old() / kTakenOverCopy), "only what is missing is written");
    }
    {
        const Place p = place(root / "disk");  // a disk that can't rename without replacing
        const std::string consent = readFile(p.old() / "consent.json");
        writeFile(p.old() / "consent.before-taken-over-1.json", "earlier");
        check(moveApprovalAside(p.old(), true).ok() && !fs::exists(p.old() / "consent.json") && readFile(p.old() / "consent.before-taken-over-1.json") == "earlier" &&
                  readFile(p.old() / "consent.before-taken-over-2.json") == consent,
              "the approval is moved aside there too, whole, and replaces nothing");
    }
    {
        const Place p = place(root / "write");
        check(p.plan(p.fresh()), "the plan");
        platform::setSaveFaultForTest(platform::SaveStep::Replace, kTakenOverFile);
        refused(p, p.fresh(), "the note can't be written", "could not be written");
        platform::setSaveFaultForTest(platform::SaveStep::None);
        writeFile(p.old() / "runner.lock", "{");
        refused(p, p.fresh(), "the old folder is in use", "is in use now");
        std::error_code ec;
        fs::remove(p.old() / "runner.lock", ec);
        fs::rename(p.old(), p.root / "away", ec);
        refused(p, p.fresh(), "the old folder is gone", "isn't the run folder");
    }
}

// `factory plan --cap-usd-eq` on the new folder changes its plan, so it needs another approval; the songs stay its own.
void newCap(const fs::path& root) {
    const auto cap = [](const Place& p, const char* usd) {
        RunOptions o;
        o.dryRun = o.replanCaps = true;
        o.caps = usdCaps(usd, "7").value();
        const std::string before = planSha256(readJson(p.fresh() / "run.json"));
        const auto r = p.go(p.fresh(), o);
        check(r.ok() && planSha256(readJson(p.fresh() / "run.json")) != before, std::string("the plan gets the cap ") + usd + ": " + textOf(r));
        const std::size_t starts = p.starts().size();
        const auto early = p.go(p.fresh());
        check(!early.ok() && p.starts().size() == starts, "nothing is sent before the plan with the new cap is approved: " + codeOf(early) + " " + textOf(early));
    };
    const auto approved = [](const Place& p, const std::string& what) {
        const Status s = p.approve(p.fresh());
        check(s.ok(), what + (s.ok() ? std::string() : ": " + s.error().message));
        const Json note = readJson(p.old() / kTakenOverFile);
        check(note["plans"].size() == 1 && note["plans"].asArray()[0]["plan_sha256"].asString() == planSha256(readJson(p.fresh() / "run.json")) &&
                  readFile(p.old() / kTakenOverCopy) == readFile(p.old() / kTakenOverFile),
              what + ": the note has one entry, for the plan that was approved last: " + note.dump());
    };
    RunOptions one;
    one.capCells = 1;
    const Place p = place(root / "cap");
    check(p.plan(p.fresh()), "the plan");
    approved(p, "the first approval");
    cap(p, "50");
    approved(p, "the approval with a cap");
    check(!p.go(p.old()).ok() && p.starts().size() == 2, "the old folder still sends nothing");
    (void)p.go(p.fresh(), one);
    check(p.startsIn("new") == 1, "the new folder sends the first song");
    cap(p, "60");
    approved(p, "another cap between two songs");
    (void)p.go(p.fresh());
    check(p.startsIn("new") == 2 && p.startsOf(3) == 1 && p.startsOf(4) == 1, "each song is started once in all");

    // NOT: another folder that lies in the new folder's place, with a plan for the same songs.
    const Place q = place(root / "cap-place");
    std::error_code ec;
    const auto made = [&](const char* folder) { return readJson(q.fresh(folder) / kRunIdFile)["created_utc"].asString(); };
    for (int k = 0; k < 20; ++k) {  // both in one second: the time alone must not make them the same
        fs::remove_all(q.fresh(), ec);
        fs::remove_all(q.fresh("second"), ec);
        check(q.plan(q.fresh()) && q.plan(q.fresh("second")), "two plans");
        if (made("new") == made("second")) break;
    }
    check(!made("new").empty() && made("new") == made("second"), "two plans of the same second");
    check(q.approve(q.fresh()).ok(), "one of them is approved");
    fs::rename(q.fresh(), q.root / "away", ec);
    if (!ec) fs::rename(q.fresh("second"), q.fresh(), ec);
    const auto untouched = snapshot(q.old());
    const Status s = q.approve(q.fresh());
    check(!ec && !s.ok() && s.error().code == "factory.unsent_from" && has(s.error().message, "are in the plan ") && snapshot(q.old()) == untouched && !q.go(q.fresh()).ok() && q.starts().size() == 2,
          "another folder in the same place is refused: " + (s.ok() ? std::string("approved") : s.error().message));
}

// The old folder after the approval. Each of the three looks (before the run, before a song is booked, right before its start) has a case of
// its own that the other two don't catch.
void oldFolderIsClosed(const fs::path& root) {
    const Place p = place(root / "a");
    check(p.plan(p.fresh()) && p.approve(p.fresh()).ok() && p.approve(p.old()).ok(), "the new plan is approved, and the old one again");
    const auto untouched = snapshot(p.old());
    const auto closed = [&](const std::string& what, const RunOptions& o) {
        const auto r = p.go(p.old(), o);
        check(!r.ok() && r.error().code == "factory.songs_taken_over" && has(textOf(r), pathToUtf8(p.fresh().filename())) && has(textOf(r), "nothing was sent") &&
                  p.starts().size() == 2 && snapshot(p.old()) == untouched,
              what + ": the run doesn't even begin: " + codeOf(r) + " " + textOf(r));
    };
    closed("run", {});
    RunOptions rerun, only;
    only.onlyCell = 4;
    closed("one position of an interleave", only);
    const SongGroups g = songGroups(p.old(), nowIs());
    check(g.unsent.empty() && songRanges(g.taken) == "3-4" && songRanges(g.uncertain) == "2", "taken songs aren't listed as unsent");
    rerun.rerunCell = 1;
    (void)p.go(p.old(), rerun);
    check(p.startsOf(1) == 2, "NOT: a rerun of the sent song 1 goes on as before");

    const std::string note = R"({"schema":"mg.factory.taken_over/1","plans":[{"run":"X","run_id":"r","plan_sha256":"p","songs":[3,4],"at":1}]})";
    const Place q = place(root / "during");
    onSend = [&](int song) {
        if (song == 3) writeFile(q.old() / kTakenOverFile, note);
    };
    const auto during = q.go(q.old());
    onSend = nullptr;
    check(q.startsOf(3) == 1 && q.startsOf(4) == 0 && codeOf(during) == "factory.songs_taken_over" && !fs::exists(attemptFolder(q.old(), 4, 1)),
          "a note that comes while song 3 runs: song 4 isn't even booked: " + codeOf(during) + " " + textOf(during));

    const Place l = place(root / "last");
    platform::setBeforeSaveForTest("record.json", [&] { writeFile(l.old() / kTakenOverFile, note); });  // song 3 is being booked
    const auto last = l.go(l.old());
    platform::setBeforeSaveForTest({}, nullptr);
    check(fs::exists(attemptFolder(l.old(), 3, 1)) && l.starts().size() == 2 && codeOf(last) == "factory.songs_taken_over",
          "a note that comes after song 3 was booked: it isn't started: " + codeOf(last) + " " + textOf(last));

    // The route's own look refuses song 3. Only when the route says that nothing started does the song count as not sent.
    for (const bool known : {true, false}) {
        const Place h = place(root / (known ? "held" : "unknown"));
        onSend = [&](int) { writeFile(h.old() / kTakenOverFile, note); };
        const auto held = h.go(h.old(), {}, known ? Answer::NotStarted : Answer::Unknown);
        onSend = nullptr;
        const Json rec = readJson(attemptFolder(h.old(), 3, 1) / "record.json");
        const SongGroups now = songGroups(h.old(), nowIs());
        const int counted = known ? 0 : 1;
        check(held.ok() && held.value().sends == counted && held.value().songsSent == counted && (rec["sent"].isBool() && !rec["sent"].asBool()) == known &&
                  has(textOf(held), "Song 3 was not sent") == known && songRanges(now.taken) == (known ? "3-4" : "4") && songRanges(now.uncertain) == (known ? "2" : "2-3") && h.startsOf(4) == 0,
              std::string(known ? "it says that song 3 never started" : "nobody says whether song 3 started") + ": " + codeOf(held) + " " + textOf(held) + "; uncertain " + songRanges(now.uncertain) + "; " + rec.dump());
    }

    // The old folder is approved again in the very moment in which its songs are taken over.
    const Place m = place(root / "moment");
    platform::setBeforeSaveForTest("consent.json", [&] { writeFile(m.old() / kTakenOverFile, note); });
    const Status moment = m.approve(m.old());
    platform::setBeforeSaveForTest({}, nullptr);
    check(!moment.ok() && moment.error().code == "consent.mismatch" && has(moment.error().message, "another plan took songs of this folder over in this moment") &&
              !fs::exists(m.old() / "consent.json") && !fs::exists(m.old() / kApprovalAfterTakeOver),
          "no approval stays that an older program could send with: " + (moment.ok() ? std::string("approved") : moment.error().code + " " + moment.error().message));
    check(m.approve(m.old()).ok() && !fs::exists(m.old() / "consent.json") && fs::exists(m.old() / kApprovalAfterTakeOver), "the next approval has the new name");

    const Place k = place(root / "locked");  // song 4 is only free again, and taken, when the run has its lock
    const fs::path four = attemptFolder(k.old(), 4, 1);
    std::error_code ec;
    fs::create_directories(four.parent_path(), ec);
    fs::copy(attemptFolder(k.old(), 1, 1), four, fs::copy_options::recursive, ec);
    Json rec = readJson(four / "record.json");
    rec["cell"] = Json(4);
    writeFile(four / "record.json", rec.dump());
    platform::setBeforeSaveForTest("runner.lock", [&] {
        fs::remove_all(four, ec);
        writeFile(k.old() / kTakenOverFile, R"({"schema":"mg.factory.taken_over/1","plans":[{"run":"X","run_id":"r","plan_sha256":"p","songs":[4],"at":1}]})");
    });
    const auto locked = k.go(k.old());
    platform::setBeforeSaveForTest({}, nullptr);
    check(!ec && k.starts().size() == 2 && codeOf(locked) == "factory.songs_taken_over", "the songs are looked at again with the lock held: " + codeOf(locked) + " " + textOf(locked));

    const Place u = place(root / "unreadable");
    writeFile(u.old() / kTakenOverFile, "{");
    const auto r = u.go(u.old());
    check(codeOf(r) == "factory.taken_over_unreadable" && u.starts().size() == 2, "with a damaged note nothing is sent: " + codeOf(r) + " " + textOf(r));
}

// The new folder sends only while the old one still names it.
void newFolderAsks(const fs::path& root) {
    std::error_code ec;
    const auto lost = [](const Place& p, const fs::path& run, const std::string& what, std::size_t starts) {
        const auto untouched = snapshot(run);
        const auto r = p.go(run);
        check(!r.ok() && codeOf(r) == "factory.take_over_lost" && p.starts().size() == starts && snapshot(run) == untouched, what + ", the run doesn't even begin" + ": " + codeOf(r) + " " + textOf(r));
    };
    const auto approved = [](const fs::path& where) {
        const Place p = place(where);
        check(p.plan(p.fresh()) && p.approve(p.fresh()).ok(), "the new plan is approved");
        return p;
    };
    {
        const Place p = approved(root / "deleted");
        fs::remove(p.old() / kTakenOverFile, ec);
        lost(p, p.fresh(), "the note is gone", 2);
        check(p.approve(p.old()).ok() && codeOf(p.go(p.old())) == "factory.taken_over_unreadable", "its copy shows that there was a note, so the old folder sends nothing");
        fs::copy_file(p.old() / kTakenOverCopy, p.old() / kTakenOverFile, ec);
        check(!ec && codeOf(p.go(p.old())) == "factory.songs_taken_over", "the copy put back is a whole note");
        fs::remove(p.old() / kTakenOverFile, ec);
        fs::remove(p.old() / kTakenOverCopy, ec);
        lost(p, p.fresh(), "the note and its copy are gone", 2);
        check(p.approve(p.fresh()).ok() && fs::exists(p.old() / kTakenOverFile) && !fs::exists(p.old() / "consent.json"), "approving again writes the note again and withdraws the old approval");
        (void)p.go(p.fresh());
        check(p.startsIn("new") == 2, "then the new folder sends");
    }
    {
        const Place p = approved(root / "during");
        onSend = [&](int song) {
            if (song != 3) return;
            fs::remove(p.old() / kTakenOverFile, ec);
            fs::remove(p.old() / kTakenOverCopy, ec);
        };
        const auto r = p.go(p.fresh());
        onSend = nullptr;
        check(p.startsOf(3) == 1 && p.startsOf(4) == 0 && codeOf(r) == "factory.take_over_lost", "the note goes away while song 3 runs: " + codeOf(r) + " " + textOf(r));
    }
    {
        const Place p = approved(root / "copied");
        fs::copy(p.fresh(), p.fresh("copy"), fs::copy_options::recursive, ec);
        lost(p, p.fresh("copy"), "a copy of the new folder beside it", 2);
        const auto isCopy = [&](const std::string& what) {
            const auto untouched = snapshot(p.root);
            const Status s = p.approve(p.fresh("copy"));
            check(!s.ok() && s.error().code == "factory.unsent_from" && has(s.error().message, "this plan was approved in " + fullPlace(p.fresh()) + " already, and that folder is still there, so this one is a copy") &&
                      snapshot(p.root) == untouched,
                  what + ": " + (s.ok() ? std::string("approved") : s.error().message));
        };
        isCopy("the copy can't be approved while the first one is there");
        fs::rename(p.old(), p.root / "away", ec);
        lost(p, p.fresh("copy"), "a copy when the old folder isn't there any more", 2);
        lost(p, p.fresh(), "the old folder isn't where the approval says", 2);
        isCopy("nor can the copy be approved then");
        check(!ec && p.approve(p.fresh()).ok(), "NOT: approved again when the old folder isn't there any more");
        fs::copy(p.fresh(), p.fresh("late"), fs::copy_options::recursive, ec);
        lost(p, p.fresh("late"), "a copy of the folder that was approved without the old one", 2);
        (void)p.go(p.fresh());
        check(p.startsIn("new") == 2, "NOT: a run when the old folder isn't there any more");
    }
    {
        const Place p = approved(root / "moved");
        fs::copy(p.fresh(), p.fresh("copy"), fs::copy_options::recursive, ec);
        fs::rename(p.fresh(), p.fresh("elsewhere"), ec);
        lost(p, p.fresh("copy"), "a copy when the first one was moved", 2);
        lost(p, p.fresh("elsewhere"), "the new folder was moved after its approval", 2);
        check(!ec && p.approve(p.fresh("elsewhere")).ok(), "it is approved again in its new place");
        lost(p, p.fresh("copy"), "the copy stays closed", 2);
        (void)p.go(p.fresh("elsewhere"));
        check(p.startsIn("elsewhere") == 2 && p.startsOf(3) == 1, "then it sends");
        fs::rename(p.fresh("elsewhere"), p.root / "gone", ec);
        if (!ec) fs::rename(p.fresh("copy"), p.fresh(), ec);  // the place that the copy's approval names
        check(!ec, "the copy is put into the first place");
        lost(p, p.fresh(), "a copy in the first place, when the songs were sent from the second one", 4);
    }
    for (const bool answered : {true, false}) {   // the old folder started a taken song all the same (an older MidiGenesis)
        const Place p = approved(root / (answered ? "older" : "older-uncertain"));
        const std::string note = readFile(p.old() / kTakenOverFile);
        fs::remove(p.old() / kTakenOverFile, ec);
        fs::remove(p.old() / kTakenOverCopy, ec);
        RunOptions one;
        one.capCells = 1;
        check(p.approve(p.old()).ok(), "the old folder is approved again");
        (void)p.go(p.old(), one, answered ? Answer::Song : Answer::Broken);
        writeFile(p.old() / kTakenOverFile, note);
        const SongGroups g = songGroups(p.old(), nowIs());
        if (answered)
            check(songRanges(g.sent) == "1, 3" && songRanges(g.taken) == "4" && has(g.takenStarted, "song 3 was sent from this folder all the same; its answer is in ") && has(g.takenStarted, "reply.txt"),
                  "song 3 is shown as sent, with its answer: sent " + songRanges(g.sent) + ", " + g.takenStarted);
        else
            check(songRanges(g.sent) == "1" && songRanges(g.uncertain) == "2-3" && songRanges(g.taken) == "4" &&
                      g.takenStarted == "; song 3 was started from this folder all the same, and it isn't known whether it was sent",
                  "song 3 is shown as uncertain: sent " + songRanges(g.sent) + ", uncertain " + songRanges(g.uncertain) + g.takenStarted);
        const Status s = p.approve(p.fresh());
        check(!s.ok() && has(s.error().message, "song 3 of "), "the new plan isn't approved again: " + (s.ok() ? std::string("approved") : s.error().message));
        const auto r = p.go(p.fresh());
        check(codeOf(r) == "factory.take_over_lost" && has(textOf(r), "song 3 may have been sent") && p.startsOf(3) == 1, "nor does it send with its first approval: " + codeOf(r) + " " + textOf(r));
    }
}

void interleaved(const fs::path& root) {
    const Place p{root};
    fs::create_directories(root);
    const auto plan = parseInterleave(Json(JsonObject{{"schema", Json(kInterleaveSchema)}, {"order_seed", Json(5)},
                                                      {"runs", Json(JsonArray{Json(JsonObject{{"name", Json("A")}, {"arm", Json("a.json")}, {"pool", Json("a.pool")}, {"run", Json("old")}}),
                                                                              Json(JsonObject{{"name", Json("B")}, {"arm", Json("a.json")}, {"pool", Json("b.pool")}, {"run", Json("other")}})})}}),
                                      root, "sha");
    JsonArray positions;  // after three songs the next one is a song of the other run
    for (const auto& [run, song] : std::vector<std::pair<const char*, int>>{{"A", 1}, {"A", 2}, {"B", 1}, {"B", 2}, {"B", 3}, {"B", 4}, {"A", 3}, {"A", 4}})
        positions.push_back(Json(JsonObject{{"position", Json(static_cast<int>(positions.size()) + 1)}, {"run", Json(run)}, {"cell", Json(song)}}));
    const Json order(JsonObject{{"schema", Json("mg.factory.order/1")}, {"positions", Json(std::move(positions))}});
    if (!plan.ok()) return check(false, "the interleave: " + plan.error().message);
    const RunLoader load = [&](const InterleaveRun&) -> Result<LoadedRun> {
        LoadedRun l;
        l.arm = p.arm();
        l.cells = Place::songs();
        l.poolSha256 = "pool-sha";
        return l;
    };
    const auto go = [&](bool dry, std::optional<int> cap) {
        InterleaveOptions o;
        o.outDir = root / "il";
        o.dryRun = dry;
        o.capCells = cap;
        o.order = order;
        o.orderFileSha256 = std::string(64, 'd');
        p.fill(o.base);
        return runInterleave(plan.value(), load, p.resolver(), o);
    };
    const auto first = go(true, std::nullopt);
    check(first.ok() && p.approve(root / "old").ok() && p.approve(root / "other").ok(), "the interleave is planned and approved" + (first.ok() ? std::string() : ": " + first.error().message));
    (void)go(false, 3);
    const std::size_t before = p.starts().size();
    check(before == 3 && p.plan(p.fresh()) && p.approve(p.fresh()).ok(), "the unsent songs of one run are taken");
    const auto after = go(false, std::nullopt);
    check(!after.ok() && after.error().code == "factory.songs_taken_over" && p.starts().size() == before,
          "the interleave sends no song of any run: " + (after.ok() ? after.value().message : after.error().code + " " + after.error().message));
}

// A folder that took songs over is planned alone, so an interleave with it is refused before anything is written or sent.
void interleavedNew(const fs::path& root) {
    const Place p = place(root);
    const auto plan = parseInterleave(Json(JsonObject{{"schema", Json(kInterleaveSchema)}, {"order_seed", Json(5)},
                                                      {"runs", Json(JsonArray{Json(JsonObject{{"name", Json("A")}, {"arm", Json("a.json")}, {"pool", Json("a.pool")}, {"run", Json("new")}}),
                                                                              Json(JsonObject{{"name", Json("B")}, {"arm", Json("a.json")}, {"pool", Json("b.pool")}, {"run", Json("other")}})})}}),
                                      root, "sha");
    if (!plan.ok() || !p.plan(p.fresh())) return check(false, "the plans of the interleave");
    const RunLoader load = [&](const InterleaveRun&) -> Result<LoadedRun> {
        LoadedRun l;
        l.arm = p.arm();
        l.cells = Place::songs();
        l.poolSha256 = "pool-sha";
        return l;
    };
    JsonArray positions;
    for (const auto& [run, song] : std::vector<std::pair<const char*, int>>{{"B", 1}, {"B", 2}, {"A", 1}, {"A", 2}, {"B", 3}, {"B", 4}, {"A", 3}, {"A", 4}})
        positions.push_back(Json(JsonObject{{"position", Json(static_cast<int>(positions.size()) + 1)}, {"run", Json(run)}, {"cell", Json(song)}}));
    InterleaveOptions o;
    o.outDir = root / "il";
    o.order = Json(JsonObject{{"schema", Json("mg.factory.order/1")}, {"positions", Json(std::move(positions))}});
    o.orderFileSha256 = std::string(64, 'd');
    p.fill(o.base);
    const std::string before = readFile(p.fresh() / "run.json");
    for (const bool dry : {true, false}) {
        o.dryRun = dry;
        const auto r = runInterleave(plan.value(), load, p.resolver(), o);
        check(!r.ok() && r.error().code == "factory.mixed" && p.starts().size() == 2, "no song of any run is sent: " + (r.ok() ? r.value().message : r.error().code + " " + r.error().message));
    }
    check(readFile(p.fresh() / "run.json") == before && !fs::exists(root / "other"), "the refused interleave writes nothing");
}

// The place that an approval or a note names, and the folder that asks.
void places(const fs::path& root) {
    const fs::path here = root / "here", none = root / "none";
    fs::create_directories(here / "in");
    check(isPlace(fullPlace(here), here) && isPlace(fullPlace(here), here / "in" / "..") && isPlace(pathToUtf8(here / "in" / ".."), here), "one folder, written in two ways");
    check(!isPlace(fullPlace(here), here / "in") && !isPlace("", here) && !isPlace("", none), "NOT: another folder, or no name");
    check(isPlace(fullPlace(none), none) && !isPlace(fullPlace(none), here), "a folder that can't be looked up is compared by its full name");
}

int endedProgram(const fs::path& root, const std::string& point) {
    const auto end = [] { std::_Exit(7); };
    if (point != "after") platform::setBeforeSaveForTest(point == "before" ? kTakenOverFile : point == "copy" ? kTakenOverCopy : "consent.json", end);
    const Place p{root};
    (void)p.approve(p.fresh());
    end();
    return 0;
}

void stops(const fs::path& root) {
    for (const std::string point : {"before", "copy", "between", "after"})
        for (const bool oldFirst : {true, false}) {
            const std::string what = "ended " + point + (oldFirst ? ", old first" : ", new first");
            const Place p = place(root / (point + (oldFirst ? "-old" : "-new")));
            check(p.plan(p.fresh()), what + ": the plan");
            const auto ended = platform::runBounded(self, {"factory_take_over_check", "end", pathToUtf8(p.root), point});
            check(ended.exitCode && *ended.exitCode == 7, what + ": the program ended there: " + ended.out + ended.err + ended.message);
            check(fs::exists(p.old() / kTakenOverFile) == (point != "before") && fs::exists(p.fresh() / "consent.json") == (point == "after"), what + ": the note comes before the approval");
            std::error_code ec;
            if (point == "before" || point == "copy") {
                const auto busy = p.go(p.old());
                check(!busy.ok() && p.starts().size() == 2, what + ": the old folder waits until the claim is old");
                fs::last_write_time(p.old() / "runner.lock.claim", fs::file_time_type::clock::now() - std::chrono::hours(1), ec);
                check(!ec, what + ": the claim that was left behind grows old");
            }
            (void)p.go(oldFirst ? p.old() : p.fresh());
            (void)p.go(oldFirst ? p.fresh() : p.old());
            const int wantOld = point == "before" ? 4 : 2, wantNew = point == "after" ? 2 : 0;
            check(p.startsIn("old") == wantOld && p.startsIn("new") == wantNew,
                  what + ": the old folder started " + std::to_string(p.startsIn("old")) + " songs, the new one " + std::to_string(p.startsIn("new")));
            const Status again = p.approve(p.fresh());
            check(again.ok() == (point != "before") && (!again.ok() || fs::exists(p.old() / kTakenOverCopy)), what + ": the approval after that" + (again.ok() ? std::string() : ": " + again.error().message));
            (void)p.go(oldFirst ? p.old() : p.fresh());
            (void)p.go(oldFirst ? p.fresh() : p.old());
            check(p.startsOf(3) == 1 && p.startsOf(4) == 1, what + ": songs 3 and 4 were started once each in all, not " + std::to_string(p.startsOf(3)) + " and " + std::to_string(p.startsOf(4)));
        }
}

// The new folder of a note that no approval followed: moved, or wanted by another plan.
void neverApproved(const fs::path& root) {
    const Place p = place(root);
    check(p.plan(p.fresh()) && p.plan(p.fresh("second")), "two plans");
    (void)platform::runBounded(self, {"factory_take_over_check", "end", pathToUtf8(p.root), "between"});
    check(p.approve(p.old()).ok(), "the old folder is approved again");
    const auto r = p.go(p.old());
    const Status s = p.approve(p.fresh("second"));
    check(has(textOf(r), "was never approved") && !s.ok() && has(s.error().message, "was never approved"), "both refusals say that the plan was never approved: " + textOf(r) + " / " +
                                                                                                              (s.ok() ? std::string("approved") : s.error().message));
    std::error_code ec;
    fs::rename(p.fresh(), p.fresh("moved"), ec);
    check(!ec && has(textOf(p.go(p.old())), "isn't there any more"), "a folder that is gone is said to be gone: " + textOf(p.go(p.old())));
    check(p.approve(p.fresh("moved")).ok(), "the moved folder can be approved");
    (void)p.go(p.fresh("moved"));
    check(p.startsIn("moved") == 2 && p.startsOf(3) == 1 && p.startsOf(4) == 1, "and sends its songs once");
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_take_over_check, int argc, char** argv) {
    self = argv[0];
    if (argc > 3 && std::string(argv[1]) == "end") return endedProgram(pathFromUtf8(argv[2]), argv[3]);
    const std::string mode = argc > 1 ? argv[1] : "";
    const fs::path root = fs::temp_directory_path() / ("mg_take_over_" + mode + "_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    if (mode == "plan") planTakesThem(root), planRefused(root / "refused"), places(root / "places");
    else if (mode == "approval") approvalRefused(root), newCap(root);
    else if (mode == "old_folder") oldFolderIsClosed(root), interleaved(root / "interleave");
    else if (mode == "new_folder") newFolderAsks(root), interleavedNew(root / "interleave");
    else if (mode == "stops") stops(root), neverApproved(root / "never");
    else check(false, "mode is plan, approval, old_folder, new_folder or stops");
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_take_over_check: OK %s\n", mode.c_str());
    return failures == 0 ? 0 : 1;
}
