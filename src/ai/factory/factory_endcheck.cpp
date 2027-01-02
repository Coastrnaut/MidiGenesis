// MG-1333: the end check of a paid block (see midigenesis/ai/factory.h and
// specs/1333-mg-1333-privacy-provider-song-workspace-operator-create). One read-only pass over a finished factory run folder:
// options (each attempt was sent with the approved plan's settings), attempts (every planned cell ended once, the runner's own
// status table and event log agree with the folders), model_pin (the served model is the pinned one) and artifacts (reply and
// joined files still have their recorded sha256). Files are opened only to hash them; nothing is written, locked or sent.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

struct Check {
    JsonArray failures;
    void fail(int cell, int attempt, const std::string& code, const std::string& field) {
        failures.push_back(Json(JsonObject{{"cell", Json(cell)}, {"attempt", Json(attempt)}, {"code", Json(code)}, {"field", Json(field)}}));
    }
    Json json() const { return Json(JsonObject{{"pass", Json(failures.empty())}, {"failures", Json(failures)}}); }
};

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == '\t') {
            out.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

std::optional<int> wholeNumber(const std::string& s) {
    if (s.empty() || s.size() > 9) return std::nullopt;
    for (char c : s)
        if (c < '0' || c > '9') return std::nullopt;
    return std::atoi(s.c_str());
}

// MG-3909: the models an alias arm may be served by: the first one the alias resolved to and every change a person accepted.
// Empty when the run keeps no such record.
std::set<std::string> acceptedModels(const std::optional<Json>& resolved) {
    std::set<std::string> out;
    if (!resolved || !resolved->isObject()) return out;
    const auto& boundaries = (*resolved)["boundaries"].asArray();
    out.insert(boundaries.empty() ? (*resolved)["model"].asString() : boundaries.front()["from"].asString());
    for (const auto& b : boundaries)
        if (!b["accepted_at"].isNull()) out.insert(b["to"].asString());
    out.erase(std::string());
    return out;
}

bool ended(const std::string& recordState) { return !recordState.empty() && recordState != "sending"; }

}  // namespace

bool endCheckPathAllowed(const fs::path& runDir, const fs::path& p) {
    std::error_code ec;
    const fs::path baseAbs = fs::absolute(runDir, ec);
    if (ec) return false;
    const fs::path base = fs::weakly_canonical(baseAbs, ec);
    if (ec) return false;
    const fs::path fullAbs = fs::absolute(p, ec);
    if (ec) return false;
    const fs::path full = fs::weakly_canonical(fullAbs, ec);
    if (ec) return false;
    std::string lower = pathToUtf8(full);
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (lower.find("holdout") != std::string::npos) return false;
    const fs::path rel = full.lexically_relative(base);
    if (rel.empty()) return false;
    const auto first = rel.begin();
    if (first == rel.end() || *first == fs::path("..") || *first == fs::path(".")) return false;
    return true;
}

Result<Json> blockEndCheck(const fs::path& runDir, std::int64_t now, const Liveness& live) {
    const auto pinRead = loadJson(runDir / "run.json");
    if (!pinRead || !pinRead->isObject() || (*pinRead)["schema"].asString() != kRunSchema)
        return Result<Json>::fail("factory.run", "not a factory run folder (no run.json of " + std::string(kRunSchema) + ")");
    const Json& pin = *pinRead;
    if (now == 0) now = static_cast<std::int64_t>(std::time(nullptr));
    if (runnerAlive(runDir, now, live).value_or(false))  // R6: the lock is only read, never taken or removed
        return Result<Json>::fail("factory.runner_busy", "a live runner holds this run folder; the block has not ended; check it after the runner ends");
    auto states = cellStates(runDir, false, false);  // opens no reply file: the path guard below comes before every hash
    if (!states.ok()) return Result<Json>(states.error());

    const Json& arm = pin["arm"];
    const std::string armRoute = arm["route"].asString();
    const std::string armModel = arm["model"].asString();
    const std::set<std::string> aliasModels = acceptedModels(loadJson(runDir / kModelResolvedFile));
    const std::string label = pin["label"].asString();
    const int pilot = static_cast<int>(pin["pilot"].asInt(0));
    std::error_code none;
    const bool released = fs::exists(runDir / "release.json", none);
    std::map<int, Json> rows;
    for (const auto& row : pin["cells"].asArray()) rows[static_cast<int>(row["number"].asInt())] = row;
    const std::string firstArgv = pin["cells"].asArray().empty() ? std::string() : pin["cells"].asArray().front()["argv_sha256"].asString();

    // The runner's own summaries, read as written (R3): status.tsv rows by cell, and the start / end lines of events.log.
    std::map<int, std::pair<std::string, std::string>> tsv;  // cell -> (state, attempts)
    const auto tsvText = platform::readLimited(runDir / "status.tsv", std::size_t{64} << 20);
    if (tsvText.ok()) {
        std::istringstream lines(tsvText.value());
        std::string line;
        std::map<std::string, std::size_t> col;
        if (std::getline(lines, line)) {
            const auto head = splitTabs(line);
            for (std::size_t i = 0; i < head.size(); ++i) col[head[i]] = i;
        }
        if (col.count("cell") && col.count("state") && col.count("attempts"))
            while (std::getline(lines, line)) {
                const auto f = splitTabs(line);
                if (f.size() <= std::max({col["cell"], col["state"], col["attempts"]})) continue;
                if (const auto n = wholeNumber(f[col["cell"]])) tsv[*n] = {f[col["state"]], f[col["attempts"]]};
            }
    }
    std::vector<std::pair<int, int>> starts;
    std::set<std::pair<int, int>> closed;
    const auto log = platform::readLimited(runDir / "events.log", std::size_t{64} << 20);
    if (log.ok()) {
        std::istringstream lines(log.value());
        for (std::string line; std::getline(lines, line);) {
            const auto f = splitTabs(line);
            if (f.size() < 4) continue;
            const auto cell = wholeNumber(f[2]), attempt = wholeNumber(f[3]);
            if (!cell || !attempt) continue;
            if (f[1] == "end" && f.size() > 5 && f[4] == "pending") {  // MG-4858: nothing was started, and the attempt was taken back
                starts.erase(std::remove(starts.begin(), starts.end(), std::pair<int, int>{*cell, *attempt}), starts.end());
                continue;
            }
            if (f[1] == "start") starts.emplace_back(*cell, *attempt);
            if (f[1] == "end" || f[1] == "uncertain" || f[1] == "recovered") closed.insert({*cell, *attempt});
        }
    }
    std::string envelopeFlags;
    bool haveEnvelopeFlags = false;
    if (const auto env = loadJson(runDir / "envelope.json"); env && (*env)["label"]["flags"].isString()) {
        envelopeFlags = (*env)["label"]["flags"].asString();
        haveEnvelopeFlags = true;
    }

    Check options, attempts, modelPin, artifacts;
    std::map<std::string, int> tally{{"replied", 0}, {"held", 0}, {"refused", 0}, {"failed", 0}, {"uncertain", 0}, {"not_run", 0}, {"not_run_pilot", 0}};
    std::optional<std::string> identityRef;  // the route_identity of the first attempt; every other must equal it
    int index = 0;
    for (const auto& s : states.value()) {
        const int idx = index++;
        const auto row = rows.find(s.number);
        const Json pinRow = row != rows.end() ? row->second : Json::object();
        bool lastReplyChanged = false;  // this pass found the last reply changed or missing
        // The event log can name an attempt whose folder is gone (MG-4833): that one is missing, not unreadable. A cell without any
        // folder is judged by the tally below.
        const auto folderGone = [&](int k) {
            std::error_code e;
            return !fs::exists(attemptFolder(runDir, s.number, k), e) && !e;
        };
        int last = s.attempt;
        bool anyFolder = false;
        for (int k = 1; k <= s.attempt; ++k) anyFolder = anyFolder || !folderGone(k);
        if (!anyFolder) last = 0;
        // Every attempt folder of the cell: options, model pin and artifacts are read from each record.
        for (int k = 1; k <= last; ++k) {
            if (folderGone(k)) {
                attempts.fail(s.number, k, "attempts.missing", "attempt");
                continue;
            }
            const fs::path dir = attemptFolder(runDir, s.number, k);
            const auto rec = loadJson(dir / "record.json");
            if (!rec || !rec->isObject()) {
                attempts.fail(s.number, k, "attempts.unreadable", "record.json");
                continue;
            }
            const Json& r = *rec;
            // options (R2)
            if (r["label"].asString() != label) options.fail(s.number, k, "options.label", "label");
            if (r["route_assigned"].asString() != armRoute || !r["route_match"].isBool() || !r["route_match"].asBool(false))
                options.fail(s.number, k, "options.route", r["route_assigned"].asString() != armRoute ? "route_assigned" : "route_match");
            // the route that sent it, by its own name (old records do not hold it)
            if (r["route_actual"].isString() && r["route_actual"].asString() != armRoute) options.fail(s.number, k, "options.route", "route_actual");
            if (!r["seed"].isInt() || !pinRow["seed"].isInt() || r["seed"].asInt() != pinRow["seed"].asInt()) options.fail(s.number, k, "options.seed", "seed");
            if (!r["request_sha256"].isString() || r["request_sha256"].asString() != pinRow["request_sha256"].asString())
                options.fail(s.number, k, "options.request_hash", "request_sha256");
            const std::string identity = r["route_identity"].dump();
            if (!identityRef) identityRef = identity;
            else if (*identityRef != identity) options.fail(s.number, k, "options.flags", "route_identity");
            if (haveEnvelopeFlags) {
                const std::string used = armRoute == "cli" ? firstArgv : r["route_identity"]["flags_sha256"].asString();
                if (used != envelopeFlags) options.fail(s.number, k, "options.flags", "envelope.flags");
            }
            // The outcome of an attempt whose record never ended is its recovery (MG-3675 FR-005, MG-1373).
            std::optional<Json> recovery;
            if (r["state"].asString() == "sending")
                if (auto v = loadJson(dir / "recovery.json"); v && v->isObject()) recovery = std::move(v);
            const Json& outcome = recovery ? *recovery : r;  // read only: [] on a changeable object would add keys
            const std::string state = outcome["state"].asString();
            if (!ended(state)) {
                // an earlier attempt with no outcome (the last one is judged by the tally below)
                if (k < s.attempt) attempts.fail(s.number, k, "attempts.open", "state");
                continue;
            }
            // model_pin (R4)
            if (r["mock"].asBool(false) && armRoute != "mock") modelPin.fail(s.number, k, "model.mock_in_real_arm", "mock");
            // A reply recovered from disk has its served model in the receipt only: its record never ended.
            const bool fromReceipt = recovery && (state == "replied" || state == "held");
            Json receipt = Json::object();
            if (fromReceipt)
                if (auto v = loadJson(dir / kReplyReceiptFile); v && v->isObject()) receipt = std::move(*v);
            const Json& answer = fromReceipt ? receipt : r;
            const std::string served = answer["model_served"].asString();
            if (served.empty()) {
                if (fromReceipt) modelPin.fail(s.number, k, "model.mismatch", kReplyReceiptFile);
            } else if (!arm["model_alias"].asString().empty() || !r["model_alias"].asString().empty()) {
                // an alias arm: the models the run recorded and a person accepted, never the record's own copy of the answer
                if (aliasModels.empty()) modelPin.fail(s.number, k, "model.mismatch", kModelResolvedFile);
                else if (!aliasModels.count(served)) modelPin.fail(s.number, k, "model.mismatch", "model_served");
            } else if (served != (r["model_pinned"].isString() ? r["model_pinned"].asString() : armModel)) {
                modelPin.fail(s.number, k, "model.mismatch", "model_served");
            }
            // artifacts (R5): hash-only; every path is built from the run folder, never taken from record text
            const auto hashCheck = [&](const char* file, const std::string& recorded) {
                const auto changed = [&](const char* code) {
                    artifacts.fail(s.number, k, code, file);
                    if (k == s.attempt) lastReplyChanged = true;
                };
                const fs::path p = dir / file;
                if (!endCheckPathAllowed(runDir, p)) {
                    artifacts.fail(s.number, k, "artifacts.path_refused", file);
                    return;
                }
                std::error_code e;
                if (!fs::exists(p, e)) return changed("artifacts.missing_file");
                const auto sum = sha256File(pathToUtf8(p));
                if (!sum.ok()) return changed("artifacts.missing_file");
                if (sum.value().first != recorded) changed("artifacts.hash_mismatch");
            };
            const bool withReply = state == "replied" || (state == "held" && fs::exists(dir / "reply.txt", none));
            if (outcome["reply_sha256"].isString()) hashCheck("reply.txt", outcome["reply_sha256"].asString());
            else if (withReply) artifacts.fail(s.number, k, "artifacts.no_recorded_hash", "reply_sha256");
            if (r["joined"]["resolved"].asBool(false) && r["joined"]["sha256"].isString()) hashCheck("joined.txt", r["joined"]["sha256"].asString());
            else if (fromReceipt && std::as_const(receipt)["joined_sha256"].isString()) hashCheck("joined.txt", std::as_const(receipt)["joined_sha256"].asString());
        }
        // attempts and the tally (R3): the last attempt of each planned cell, as the status reader gives it
        std::string tallied;
        if (last == 0) {
            const bool pilotHeld = pilot > 0 && idx >= pilot && !released;
            // MG-5243: behind the pilot, a start in the event log that wasn't taken back: the song is lost and may have been paid
            const auto lost = std::find_if(starts.begin(), starts.end(), [&](const auto& e) { return e.first == s.number; });
            const bool maybePaid = pilotHeld && lost != starts.end();
            tallied = maybePaid ? "uncertain" : pilotHeld ? "not_run_pilot" : "not_run";
            if (maybePaid) attempts.fail(s.number, lost->second, "attempts.lost_maybe_paid", "events.log");
            if (!pilotHeld) attempts.fail(s.number, 0, "attempts.missing", "attempt");
        } else {
            tallied = s.state;
            if (!tally.count(tallied) || tallied == "not_run" || tallied == "not_run_pilot") tallied = "uncertain";
            if (tallied == "uncertain" && !folderGone(last)) attempts.fail(s.number, last, "attempts.open", "state");
        }
        ++tally[tallied];
        // the runner's status table must agree with the folders (state and attempts columns)
        const auto t = tsv.find(s.number);
        if (t == tsv.end()) {
            if (tsvText.ok() || last > 0) attempts.fail(s.number, last, "attempts.summary_differs", "status.tsv");
        } else {
            const std::string expected = last == 0 ? std::string("waiting") : tallied;
            // MG-3386 writes a changed reply as incomplete; the artifacts check owns that finding when it saw the change
            const bool sameState = t->second.first == expected || (last > 0 && t->second.first == s.state) ||
                                   (t->second.first == "incomplete" && lastReplyChanged);
            if (!sameState) attempts.fail(s.number, last, "attempts.summary_differs", "state");
            if (t->second.second != std::to_string(last)) attempts.fail(s.number, last, "attempts.summary_differs", "attempts");
        }
    }
    if (!log.ok() && std::any_of(states.value().begin(), states.value().end(), [](const CellState& c) { return c.attempt > 0; }))
        attempts.fail(0, 0, "attempts.event_unmatched", "events.log");  // no log to match the attempts with
    for (const auto& [cell, attempt] : starts)
        if (!closed.count({cell, attempt})) attempts.fail(cell, attempt, "attempts.event_unmatched", "events.log");

    int cells = 0;
    JsonObject tallyJson;
    for (const auto& [k, v] : tally) {
        tallyJson[k] = Json(v);
        cells += v;
    }
    tallyJson["cells"] = Json(cells);
    const bool pass = options.failures.empty() && attempts.failures.empty() && modelPin.failures.empty() && artifacts.failures.empty();
    return Json(JsonObject{{"schema", Json(kEndCheckSchema)},
                           {"checker", Json("factory-endcheck/1 (MG-1333)")},
                           {"label", Json(label)},
                           {"plan_sha256", Json(planSha256(pin))},
                           {"route", Json(armRoute)},
                           {"checks", Json(JsonObject{{"options", options.json()},
                                                      {"attempts", attempts.json()},
                                                      {"model_pin", modelPin.json()},
                                                      {"artifacts", artifacts.json()}})},
                           {"tally", Json(std::move(tallyJson))},
                           {"pass", Json(pass)}});
}

}  // namespace mg::ai::factory
