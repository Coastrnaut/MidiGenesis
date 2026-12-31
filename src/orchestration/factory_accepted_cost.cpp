// MG-1376: the cost per accepted song of a factory run (factory_accepted_cost.h).
#include "midigenesis/orchestration/factory_accepted_cost.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <system_error>

#include "midigenesis/core/platform.h"
#include "midigenesis/orchestration/factory_songs.h"

namespace mg::factory {
namespace fs = std::filesystem;
namespace fac = mg::ai::factory;

namespace {

using Attempt = AttemptCost;

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

int numberAfter(const std::string& name, std::size_t prefix) { return std::atoi(name.c_str() + std::min(prefix, name.size())); }

std::string money(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6f USD-eq", v);
    return b;
}
std::string counted(int n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); }
std::string bound(const CostSum& s) { return s.unknown > 0 ? "at least " : s.atWorst > 0 ? "at most " : ""; }

}  // namespace

void addCost(CostSum& sum, const AttemptCost& a) {
    ++sum.attempts;
    if (a.worst) ++sum.atWorst;
    if (a.cost) sum.usdEq += *a.cost;
    else ++sum.unknown;
}
CostSum costPerSong(CostSum total, int songs) {
    if (songs > 0) total.usdEq /= static_cast<double>(songs);
    return total;
}
std::string costFigure(const CostSum& s) { return bound(s) + money(s.usdEq); }
std::string costText(const CostSum& s) {
    std::string t = costFigure(s);
    if (s.unknown > 0) t += " (" + counted(s.unknown, "attempt", "attempts") + " with unknown cost)";
    else if (s.atWorst > 0) t += " (" + counted(s.atWorst, "attempt", "attempts") + " at the worst case)";
    return t;
}
Json costSumJson(const CostSum& s) {
    return Json(JsonObject{{"usd_eq", Json(s.usdEq)}, {"attempts", Json(s.attempts)}, {"at_most", Json(s.unknown == 0 && s.atWorst > 0)},
                           {"attempts_at_worst", Json(s.atWorst)}, {"at_least", Json(s.unknown > 0)}, {"attempts_unknown", Json(s.unknown)}});
}

Result<AcceptedCostReport> acceptedCosts(const fs::path& runDir, bool usePicks, std::int64_t now, const fac::Liveness& live) {
    using R = Result<AcceptedCostReport>;
    const auto pin = loadJson(runDir / "run.json");
    if (!pin || !pin->isObject() || (*pin)["schema"].asString() != fac::kRunSchema)
        return R::fail("factory.run", "not a factory run folder (no run.json of " + std::string(fac::kRunSchema) + ")");
    std::set<int> picked;
    if (usePicks) {
        const auto picks = readPicks(runDir.string());
        if (!picks.ok()) return picks.error();
        for (const auto& p : picks.value()) picked.insert(p.cell);  // a song picked twice counts once
    }
    if (now == 0) now = static_cast<std::int64_t>(std::time(nullptr));
    AcceptedCostReport out;
    out.picks = usePicks;
    out.stillGoing = fac::runnerAlive(runDir, now, live).value_or(false);

    const Json& worst = (*pin)["caps"]["cell_worst_usd_eq"];
    const std::optional<double> cellWorst = worst.isNumber() && std::isfinite(worst.asDouble()) && worst.asDouble() > 0 ? std::optional<double>(worst.asDouble()) : std::nullopt;
    const auto atWorst = [&](int cell, int number) { return Attempt{cell, number, cellWorst, cellWorst.has_value(), false}; };
    std::vector<Attempt> attempts;
    for (const auto& [cell, number] : fac::startedWithoutFolder(runDir)) attempts.push_back(atWorst(cell, number));  // MG-4833
    int mocks = 0, real = 0;
    std::error_code ec;
    if (fs::exists(runDir / "cells", ec))
        for (const auto& c : fs::directory_iterator(runDir / "cells", ec))
            for (const auto& a : fs::directory_iterator(c.path(), ec)) {
                const std::string name = a.path().filename().string();
                if (name.rfind("attempt-", 0) != 0) continue;
                Attempt t = atWorst(numberAfter(c.path().filename().string(), 0), numberAfter(name, 8));
                if (const auto rec = loadJson(a.path() / "record.json"); rec && rec->isObject()) {
                    if ((*rec)["mock"].isBool()) ++((*rec)["mock"].asBool(false) ? mocks : real);
                    const Json &cost = (*rec)["cost_usd_eq"], &settled = (*rec)["budget"]["settled"];
                    if (settled.isBool() && settled.asBool(false) && cost.isNumber() && std::isfinite(cost.asDouble()) && cost.asDouble() >= 0) {
                        t.cost = cost.asDouble();
                        t.worst = false;
                    }
                    t.fallback = !(*rec)["mock"].asBool(false) && (*rec)["route_match"].isBool() && !(*rec)["route_match"].asBool(true);
                }
                attempts.push_back(t);
            }
    if (mocks > 0 && real > 0)
        return R::fail("factory.accepted_cost_mixed", "this run folder holds mock and real attempts, so no cost per song is given");
    out.mock = mocks > 0;
    if (out.mock)
        for (auto& a : attempts) a = Attempt{a.cell, a.number, 0.0, false, false};
    std::sort(attempts.begin(), attempts.end(), [](const Attempt& a, const Attempt& b) { return std::pair(a.cell, a.number) < std::pair(b.cell, b.number); });

    const auto cells = fac::cellStates(runDir, out.stillGoing);
    if (!cells.ok()) return cells.error();
    out.cells = static_cast<int>(cells.value().size());
    std::map<int, std::size_t> accepted;  // cell -> its place in out.songs
    for (const auto& s : cells.value()) {
        const bool delivered = s.state == "replied";  // the completion rule; a stored reply kept by a recovery is one
        if (usePicks && picked.erase(s.number) == 0) continue;  // not picked: its cost is a discard
        if (usePicks && !delivered)
            out.errors.push_back({s.number, "factory.accepted_cost_pick_undelivered", "picked, but no attempt of this song delivered it"});
        else if (delivered) {
            accepted[s.number] = out.songs.size();
            out.songs.push_back({s.number, s.title, {}, {}, s.joinNotAccepted});
        }
    }
    for (const int cell : picked) out.errors.push_back({cell, "factory.accepted_cost_pick_undelivered", "picked, but this run has no such song"});
    std::set<int> discarded;
    for (const auto& a : attempts) {
        addCost(out.total, a);
        if (a.fallback) addCost(out.fallbacks, a);
        if (const auto it = accepted.find(a.cell); it != accepted.end()) {
            auto& song = out.songs[it->second];
            addCost(song.song, a);
            song.acceptedAttempt = {};
            addCost(song.acceptedAttempt, a);  // the last one stays
        } else {
            addCost(out.discards, a);
            discarded.insert(a.cell);
        }
    }
    out.discardedCells = static_cast<int>(discarded.size());
    out.attempts = std::move(attempts);
    return R(std::move(out));
}

Json acceptedCostJson(const AcceptedCostReport& r, const std::string& runName) {
    JsonArray songs, errors, joined;
    for (const auto& s : r.songs) {
        songs.push_back(Json(JsonObject{{"cell", Json(s.cell)}, {"title", Json(s.title)}, {"retries", Json(std::max(0, s.song.attempts - 1))},
                                        {"song", costSumJson(s.song)}, {"accepted_attempt", costSumJson(s.acceptedAttempt)},
                                        {"joined_not_accepted", Json(s.joinedNotAccepted)}}));
        if (s.joinedNotAccepted) joined.push_back(Json(s.cell));
    }
    for (const auto& e : r.errors) errors.push_back(Json(JsonObject{{"cell", Json(e.cell)}, {"code", Json(e.code)}, {"message", Json(e.message)}}));
    Json discards = costSumJson(r.discards);
    discards["cells"] = Json(r.discardedCells);
    return Json(JsonObject{{"schema", Json(kAcceptedCostSchema)}, {"run", Json(runName)}, {"unit", Json(kUsdEqLabel)}, {"mock", Json(r.mock)},
                           {"accepted_by", Json(r.picks ? "picks" : "delivered")}, {"still_going", Json(r.stillGoing)}, {"cells", Json(r.cells)},
                           {"accepted", Json(static_cast<std::int64_t>(r.songs.size()))}, {"total", costSumJson(r.total)}, {"discards", discards},
                           {"fallbacks", costSumJson(r.fallbacks)}, {"per_accepted_song", r.songs.empty() ? Json() : costSumJson(costPerSong(r.total, static_cast<int>(r.songs.size())))},
                           {"joined_not_accepted", Json(std::move(joined))}, {"songs", Json(std::move(songs))}, {"errors", Json(std::move(errors))}});
}

std::string acceptedCostText(const AcceptedCostReport& r) {
    std::string t = std::string("Costs in ") + kUsdEqLabel + "\n";
    if (r.mock) t += "This is a mock run: no model answered and every cost is 0.\n";
    if (r.stillGoing) t += "run still going, figures so far\n";
    std::string joined;
    int joins = 0;
    for (const auto& s : r.songs) {
        t += "cell " + std::to_string(s.cell) + " attempts " + std::to_string(s.song.attempts) + " retries " + std::to_string(std::max(0, s.song.attempts - 1)) +
             " song " + costText(s.song) + " accepted attempt " + costText(s.acceptedAttempt) + "  " + s.title + "\n";
        if (!s.joinedNotAccepted) continue;
        ++joins;
        joined += (joined.empty() ? "" : ", ") + std::to_string(s.cell);
    }
    for (const auto& e : r.errors) t += "cell " + std::to_string(e.cell) + ": " + e.message + " (" + e.code + ")\n";
    if (joins > 0) t += counted(joins, "song was", "songs were") + " joined from several replies and not accepted by a person: cell " + joined + "\n";
    t += std::string(r.picks ? "picked songs " : "delivered songs ") + std::to_string(r.songs.size()) + " of " + std::to_string(r.cells) + ", attempts " +
         std::to_string(r.total.attempts) + "\ntotal " + costText(r.total) + "\nof that, for songs thrown away " + costText(r.discards) + " in " +
         counted(r.discardedCells, "cell", "cells") + "\nof that, on another route " + costText(r.fallbacks) + " in " + counted(r.fallbacks.attempts, "attempt", "attempts") +
         "\nper " + (r.picks ? "picked" : "delivered") + " song " + (r.songs.empty() ? std::string("none") : costFigure(costPerSong(r.total, static_cast<int>(r.songs.size())))) + "\n";
    return t;
}

}  // namespace mg::factory
