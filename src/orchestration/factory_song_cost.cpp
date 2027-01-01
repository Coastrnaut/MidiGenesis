// MG-4019: the cost per attempted and per accepted song of a factory run, with its times, routes and outcomes (factory_song_cost.h).
#include "midigenesis/orchestration/factory_song_cost.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/platform.h"

namespace mg::factory {
namespace fs = std::filesystem;
namespace fac = mg::ai::factory;

namespace {

std::optional<Json> loadJson(const fs::path& p) {
    const auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    const auto j = Json::parse(t.value());
    if (!j.ok() || !j.value().isObject()) return std::nullopt;
    return j.value();
}

struct AttemptFacts {
    std::string route = "unknown";
    std::optional<std::int64_t> seconds;  // none: no end, or an end before the start
    ai::UnitOutcome outcome;
    bool waits = false;  // its reply waits for a person
};

// The failure that a record names, and whether the request was sent (research.md R2). A doubt counts as possibly charged.
void readFailure(const Json& rec, const std::string& state, ai::UnitOutcome& u) {
    const Json& f = rec["failure"];
    const auto kind = ai::failureKindFromName(f["kind"].asString()).value_or(ai::FailureKind::None);
    const std::string code = f["code"].asString();
    u.response.failure = ai::makeFailure(kind, code.empty() ? rec["code"].asString() : code, "", static_cast<int>(f["http_status"].asInt(0)));
    const Json &sent = rec["sent"], &reached = rec["bench"]["reached_model"];
    if (sent.isBool() && !ai::cliEndUnknown(u.response.failure.code)) {
        u.sent = sent.asBool(false);
    } else if (reached.isBool() && reached.asBool(false) && !ai::cliEndUnknown(u.response.failure.code)) {
        u.sent = true;
    } else if (kind == ai::FailureKind::None || ai::cliEndUnknown(u.response.failure.code)) {
        u.uncertain = true;  // nothing says what went wrong, or whether the request was processed
    } else {
        u.sent = !ai::failedBeforeSending(u.response.failure);
        if (reached.isBool()) {  // false alone doesn't prove that nothing was sent, but together with these it does
            using K = ai::FailureKind;
            const bool noAnswer = u.response.failure.httpStatus == 0 && (kind == K::Authentication || kind == K::Permission || kind == K::NotFound);
            const bool neverStarted = state == "refused" && kind == K::Cancelled;
            if (noAnswer || neverStarted) u.sent = false;
        }
    }
}

// `last`: the state of the song's last attempt as `factory status` gives it, which also knows a missing or changed reply; else null.
AttemptFacts readAttempt(const fs::path& dir, const fac::CellState* last) {
    AttemptFacts a;
    auto stored = loadJson(dir / "record.json");
    if (stored && !fac::outcomeProblem(*stored).empty()) stored.reset();  // it does not say how the attempt ended: like no record
    const std::optional<Json> rec = std::move(stored);
    std::string state, code;
    if (rec) {
        const std::string route = (*rec)["route_actual"].asString();
        if (route == "cli" || route == "api" || route == "mock") a.route = route;
        const Json &start = (*rec)["started_at"], &end = (*rec)["ended_at"];
        if (start.isInt() && end.isInt() && end.asInt() >= start.asInt()) a.seconds = end.asInt() - start.asInt();
        state = (*rec)["state"].asString();
        code = (*rec)["code"].asString();
        if (state == "sending")  // a recovery is the outcome of an attempt whose record never ended
            if (const auto found = loadJson(dir / "recovery.json")) {
                state = (*found)["state"].asString("uncertain");
                code = (*found)["code"].asString();
            }
    }
    if (last) {
        state = last->state;
        code = last->code;
    }
    a.outcome.sent = true;
    if (state == "replied" || state == "held" || state == "incomplete") {
        a.outcome.response.ok = true;
        a.outcome.musicStored = state == "replied";
        a.waits = state == "held";
    } else if (rec && (state == "refused" || state == "failed")) {
        readFailure(*rec, state, a.outcome);
    } else {  // sending, uncertain, or no record that says how it ended
        const Json none;
        const Json& failure = rec ? (*rec)["failure"] : none;
        a.outcome.uncertain = true;
        a.outcome.response.failure = ai::makeFailure(ai::failureKindFromName(failure["kind"].asString()).value_or(ai::FailureKind::None),
                                                         code.empty() ? failure["code"].asString() : code, "");
    }
    return a;
}

TimeSummary summary(std::vector<std::int64_t> times, int missing) {
    TimeSummary t;
    t.missing = missing;
    t.count = static_cast<int>(times.size());
    if (times.empty()) return t;
    std::sort(times.begin(), times.end());
    const auto place = [&](std::size_t p) { return times[(p * times.size() + 99) / 100 - 1]; };  // nearest rank
    t.min = times.front();
    t.p50 = place(50);
    t.p90 = place(90);
    t.max = times.back();
    return t;
}

std::string timeText(std::int64_t seconds, int missing, int attempts) {
    if (missing >= attempts) return "unknown";
    return (missing > 0 ? "at least " : "") + std::to_string(seconds) + " s";
}
std::string timesText(const TimeSummary& t) {
    const std::string without = std::to_string(t.missing) + " without a time";
    if (t.count == 0) return "none measured; " + without;
    return std::to_string(t.count) + " measured, shortest " + std::to_string(t.min) + " s, half within " + std::to_string(t.p50) + " s, 90% within " + std::to_string(t.p90) +
           " s, longest " + std::to_string(t.max) + " s; " + without;
}
Json timesJson(const TimeSummary& t) {
    const auto value = [&](std::int64_t v) { return t.count == 0 ? Json() : Json(v); };
    return Json(JsonObject{{"count", Json(t.count)}, {"min", value(t.min)}, {"p50", value(t.p50)}, {"p90", value(t.p90)}, {"max", value(t.max)}, {"missing", Json(t.missing)}});
}
Json secondsJson(std::int64_t seconds, int missing, int attempts) { return missing >= attempts ? Json() : Json(seconds); }

std::string routeText(const std::string& route) {
    if (route == "cli") return "cli (Claude Code on this computer)";
    if (route == "api") return "api (the Claude API)";
    if (route == "mock") return "mock (no model)";
    return "unknown (no record names it)";
}
std::string kindText(ai::FailureKind k) { return k == ai::FailureKind::None ? "unknown" : ai::failureKindName(k); }

std::string groupText(ai::OutcomeGroup g) {
    using G = ai::OutcomeGroup;
    switch (g) {
        case G::MusicKept: return "kept";
        case G::AnsweredNoMusic: {
            std::string words = ai::kAnsweredNoMusicWords;
            words.pop_back();  // its full stop: the songs follow
            return words;
        }
        case G::UncertainHeld: return "may have been charged, no answer";
        case G::RefusedBeforeSend: return "refused before sending";
        case G::Cancelled: return "cancelled";
        case G::NotAttempted: return "never tried";
    }
    return "never tried";
}

}  // namespace

Result<SongCostReport> songCosts(const fs::path& runDir, bool usePicks, std::int64_t now, const fac::Liveness& live) {
    using R = Result<SongCostReport>;
    auto costs = acceptedCosts(runDir, usePicks, now, live);
    if (!costs.ok()) return costs.error();
    SongCostReport out;
    out.costs = std::move(costs.value());
    const auto cells = fac::cellStates(runDir, out.costs.stillGoing);
    if (!cells.ok()) return cells.error();

    std::vector<std::string> planned;
    std::map<int, const fac::CellState*> states;
    for (const auto& s : cells.value()) {
        planned.push_back(std::to_string(s.number));
        states.emplace(s.number, &s);
    }
    std::map<int, std::vector<AttemptFacts>> facts;  // song -> its attempts, oldest first
    std::map<int, SongCostLine> songs;
    std::map<std::string, RouteLine> routes;
    std::vector<std::int64_t> times;
    int missing = 0;
    const auto& attempts = out.costs.attempts;  // by song and number
    for (std::size_t i = 0; i < attempts.size(); ++i) {
        const auto& a = attempts[i];
        const auto state = states.find(a.cell);
        const bool last = i + 1 == attempts.size() || attempts[i + 1].cell != a.cell;
        AttemptFacts f = readAttempt(fac::attemptFolder(runDir, a.cell, a.number), last && state != states.end() && state->second->attempt == a.number ? state->second : nullptr);
        auto& song = songs[a.cell];
        song.cell = a.cell;
        if (state != states.end()) song.title = state->second->title;
        auto& route = routes[f.route];
        route.route = f.route;
        addCost(song.cost, a);
        addCost(route.cost, a);
        if (f.seconds) {
            times.push_back(*f.seconds);
            song.seconds += *f.seconds;
            route.seconds += *f.seconds;
        } else {
            ++missing;
            ++song.missing;
            ++route.missing;
        }
        facts[a.cell].push_back(std::move(f));
    }
    out.attemptTimes = summary(std::move(times), missing);
    for (const auto& s : out.costs.songs)
        if (const auto it = songs.find(s.cell); it != songs.end()) it->second.accepted = true;
    times.clear();
    missing = 0;
    for (auto& [cell, song] : songs) {
        if (song.accepted && song.missing == 0) times.push_back(song.seconds);
        if (song.accepted && song.missing > 0) ++missing;
        out.songs.push_back(std::move(song));
    }
    out.songTimes = summary(std::move(times), missing);
    out.attempted = static_cast<int>(out.songs.size());
    for (const char* name : {"cli", "api", "mock", "unknown"})
        if (const auto it = routes.find(name); it != routes.end()) out.routes.push_back(it->second);

    std::vector<ai::UnitOutcome> outcomes;
    for (auto& [cell, list] : facts) {
        if (!states.count(cell)) continue;  // not in the plan: its cost counts, but it is no planned song
        ai::UnitOutcome u = std::move(list.back().outcome);
        if (list.back().waits) ++out.toRead;
        list.pop_back();
        for (auto& before : list) u.earlier.push_back(std::move(before.outcome));
        u.name = std::to_string(cell);
        u.mock = out.costs.mock;
        outcomes.push_back(std::move(u));
    }
    for (const auto& [cell, state] : states)
        if (state->attempt > 0 && !facts.count(cell)) {  // the log names a start and nothing tells which attempt it was
            ai::UnitOutcome u;
            u.name = std::to_string(cell);
            u.uncertain = true;
            u.response.failure.code = state->code;
            u.mock = out.costs.mock;
            outcomes.push_back(std::move(u));
        }
    auto tally = ai::tallyOutcomes(planned, outcomes);
    if (!tally.ok()) return tally.error();
    out.outcomes = std::move(tally.value());
    return R(std::move(out));
}

Json songCostJson(const SongCostReport& r, const std::string& runName) {
    const auto number = [](const std::string& unit) { return Json(std::atoi(unit.c_str())); };
    const int accepted = static_cast<int>(r.costs.songs.size());
    JsonArray routes, songs, held, unprocessed, errors;
    for (const auto& x : r.routes)
        routes.push_back(Json(JsonObject{{"route", Json(x.route)}, {"cost", costSumJson(x.cost)}, {"wall_seconds", secondsJson(x.seconds, x.missing, x.cost.attempts)}, {"wall_missing", Json(x.missing)}}));
    for (const auto& s : r.songs)
        songs.push_back(Json(JsonObject{{"cell", Json(s.cell)}, {"title", Json(s.title)}, {"accepted", Json(s.accepted)}, {"cost", costSumJson(s.cost)},
                                        {"wall_seconds", secondsJson(s.seconds, s.missing, s.cost.attempts)}, {"wall_missing", Json(s.missing)}}));
    for (const auto& h : r.outcomes.heldFailures) held.push_back(Json(JsonObject{{"cell", number(h.name)}, {"kind", Json(kindText(h.kind))}, {"code", Json(h.code)}}));
    for (const auto& h : r.outcomes.notProcessed) unprocessed.push_back(Json(JsonObject{{"cell", number(h.name)}, {"kind", Json(kindText(h.kind))}, {"code", Json(h.code)}}));
    for (const auto& e : r.costs.errors) errors.push_back(Json(JsonObject{{"cell", Json(e.cell)}, {"code", Json(e.code)}, {"message", Json(e.message)}}));
    Json groups = Json::object();
    for (const auto& [group, units] : r.outcomes.units) {
        JsonArray list;
        for (const auto& u : units) list.push_back(number(u));
        groups[ai::outcomeGroupName(group)] = Json(std::move(list));
    }
    return Json(JsonObject{{"schema", Json(kSongCostSchema)}, {"run", Json(runName)}, {"unit", Json(kUsdEqLabel)}, {"mock", Json(r.costs.mock)},
                           {"accepted_by", Json(r.costs.picks ? "picks" : "delivered")}, {"still_going", Json(r.costs.stillGoing)}, {"attempted_songs", Json(r.attempted)},
                           {"accepted_songs", Json(accepted)}, {"total", costSumJson(r.costs.total)},
                           {"per_attempted_song", r.attempted == 0 ? Json() : costSumJson(costPerSong(r.costs.total, r.attempted))},
                           {"per_accepted_song", accepted == 0 ? Json() : costSumJson(costPerSong(r.costs.total, accepted))},
                           {"per_accepted_reason", Json(accepted == 0 ? "no accepted songs" : "")},
                           {"latency", Json(JsonObject{{"attempts", timesJson(r.attemptTimes)}, {"accepted_songs", timesJson(r.songTimes)}})},
                           {"routes", Json(std::move(routes))}, {"songs", Json(std::move(songs))},
                           {"outcomes", Json(JsonObject{{"planned", Json(r.outcomes.denominator)}, {"groups", std::move(groups)}, {"kept_share", Json(r.outcomes.keptShare)},
                                                        {"mock_songs", Json(static_cast<std::int64_t>(r.outcomes.mockUnits.size()))}, {"replies_to_read", Json(r.toRead)},
                                                        {"may_have_been_charged", Json(std::move(held))}, {"not_processed", Json(std::move(unprocessed))}})},
                           {"errors", Json(std::move(errors))}});
}

std::string songCostText(const SongCostReport& r) {
    using G = ai::OutcomeGroup;
    const std::string word = r.costs.picks ? "picked" : "delivered";
    const int accepted = static_cast<int>(r.costs.songs.size());
    const auto each = [&](int songs) { return costFigure(costPerSong(r.costs.total, songs)) + " (total / " + std::to_string(songs) + ")"; };
    std::string t = std::string("Costs in ") + kUsdEqLabel + "\n";
    if (r.costs.stillGoing) t += "run still going, figures so far\n";
    if (r.costs.mock) t += "This is a mock run: no model answered and every cost is 0.\n";
    for (const auto& s : r.songs)
        t += "cell " + std::to_string(s.cell) + " attempts " + std::to_string(s.cost.attempts) + " cost " + costText(s.cost) + " time " + timeText(s.seconds, s.missing, s.cost.attempts) + "  " +
             (s.accepted ? "" : "not ") + word + "  " + s.title + "\n";
    for (const auto& e : r.costs.errors) t += "cell " + std::to_string(e.cell) + ": " + e.message + " (" + e.code + ")\n";
    t += "total " + costText(r.costs.total) + "\n";
    t += "per attempted song " + (r.attempted == 0 ? std::string("none: no song was tried") : each(r.attempted)) + "\n";
    t += "per " + word + " song " + (accepted == 0 ? std::string("none: no accepted songs") : each(accepted)) + "\n";
    t += "time per attempt: " + timesText(r.attemptTimes) + "\n";
    t += "time per " + word + " song: " + timesText(r.songTimes) + "\n";
    for (const auto& x : r.routes)
        t += "route " + routeText(x.route) + ": " + std::to_string(x.cost.attempts) + (x.cost.attempts == 1 ? " attempt, " : " attempts, ") + costText(x.cost) + ", " +
             (x.missing >= x.cost.attempts ? "time " : "") + timeText(x.seconds, x.missing, x.cost.attempts) + "\n";
    t += ai::outcomeSummary(r.outcomes, "song", "songs") + "\n" + ai::keptShareText(r.outcomes) + "\n";
    for (const G g : {G::MusicKept, G::AnsweredNoMusic, G::UncertainHeld, G::RefusedBeforeSend, G::Cancelled, G::NotAttempted}) {
        const auto units = r.outcomes.units.find(g);
        if (units == r.outcomes.units.end() || units->second.empty()) continue;
        std::string list;
        for (const auto& u : units->second)  // MG-2354 FR-008: a request that was sent and not processed is named below, never as unsent
            if (std::none_of(r.outcomes.notProcessed.begin(), r.outcomes.notProcessed.end(), [&](const auto& h) { return h.last && h.name == u; })) list += (list.empty() ? "" : ", ") + u;
        if (list.empty()) continue;
        t += groupText(g) + ": cell " + list + (g == G::MusicKept ? " (the reply is stored whole; this report does not check its chart)" : "") + "\n";
        if (g == G::AnsweredNoMusic && r.toRead > 0)
            t += std::to_string(r.toRead) + (r.toRead == 1 ? " of these has a reply" : " of these have a reply") + " that waits for you to read it\n";
    }
    const auto requests = [&](const char* title, const std::vector<ai::HeldFailure>& list) {
        if (!list.empty()) t += std::string(title) + "\n";
        for (const auto& h : list) t += "cell " + h.name + ": " + kindText(h.kind) + (h.code.empty() ? "" : " (" + h.code + ")") + "\n";
    };
    requests("requests that may have been charged:", r.outcomes.heldFailures);
    requests("sent, but the provider says that it did not process them; their highest possible cost stays booked:", r.outcomes.notProcessed);
    return t;
}

}  // namespace mg::factory
