// MG-4019 Qt-free check (backlog.cap_0052.ac02_show_cost_valid_output): the cost per attempted and per accepted song of planted run
// folders, the times and the figures per route against a key added up by hand, and two wrong reports that must differ from it: divided
// by the attempts, and without the attempts that ran on this computer. The folder's bytes are the same after every report. Nothing is
// sent and no program is started.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/outcome_tally.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/factory_song_cost.h"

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
// One attempt that starts at second 1000. cost "": no settled cost. seconds below 0: no end is recorded. more: further fields.
void attempt(const fs::path& run, int cell, int k, const std::string& state, const std::string& cost, int seconds, const std::string& route = "cli",
             const std::string& more = "") {
    fs::create_directories(run);
    check(ai::factory::appendEvent(run, 1000, "start", cell, k, "sending"), "the runner's own line before each send");
    writeFile(attemptFolder(run, cell, k) / "record.json",
              std::string("{\"schema\":\"") + ai::factory::kAttemptSchema + "\",\"cell\":" + std::to_string(cell) + ",\"attempt\":" + std::to_string(k) + ",\"state\":\"" +
                  state + "\"" + (cost.empty() ? ",\"budget\":{\"settled\":false}" : ",\"cost_usd_eq\":" + cost + ",\"budget\":{\"settled\":true}") +
                  ",\"route_assigned\":\"" + route + "\",\"route_actual\":\"" + route + "\",\"route_match\":true,\"mock\":" + (route == "mock" ? "true" : "false") +
                  ",\"started_at\":1000" + (seconds < 0 ? "" : ",\"ended_at\":" + std::to_string(1000 + seconds)) + more + "}");
}
// The acceptance's run: song 1 accepted after a retry, song 2 not accepted, song 3 accepted. Total 1.20 in 180 seconds.
void storyRun(const fs::path& run, const std::string& firstRoute = "cli") {
    plan(run, 3);
    attempt(run, 1, 1, "failed", "0.10", 30, firstRoute);
    attempt(run, 1, 2, "replied", "0.20", 40);
    attempt(run, 2, 1, "held", "0.40", 60);
    attempt(run, 3, 1, "replied", "0.50", 50);
}

// The report, that it left the folder as it was, and that its total is the one of `factory accepted-cost`.
SongCostReport read(const fs::path& run, bool usePicks = false) {
    const std::string name = run.filename().string();
    const auto before = snapshot(run);
    auto r = songCosts(run, usePicks);
    check(r.ok(), "the report of " + name + (r.ok() ? "" : ": " + r.error().code + " " + r.error().message));
    check(snapshot(run) == before, "the files of " + name + " are the same after the report");
    if (!r.ok()) return {};
    const auto sister = acceptedCosts(run, usePicks);
    check(sister.ok() && sameAmount(sister.value().total.usdEq, r.value().costs.total.usdEq) && sister.value().total.attempts == r.value().costs.total.attempts,
          "the total of " + name + " is the one of accepted-cost");
    return r.value();
}

struct Key {
    double total, attempted, accepted;
};
bool meets(const Json& j, const Key& k) {
    return sameAmount(j["total"]["usd_eq"].asDouble(), k.total) && sameAmount(j["per_attempted_song"]["usd_eq"].asDouble(), k.attempted) &&
           sameAmount(j["per_accepted_song"]["usd_eq"].asDouble(), k.accepted);
}

void songsAndRun(const fs::path& root) {
    const Key key{1.20, 0.40, 0.60};  // over 3 attempted songs and 2 accepted ones
    const fs::path run = root / "story";
    storyRun(run);
    auto r = read(run);
    Json j = songCostJson(r, "story");
    std::string text = songCostText(r);
    check(r.attempted == 3 && j["attempted_songs"].asInt() == 3 && j["accepted_songs"].asInt() == 2 && meets(j, key), "1.20 in all, 0.40 per attempted song, 0.60 per accepted song: " + j.dump());
    check(has(text, "Costs in USD-eq (API price estimate, not a bill)") && has(text, "per attempted song 0.400000 USD-eq (total / 3)") &&
              has(text, "per delivered song 0.600000 USD-eq (total / 2)"),
          "text: " + text);
    check(r.songs.size() == 3 && r.songs[0].cost.attempts == 2 && sameAmount(r.songs[0].cost.usdEq, 0.30) && r.songs[0].accepted && !r.songs[1].accepted && r.songs[1].title == "Song 2" &&
              r.songs[0].seconds == 70,
          "one line per song, the one that was not accepted too");
    check(r.routes.size() == 1 && r.routes[0].route == "cli" && r.routes[0].cost.attempts == 4 && sameAmount(r.routes[0].cost.usdEq, 1.20) && r.routes[0].seconds == 180, "the local attempts count");

    Json wrong = j;  // the acceptance's planted fault: divided by the attempts only
    wrong["per_attempted_song"]["usd_eq"] = Json(r.costs.total.usdEq / r.costs.total.attempts);
    check(!meets(wrong, key), "divided by the attempts is not the key");

    const fs::path two = root / "two_routes";
    storyRun(two, "api");
    r = read(two);
    j = songCostJson(r, "two_routes");
    check(meets(j, key) && r.routes.size() == 2 && r.routes[0].route == "cli" && r.routes[1].route == "api" && r.routes[0].cost.attempts + r.routes[1].cost.attempts == 4 &&
              sameAmount(r.routes[0].cost.usdEq, 1.10) && sameAmount(r.routes[1].cost.usdEq, 0.10) && r.routes[0].seconds == 150 && r.routes[1].seconds == 30,
          "two routes, together the run: " + j.dump());
    wrong = j;  // the other planted fault: the attempts on this computer left out
    wrong["total"]["usd_eq"] = Json(r.routes[1].cost.usdEq);
    check(!meets(wrong, key), "without the local attempts is not the key");

    writeFile(run / "picks.json", "{\"schema\":\"mg.factory.picks/1\",\"picks\":[{\"order\":1,\"cell\":3},{\"order\":2,\"cell\":2}]}");
    r = read(run, true);
    j = songCostJson(r, "story");
    check(meets(j, {1.20, 0.40, 1.20}) && j["accepted_by"].asString() == "picks" && j["errors"].size() == 1 && has(songCostText(r), "per picked song 1.200000 USD-eq (total / 1)") &&
              has(songCostText(r), "cell 2: picked, but"),
          "with picks: one accepted song, and the pick that was not delivered is named");

    const fs::path none = root / "none";
    plan(none, 2);
    attempt(none, 1, 1, "failed", "0.20", 5);
    r = read(none);
    j = songCostJson(r, "none");
    check(r.attempted == 1 && j["per_accepted_song"].isNull() && j["per_accepted_reason"].asString() == "no accepted songs" && sameAmount(j["per_attempted_song"]["usd_eq"].asDouble(), 0.20) &&
              has(songCostText(r), "per delivered song none: no accepted songs"),
          "no accepted song: none with the reason, and a song without an attempt is not attempted");
    const fs::path untried = root / "untried";
    plan(untried, 1);
    r = read(untried);
    check(r.attempted == 0 && songCostJson(r, "untried")["per_attempted_song"].isNull() && has(songCostText(r), "per attempted song none: no song was tried"), "no attempt at all: none");
}

void honesty(const fs::path& root) {
    const fs::path open = root / "open";
    plan(open, 1);
    attempt(open, 1, 1, "failed", "", 10);
    attempt(open, 1, 2, "replied", "0.25", 10);
    auto r = read(open);
    std::string text = songCostText(r);
    check(has(text, "total at least 0.250000 USD-eq (1 attempt with unknown cost)") && has(text, "per attempted song at least 0.250000 USD-eq") && songCostJson(r, "open")["songs"].asArray()[0]["cost"]["at_least"].asBool(false),
          "an unknown cost is never 0: " + text);
    const fs::path capped = root / "capped";
    plan(capped, 1, ",\"caps\":{\"usd_eq\":50,\"cell_worst_usd_eq\":1}");
    attempt(capped, 1, 1, "failed", "", 10);
    attempt(capped, 1, 2, "replied", "0.25", 10);
    check(has(songCostText(read(capped)), "per delivered song at most 1.250000 USD-eq (total / 1)"), "the worst case is at most");

    const fs::path mocked = root / "mocked";
    plan(mocked, 1);
    attempt(mocked, 1, 1, "replied", "0.5", 10, "mock");
    r = read(mocked);
    check(r.costs.mock && r.costs.total.usdEq == 0 && has(songCostText(r), "This is a mock run: no model answered") && songCostJson(r, "mocked")["mock"].asBool(false) && r.routes.size() == 1 &&
              r.routes[0].route == "mock",
          "a mock run costs 0 and says so");
    attempt(mocked, 1, 2, "replied", "0.5", 10);
    const auto mixed = songCosts(mocked, false);
    check(!mixed.ok() && mixed.error().code == "factory.accepted_cost_mixed", "mock and real attempts in one folder are refused");
    fs::create_directories(root / "plain");
    const auto plain = songCosts(root / "plain", false);
    check(!plain.ok() && plain.error().code == "factory.run", "a folder without a plan is refused");

    const fs::path live = root / "live";
    storyRun(live);
    writeFile(live / "runner.lock", "{\"host\":\"elsewhere\",\"pid\":1,\"start_time\":\"x\",\"heartbeat_at\":1000,\"owner\":\"o\",\"epoch\":1}");
    const auto going = songCosts(live, false, 1010);
    check(going.ok() && has(songCostText(going.value()), "run still going, figures so far") && songCostJson(going.value(), "live")["still_going"].asBool(false), "a live runner: figures so far");
}

bool isTimes(const TimeSummary& t, int count, std::int64_t min, std::int64_t p50, std::int64_t p90, std::int64_t max, int missing) {
    return t.count == count && t.min == min && t.p50 == p50 && t.p90 == p90 && t.max == max && t.missing == missing;
}

void times(const fs::path& root) {
    const fs::path run = root / "times";
    storyRun(run);
    auto r = read(run);
    check(isTimes(r.attemptTimes, 4, 30, 40, 60, 60, 0), "the attempts: 30, 40, 50, 60");
    check(isTimes(r.songTimes, 2, 50, 50, 70, 70, 0), "the accepted songs: 50 and 70, the retry included");
    const std::string text = songCostText(r);
    check(has(text, "time per attempt: 4 measured, shortest 30 s, half within 40 s, 90% within 60 s, longest 60 s; 0 without a time") && has(text, "time per delivered song: 2 measured, shortest 50 s"), "text: " + text);
    const Json j = songCostJson(r, "times");
    check(j["latency"]["attempts"]["p90"].asInt() == 60 && j["latency"]["accepted_songs"]["p50"].asInt() == 50, "JSON: " + j["latency"].dump());

    const fs::path ten = root / "ten";
    plan(ten, 10);
    for (int i = 1; i <= 10; ++i) attempt(ten, i, 1, "replied", "0.1", 100 - i);  // 90 to 99 seconds, not in order
    check(isTimes(read(ten).attemptTimes, 10, 90, 94, 98, 99, 0), "ten times: p50 is the 5th and p90 the 9th");

    const fs::path gaps = root / "gaps";
    plan(gaps, 3);
    attempt(gaps, 1, 1, "sending", "", -1);  // no end
    attempt(gaps, 1, 2, "replied", "0.1", 20);
    attempt(gaps, 2, 1, "replied", "0.1", 30);
    attempt(gaps, 3, 2, "replied", "0.1", 40);
    check(ai::factory::appendEvent(gaps, 1000, "start", 3, 1, "sending"), "a start is logged");  // its folder is gone
    r = read(gaps);
    check(isTimes(r.attemptTimes, 3, 20, 30, 40, 40, 2), "no end and a lost folder are missing, never 0");
    check(isTimes(r.songTimes, 1, 30, 30, 30, 30, 2) && r.songs.size() == 3 && r.songs[0].missing == 1 && r.songs[0].seconds == 20 && has(songCostText(r), "time at least 20 s"), "a song with a missing time is missing itself: " + songCostText(r));
    check(!r.routes.empty() && r.routes.back().route == "unknown" && r.routes.back().cost.attempts == 1, "the lost folder has no known route");

    const fs::path back = root / "clock";
    plan(back, 1);
    writeFile(attemptFolder(back, 1, 1) / "record.json", std::string("{\"schema\":\"") + ai::factory::kAttemptSchema +
                                                             "\",\"cell\":1,\"attempt\":1,\"state\":\"replied\",\"route_actual\":\"cli\",\"mock\":false,\"started_at\":1000,\"ended_at\":900}");
    r = read(back);
    check(r.attemptTimes.count == 0 && r.attemptTimes.missing == 1 && songCostJson(r, "clock")["latency"]["attempts"]["p50"].isNull() &&
              has(songCostText(r), "time per attempt: none measured; 1 without a time") && has(songCostText(r), "time unknown"),
          "an end before the start is no time");
}

std::string failure(const char* kind, const char* code, const std::string& more = "") {
    return std::string(",\"failure\":{\"kind\":\"") + kind + "\",\"code\":\"" + code + "\",\"message\":\"m\"}" + more;
}
const std::string kReached = ",\"bench\":{\"reached_model\":true}", kNotReached = ",\"bench\":{\"reached_model\":false}";

// What became of every planned song (MG-2354's six groups over the plan).
void outcomes(const fs::path& root) {
    using G = ai::OutcomeGroup;
    using Songs = std::vector<std::string>;
    const fs::path run = root / "outcomes";
    plan(run, 6);
    attempt(run, 1, 1, "replied", "0.1", 10);
    attempt(run, 2, 1, "failed", "0.1", 10, "api", failure("refusal", "provider.refusal", kReached));
    attempt(run, 3, 1, "failed", "", 10, "api", failure("timeout", "api.timeout", kNotReached));  // reached_model false doesn't prove that nothing was sent
    attempt(run, 4, 1, "failed", "0", 1, "api", failure("consent_required", "consent.required", kNotReached));
    attempt(run, 5, 1, "refused", "0", 1, "api", failure("cancelled", "provider.cancelled", kNotReached));
    auto r = read(run);
    std::string text = songCostText(r);
    const auto& units = r.outcomes.units;
    check(units.at(G::MusicKept) == Songs{"1"} && units.at(G::AnsweredNoMusic) == Songs{"2"} && units.at(G::UncertainHeld) == Songs{"3"} && units.at(G::RefusedBeforeSend) == Songs{"4"} &&
              units.at(G::Cancelled) == Songs{"5"} && units.at(G::NotAttempted) == Songs{"6"},
          "one song in each group: " + text);
    for (const char* line : {"6 songs planned, 1 kept, 1 earlier or last request may have been charged.\n1 of 6 kept\n",
                             "\nkept: cell 1 (the reply is stored whole; this report does not check its chart)\n",
                             "\nNo usable music: the provider refused, or its answer had none: cell 2\n", "\nmay have been charged, no answer: cell 3\n", "\nrefused before sending: cell 4\n",
                             "\ncancelled: cell 5\n", "\nnever tried: cell 6\n", "\ncell 3: timeout (api.timeout)\n"})
        check(has(text, line), std::string("the line ") + line + " in " + text);
    const Json j = songCostJson(r, "outcomes")["outcomes"];
    check(j["planned"].asInt() == 6 && j["groups"]["uncertain_held"].asArray().size() == 1 && j["groups"]["uncertain_held"].asArray()[0].asInt() == 3 && j["groups"]["cancelled"].size() == 1 &&
              sameAmount(j["kept_share"].asDouble(), 1.0 / 6.0) && j["may_have_been_charged"].asArray()[0]["kind"].asString() == "timeout",
          "JSON: " + j.dump());

    const fs::path again = root / "again";
    plan(again, 5);
    attempt(again, 1, 1, "failed", "", 10, "api", failure("timeout", "api.timeout", kNotReached));  // then an offline retry
    attempt(again, 1, 2, "failed", "0", 1, "api", failure("offline", "net.offline", kNotReached));
    attempt(again, 2, 1, "uncertain", "", 10, "cli", failure("offline", "net.offline"));  // stopped by Offline while it ran
    attempt(again, 3, 1, "replied", "0.1", 10);
    writeFile(attemptFolder(again, 3, 1) / "record.json", "{damaged");
    attempt(again, 4, 1, "held", "0.1", 10);
    attempt(again, 5, 1, "failed", "", 10);  // it doesn't say why
    r = read(again);
    text = songCostText(r);
    check(r.outcomes.units.at(G::RefusedBeforeSend) == Songs{"1"} && has(text, "\ncell 1: timeout (api.timeout)\n"), "the first request of song 1 may have been charged, though its retry was not sent: " + text);
    check(r.outcomes.units.at(G::UncertainHeld) == Songs{"2", "3", "5"} && r.outcomes.heldFailures.size() == 4 && has(text, "\ncell 2: offline") && has(text, "\ncell 3: unknown") && has(text, "\ncell 5: unknown"),
          "stopped by Offline while it ran, a damaged record, and a failure without a reason are doubts: " + text);
    check(r.toRead == 1 && has(text, "\nNo usable music: the provider refused, or its answer had none: cell 4\n1 of these has a reply that waits for you to read it\n") &&
              songCostJson(r, "again")["outcomes"]["replies_to_read"].asInt() == 1,
          "a held reply waits for a person: " + text);

    const fs::path answered = root / "answered";  // reached_model is false, yet something came back
    plan(answered, 4);
    attempt(answered, 1, 1, "failed", "0", 1, "api", ",\"failure\":{\"kind\":\"authentication\",\"code\":\"http.401\",\"http_status\":401,\"message\":\"m\"}" + kNotReached);
    attempt(answered, 2, 1, "failed", "0", 1, "api", failure("malformed_response", "provider.malformed", kNotReached));
    attempt(answered, 3, 1, "failed", "0", 1, "cli", failure("authentication", "cli.not_logged_in", kNotReached));
    // Claude Code ended without a result: the factory calls the song failed (class malformed), yet nobody knows whether it was charged.
    attempt(answered, 4, 1, "failed", "", 9, "cli", failure("malformed_response", "cli.uncertain", kReached));
    r = read(answered);
    check(r.outcomes.units.at(G::AnsweredNoMusic) == Songs{"1", "2"} && r.outcomes.units.at(G::RefusedBeforeSend) == Songs{"3"} && r.outcomes.units.at(G::UncertainHeld) == Songs{"4"}, "an answer of the provider is no refusal before sending: " + songCostText(r));

    // MG-2354 FR-008: two requests of a batch that were sent and not processed. Neither reads "refused before sending" or "cancelled".
    const fs::path batch = root / "batch_items";
    plan(batch, 4);
    attempt(batch, 1, 1, "failed", "", 10, "api", failure("timeout", "batch.expired", kNotReached));
    attempt(batch, 2, 1, "failed", "", 10, "api", failure("cancelled", "batch.canceled", kNotReached));
    attempt(batch, 3, 1, "failed", "0", 1, "api", failure("consent_required", "consent.required", kNotReached));
    attempt(batch, 4, 1, "failed", "", 10, "api", failure("timeout", "batch.expired", kNotReached));  // then an offline retry
    attempt(batch, 4, 2, "failed", "0", 1, "api", failure("offline", "net.offline", kNotReached));
    r = read(batch);
    text = songCostText(r);
    check(has(text, "\nsent, but the provider says that it did not process them; their highest possible cost stays booked:\ncell 1: timeout (batch.expired)\n"
                    "cell 2: cancelled (batch.canceled)\ncell 4: timeout (batch.expired)\n") &&
              has(text, "\nrefused before sending: cell 3, 4\n") && !has(text, "\ncancelled: ") && !has(text, "requests that may have been charged:"),
          "sent and not processed: " + text);
    check(r.costs.total.unknown + r.costs.total.atWorst == 3, "none of the three costs reads as settled at 0: " + text);
    check(songCostJson(r, "batch_items")["outcomes"]["not_processed"].asArray().size() == 3, "JSON: " + songCostJson(r, "batch_items").dump());

    // Without the log of the starts nobody knows whether the songs without a trace were sent (MG-4833): possibly charged, never "never tried".
    const fs::path nolog = root / "no_log";
    plan(nolog, 3);
    attempt(nolog, 1, 1, "replied", "0.1", 10);
    r = read(nolog);
    check(r.outcomes.units.at(G::NotAttempted) == Songs{"2", "3"} && r.outcomes.units.at(G::UncertainHeld).empty(), "with the log the other songs were never tried: " + songCostText(r));
    fs::remove(nolog / "events.log");
    r = read(nolog);
    check(r.outcomes.units.at(G::UncertainHeld) == Songs{"2", "3"} && r.outcomes.units.at(G::NotAttempted).empty(), "without the log they may have been sent: " + songCostText(r));

    const fs::path mocked = root / "outcomes_mock";
    plan(mocked, 4);
    for (int i = 1; i <= 3; ++i) attempt(mocked, i, 1, "replied", "0", 1, "mock");
    check(has(songCostText(read(mocked)), "\n3 of 4 kept, 3 of them mock\n"), "a mock run says how many of its songs are mock");

    const fs::path twice = root / "twice";
    writeFile(twice / "run.json", std::string("{\"schema\":\"") + ai::factory::kRunSchema + "\",\"cells\":[{\"number\":1,\"title\":\"A\"},{\"number\":1,\"title\":\"B\"}]}");
    const auto refused = songCosts(twice, false);
    check(!refused.ok() && refused.error().code == "outcome.tally_invalid", "a plan with a number twice is refused");
}

}  // namespace

MG_TEST_MAIN(factory_song_cost_check) {
    const fs::path root = fs::temp_directory_path() / "mg4019_song_cost";
    std::error_code ec;
    fs::remove_all(root, ec);
    songsAndRun(root);
    honesty(root);
    times(root);
    outcomes(root);
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_song_cost_check: OK\n");
    return failures == 0 ? 0 : 1;
}
