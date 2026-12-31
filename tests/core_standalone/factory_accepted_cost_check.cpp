// MG-1376 Qt-free check (backlog.cap_0090.ac01_measure_retrie_accepted_song_cost): the cost per accepted song of planted run
// folders against figures added up by hand: retries, thrown away songs, attempts on another route, picks, attempts without a known
// cost, an attempt whose folder is gone, a stored reply kept by a recovery, a joined reply, a live runner, mock runs. The folder's
// bytes are the same after every report. Nothing is sent and no program is started.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_accepted_cost.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::factory;
using mg::ai::factory::attemptFolder;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::map<std::string, std::string> snapshot(const fs::path& dir) {
    std::map<std::string, std::string> files;
    for (const auto& e : fs::recursive_directory_iterator(dir)) {
        if (!e.is_regular_file()) continue;
        std::ifstream i(e.path(), std::ios::binary);
        files[e.path().lexically_relative(dir).generic_string()] = std::string(std::istreambuf_iterator<char>(i), {});
    }
    return files;
}
bool sameAmount(double a, double b) { return std::fabs(a - b) < 1e-9; }
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

void plan(const fs::path& run, int cells, const std::string& caps = "") {
    std::string rows;
    for (int i = 1; i <= cells; ++i) rows += std::string(i > 1 ? "," : "") + "{\"number\":" + std::to_string(i) + ",\"title\":\"Song " + std::to_string(i) + "\"}";
    writeFile(run / "run.json", std::string("{\"schema\":\"") + ai::factory::kRunSchema + "\",\"cells\":[" + rows + "]" + caps + "}");
}
const std::string kWorstOne = ",\"caps\":{\"usd_eq\":50,\"cell_worst_usd_eq\":1}";
// cost "": the attempt has no settled cost. more: further fields.
void attempt(const fs::path& run, int cell, int k, const std::string& state, const std::string& cost, const std::string& more = ",\"route_match\":true,\"mock\":false") {
    writeFile(attemptFolder(run, cell, k) / "record.json",
              std::string("{\"schema\":\"") + ai::factory::kAttemptSchema + "\",\"cell\":" + std::to_string(cell) + ",\"attempt\":" + std::to_string(k) + ",\"state\":\"" +
                  state + "\"" + (cost.empty() ? ",\"budget\":{\"settled\":false}" : ",\"cost_usd_eq\":" + cost + ",\"budget\":{\"settled\":true}") + more + "}");
}
// The run of the spec's two first stories: 0.60 for song 1 (0.30 its last attempt), 0.55 thrown away, 0.25 on another route.
void storyRun(const fs::path& run) {
    plan(run, 3);
    attempt(run, 1, 1, "refused", "0.10");
    attempt(run, 1, 2, "failed", "0.20");
    attempt(run, 1, 3, "replied", "0.30");
    attempt(run, 2, 1, "refused", "0.15");
    attempt(run, 2, 2, "held", "0.40");
    attempt(run, 3, 1, "replied", "0.25", ",\"route_match\":false,\"mock\":false");
}
void picks(const fs::path& run, const std::string& rows) {
    writeFile(run / "picks.json", "{\"schema\":\"mg.factory.picks/1\",\"picks\":[" + rows + "]}");
}

// The report, and that it left the folder as it was.
AcceptedCostReport read(const fs::path& run, bool usePicks = false) {
    const auto before = snapshot(run);
    auto r = acceptedCosts(run, usePicks);
    check(r.ok(), "the report of " + run.filename().string() + (r.ok() ? "" : ": " + r.error().code + " " + r.error().message));
    check(snapshot(run) == before, "the files of " + run.filename().string() + " are the same after the report");
    return r.ok() ? r.value() : AcceptedCostReport{};
}
std::string codeOf(const fs::path& run, bool usePicks = false) {
    const auto r = acceptedCosts(run, usePicks);
    return r.ok() ? "" : r.error().code;
}

// What is wrong in a report of storyRun, against the figures added up by hand; empty when all are right.
std::string wrongInStory(const AcceptedCostReport& r) {
    if (r.songs.size() != 2) return "not two songs";
    if (!sameAmount(r.songs[0].song.usdEq, 0.60)) return "song 1 is " + std::to_string(r.songs[0].song.usdEq) + ", not 0.60";
    if (r.songs[0].song.attempts != 3) return "song 1 is not three attempts";
    if (!sameAmount(r.songs[1].song.usdEq, 0.25)) return "song 3 is not 0.25";
    if (!sameAmount(r.total.usdEq, 1.40)) return "the total is " + std::to_string(r.total.usdEq) + ", not 1.40";
    return r.total.attempts == 6 ? "" : "the total is not six attempts";
}

void songsAndRun(const fs::path& root) {
    const fs::path run = root / "story";
    storyRun(run);
    auto r = read(run);
    check(r.songs.size() == 2 && r.cells == 3, "songs 1 and 3 are accepted");
    if (r.songs.size() != 2) return;
    check(wrongInStory(r).empty(), "the report is right: " + wrongInStory(r));
    // US1 scenario 3, SC-002: reports made up here that count only the accepted attempts, per song and in the total. Neither passes.
    AcceptedCostReport onlyAccepted = r;
    for (auto& s : onlyAccepted.songs) s.song = s.acceptedAttempt;
    check(wrongInStory(onlyAccepted) == "song 1 is 0.300000, not 0.60", "only the accepted attempt of a song: " + wrongInStory(onlyAccepted));
    AcceptedCostReport onlyAcceptedTotal = r;
    onlyAcceptedTotal.total = r.songs[0].acceptedAttempt;
    onlyAcceptedTotal.total.usdEq += r.songs[1].acceptedAttempt.usdEq;
    onlyAcceptedTotal.total.attempts += r.songs[1].acceptedAttempt.attempts;
    check(wrongInStory(onlyAcceptedTotal) == "the total is 0.550000, not 1.40", "only the accepted attempts in the total: " + wrongInStory(onlyAcceptedTotal));
    check(sameAmount(r.songs[0].song.usdEq, 0.60) && r.songs[0].song.attempts == 3 && sameAmount(r.songs[0].acceptedAttempt.usdEq, 0.30), "song 1: 0.60 with its two retries, 0.30 alone");
    check(r.songs[1].cell == 3 && sameAmount(r.songs[1].song.usdEq, 0.25) && sameAmount(r.songs[1].acceptedAttempt.usdEq, 0.25), "song 3: 0.25 and 0.25");
    check(sameAmount(r.total.usdEq, 1.40) && r.total.attempts == 6 && sameAmount(r.discards.usdEq, 0.55) && r.discards.attempts == 2 && r.discardedCells == 1, "total 1.40, thrown away 0.55");
    check(sameAmount(r.fallbacks.usdEq, 0.25) && r.fallbacks.attempts == 1, "one attempt on another route, 0.25");
    const Json j = acceptedCostJson(r, "story");
    check(sameAmount(j["per_accepted_song"]["usd_eq"].asDouble(), 0.70) && !j["per_accepted_song"]["at_most"].asBool(true) && !j["per_accepted_song"]["at_least"].asBool(true) &&
              j["accepted"].asInt() == 2 && j["songs"].size() == 2 && j["unit"].asString() == kUsdEqLabel,
          "JSON: 0.70 per accepted song");
    const std::string text = acceptedCostText(r);
    check(has(text, "USD-eq (API price estimate, not a bill)") && has(text, "delivered songs 2 of 3") && has(text, "per delivered song 0.700000 USD-eq"), "text: " + text);

    picks(run, "{\"order\":1,\"cell\":1},{\"order\":2,\"cell\":1},{\"order\":3,\"cell\":2},{\"order\":4,\"cell\":9}");
    r = read(run, true);
    check(r.songs.size() == 1 && r.songs[0].cell == 1 && sameAmount(r.discards.usdEq, 0.80) && r.discardedCells == 2, "picks: song 1 once, though picked twice; song 3 is thrown away");
    check(r.errors.size() == 2 && r.errors[0].cell == 2 && r.errors[1].cell == 9 && r.errors[0].code == "factory.accepted_cost_pick_undelivered",
          "a pick without a delivered song is named and not accepted");
    check(has(acceptedCostText(r), "picked songs 1 of 3") && has(acceptedCostText(r), "per picked song 1.400000 USD-eq"), "with picks: 1.40 per picked song");

    const fs::path none = root / "none";
    plan(none, 1);
    attempt(none, 1, 1, "failed", "0.20");
    r = read(none);
    check(r.songs.empty() && acceptedCostJson(r, "none")["per_accepted_song"].isNull() && has(acceptedCostText(r), "per delivered song none") && sameAmount(r.total.usdEq, 0.20),
          "no accepted song: none, and the total stays");
}

void unknownAndMock(const fs::path& root) {
    const fs::path capped = root / "capped";
    plan(capped, 3, kWorstOne);
    attempt(capped, 1, 1, "failed", "");  // no settled cost
    attempt(capped, 1, 2, "replied", "0.25");
    writeFile(attemptFolder(capped, 2, 1) / "record.json", "{ damaged");
    writeFile(attemptFolder(capped, 3, 2) / "record.json", "{ damaged");  // its first attempt is known from the log only
    writeFile(capped / "events.log", "2026-12-31T00:00:00Z\tstart\t3\t1\t\t\n");
    auto r = read(capped);
    check(r.songs.size() == 1 && sameAmount(r.songs[0].song.usdEq, 1.25) && r.songs[0].song.atWorst == 1 && r.songs[0].acceptedAttempt.atWorst == 0, "an attempt with no settled cost counts at the worst case");
    check(sameAmount(r.total.usdEq, 4.25) && r.total.attempts == 5 && r.total.atWorst == 4 && r.total.unknown == 0, "damaged records and the attempt whose folder is gone count at the worst case");
    check(sameAmount(r.total.usdEq, ai::factory::spendSoFar(capped, 1).usdEq), "the total is the run's own spend");
    std::string text = acceptedCostText(r);
    check(has(text, "song at most 1.250000 USD-eq (1 attempt at the worst case) accepted attempt 0.250000 USD-eq") && has(text, "total at most 4.250000 USD-eq (4 attempts at the worst case)") &&
              has(text, "of that, for songs thrown away at most 3.000000 USD-eq (3 attempts at the worst case)") && has(text, "per delivered song at most 4.250000") && !has(text, "at least"),
          "at most, wherever an attempt at the worst case is in it: " + text);
    const Json j = acceptedCostJson(r, "capped");
    check(j["total"]["at_most"].asBool(false) && j["total"]["attempts_at_worst"].asInt() == 4 && j["songs"].asArray()[0]["song"]["attempts_at_worst"].asInt() == 1, "JSON: at_most and attempts_at_worst");

    const fs::path open = root / "open";
    plan(open, 1);
    attempt(open, 1, 1, "failed", "");
    attempt(open, 1, 2, "replied", "0.25");
    r = read(open);
    text = acceptedCostText(r);
    check(sameAmount(r.total.usdEq, 0.25) && r.total.unknown == 1 && has(text, "total at least 0.250000 USD-eq (1 attempt with unknown cost)") && has(text, "per delivered song at least 0.250000") &&
              !has(text, "at most") && acceptedCostJson(r, "open")["total"]["at_least"].asBool(false),
          "without a worst case the cost is unknown and the total at least: " + text);

    const std::string mock = ",\"route_match\":false,\"mock\":true";
    const fs::path mocked = root / "mocked";
    plan(mocked, 1, kWorstOne);
    attempt(mocked, 1, 1, "failed", "", mock);
    attempt(mocked, 1, 2, "replied", "0.5", mock);
    r = read(mocked);
    check(r.mock && r.total.usdEq == 0 && r.total.atWorst == 0 && r.fallbacks.attempts == 0 && has(acceptedCostText(r), "This is a mock run"), "a mock run costs 0, says so and has no fallback");
    attempt(mocked, 1, 3, "replied", "0.5");
    check(codeOf(mocked) == "factory.accepted_cost_mixed", "mock and real attempts in one folder are refused");
}

void recoveredJoinedLive(const fs::path& root) {
    const fs::path run = root / "recovered";
    plan(run, 3, kWorstOne);
    // Song 1: the runner ended before the record did; the next start kept the stored reply (MG-1373). Song 2: nothing was stored.
    attempt(run, 1, 1, "sending", "");
    writeFile(attemptFolder(run, 1, 1) / "reply.txt", "SONG");
    writeFile(attemptFolder(run, 1, 1) / "recovery.json", "{\"state\":\"replied\",\"class\":\"ok\",\"code\":\"factory.recovered_from_disk\",\"reply_sha256\":\"" + sha256Hex("SONG") + "\"}");
    attempt(run, 2, 1, "sending", "");
    attempt(run, 3, 1, "replied", "0.50", ",\"route_match\":true,\"mock\":false,\"joined\":{\"resolved\":true,\"seams\":[{\"kind\":\"line_end\"}]}");
    auto r = read(run);
    check(r.songs.size() == 2 && r.songs[0].cell == 1 && sameAmount(r.songs[0].song.usdEq, 1) && r.songs[0].song.atWorst == 1, "a stored reply that was kept is delivered, at the worst case");
    check(r.discards.attempts == 1 && sameAmount(r.discards.usdEq, 1), "a send without an outcome is not accepted");
    check(r.songs.size() == 2 && !r.songs[0].joinedNotAccepted && r.songs[1].joinedNotAccepted &&
              has(acceptedCostText(r), "1 song was joined from several replies and not accepted by a person: cell 3") && acceptedCostJson(r, "recovered")["joined_not_accepted"].size() == 1,
          "a joined reply that no person accepted is counted and named");
    check(!r.stillGoing && !has(acceptedCostText(r), "still going"), "no runner: final figures");
    writeFile(run / "runner.lock", "{\"host\":\"elsewhere\",\"pid\":1,\"start_time\":\"x\",\"heartbeat_at\":1000,\"owner\":\"o\",\"epoch\":1}");
    const auto live = acceptedCosts(run, false, 1010);
    check(live.ok() && live.value().stillGoing && has(acceptedCostText(live.value()), "run still going, figures so far"), "a live runner: figures so far");
}

}  // namespace

MG_TEST_MAIN(factory_accepted_cost_check) {
    const fs::path root = fs::temp_directory_path() / "mg1376_accepted_cost";
    std::error_code ec;
    fs::remove_all(root, ec);
    songsAndRun(root);
    unknownAndMock(root);
    recoveredJoinedLive(root);
    fs::create_directories(root / "plain");
    check(codeOf(root / "plain") == "factory.run", "a folder without a plan is refused");
    plan(root / "nopicks", 1);
    check(codeOf(root / "nopicks", true) == "factory.picks_missing", "picks without a picks file are refused");
    writeFile(root / "nopicks" / "picks.json", "{}");
    check(codeOf(root / "nopicks", true) == "factory.picks_schema", "a picks file of another kind is refused");
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_accepted_cost_check: OK\n");
    return failures == 0 ? 0 : 1;
}
