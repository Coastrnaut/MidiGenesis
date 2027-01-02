// MG-3690: interleaved, order-seeded factory runs (specs/3690-mg-3690-factory-interleaved-order). One plan names 2..16
// factory run folders and an order seed; every (run, cell) pair gets one position in a seeded permutation. Each run's
// run.json pins its part of the order (consent covers it), the cells are sent one at a time in position order through
// the MG-3656 runner and its gates, and every record and envelope carries the order. Nothing is resent or switched.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <map>
#include <set>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

Result<Interleave> bad(const std::string& message) { return Result<Interleave>::fail("factory.interleave", message); }

bool validName(const std::string& n) {
    if (n.empty() || n.size() > 64) return false;
    return std::all_of(n.begin(), n.end(), [](unsigned char c) { return std::isalnum(c) || c == '-' || c == '_'; });
}

std::string folderKey(const fs::path& p) {
    std::string s = fs::absolute(p).lexically_normal().generic_string();
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool inOutRepo(const fs::path& p) {
    for (const auto& part : fs::absolute(p)) {
        std::string name = part.generic_string();
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (name == "midigenesis-out") return true;
    }
    return false;
}

// SplitMix64 (Steele, Lea and Flood 2014): portable, so the order is the same on every compiler and host.
struct SplitMix64 {
    std::uint64_t state;
    std::uint64_t next() {
        std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
};

std::optional<Json> loadJsonFile(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

}  // namespace

Result<Interleave> parseInterleave(const Json& j, const fs::path& baseDir, const std::string& sha256) {
    if (!j.isObject()) return bad("the interleave plan is not a JSON object");
    for (const auto& [k, v] : j.asObject())
        if (k != "schema" && k != "order_seed" && k != "runs") return bad("the interleave plan has the unknown field " + k);
    if (j["schema"].asString() != kInterleaveSchema) return bad(std::string("schema is not ") + kInterleaveSchema);
    if (!j["order_seed"].isInt() || j["order_seed"].asInt() < 0) return bad("order_seed is a whole number 0..2^63-1");
    if (!j["runs"].isArray()) return bad("runs is not an array");
    const std::size_t n = j["runs"].size();
    if (n < static_cast<std::size_t>(kMinInterleaveRuns) || n > static_cast<std::size_t>(kMaxInterleaveRuns))
        return bad("runs holds 2..16 runs");
    Interleave il;
    il.orderSeed = j["order_seed"].asInt();
    il.sha256 = sha256;
    std::set<std::string> names, folders;
    for (std::size_t i = 0; i < n; ++i) {
        const Json& r = j["runs"].asArray()[i];
        const std::string w = "runs[" + std::to_string(i) + "]";
        if (!r.isObject()) return bad(w + " is not an object");
        for (const auto& [k, v] : r.asObject())
            if (k != "name" && k != "arm" && k != "pool" && k != "run") return bad(w + " has the unknown field " + k);
        for (const char* k : {"name", "arm", "pool", "run"})
            if (!r[k].isString() || r[k].asString().empty()) return bad(w + "." + k + " is a non-empty string");
        InterleaveRun run;
        run.name = r["name"].asString();
        if (!validName(run.name)) return bad(w + ".name is 1..64 letters, digits, - or _");
        run.arm = baseDir / pathFromUtf8(r["arm"].asString());
        run.pool = baseDir / pathFromUtf8(r["pool"].asString());
        run.run = baseDir / pathFromUtf8(r["run"].asString());
        if (!names.insert(run.name).second) return bad("two runs are named " + run.name);
        if (!folders.insert(folderKey(run.run)).second) return bad("two runs use the folder " + r["run"].asString());
        il.runs.push_back(std::move(run));
    }
    return il;
}

Result<Interleave> readInterleave(const fs::path& file) {
    auto text = platform::readLimited(file, std::size_t{1} << 20);
    if (!text.ok()) return Result<Interleave>(text.error());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return bad("the interleave plan is not JSON: " + j.error().message);
    return parseInterleave(j.value(), file.parent_path(), sha256Hex(text.value()));
}

std::vector<OrderPosition> makeOrder(std::int64_t seed, const std::vector<std::pair<int, int>>& pairs) {
    std::vector<std::pair<int, int>> v = pairs;
    SplitMix64 rng{static_cast<std::uint64_t>(seed)};
    for (std::size_t i = v.size(); i > 1; --i) {
        const std::size_t j = static_cast<std::size_t>(rng.next() % static_cast<std::uint64_t>(i));
        std::swap(v[i - 1], v[j]);
    }
    std::vector<OrderPosition> out;
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back({static_cast<int>(i + 1), v[i].first, v[i].second});
    return out;
}

std::string orderSha256(std::int64_t seed, const Json& positions) {
    return sha256Hex(Json(JsonObject{{"order_seed", Json(seed)}, {"positions", positions}}).dump());
}

Result<std::vector<OrderPosition>> explicitOrder(const Json& order, const std::vector<std::string>& names,
                                                 const std::vector<std::vector<int>>& cells) {
    using R = Result<std::vector<OrderPosition>>;
    const auto badOrder = [](const std::string& m) { return R::fail("factory.order", m + "; nothing was written or sent"); };
    if (!order.isObject()) return badOrder("the order file is not a JSON object");
    for (const auto& [k, v] : order.asObject())
        if (k != "schema" && k != "positions") return badOrder("the order file has the unknown field " + k + " (it holds schema and positions only)");
    if (order["schema"].asString() != kOrderSchema) return badOrder(std::string("schema is not ") + kOrderSchema);
    if (!order["positions"].isArray()) return badOrder("positions is not an array");
    std::size_t total = 0;
    std::set<std::pair<int, int>> open;
    for (std::size_t r = 0; r < cells.size(); ++r)
        for (int c : cells[r]) {
            open.insert({static_cast<int>(r), c});
            ++total;
        }
    const auto& ps = order["positions"].asArray();
    if (ps.size() != total)
        return badOrder("positions holds " + std::to_string(ps.size()) + " entries; the plan has " + std::to_string(total) + " (run, cell) pairs");
    std::vector<OrderPosition> out;
    for (std::size_t i = 0; i < ps.size(); ++i) {
        const Json& p = ps[i];
        const std::string w = "positions[" + std::to_string(i) + "]";
        if (!p.isObject()) return badOrder(w + " is not an object");
        for (const auto& [k, v] : p.asObject())
            if (k != "position" && k != "run" && k != "cell") return badOrder(w + " has the unknown field " + k);
        if (!p["position"].isInt() || p["position"].asInt() != static_cast<std::int64_t>(i + 1))
            return badOrder(w + ".position is " + std::to_string(i + 1) + " (positions run 1..N in order)");
        const auto it = std::find(names.begin(), names.end(), p["run"].asString());
        if (!p["run"].isString() || it == names.end()) return badOrder(w + ".run is not a run of the plan");
        const int r = static_cast<int>(it - names.begin());
        if (!p["cell"].isInt()) return badOrder(w + ".cell is not a cell number");
        const int c = static_cast<int>(p["cell"].asInt());
        if (std::find(cells[r].begin(), cells[r].end(), c) == cells[r].end())
            return badOrder(w + ": run " + names[r] + " has no cell " + std::to_string(c));
        if (!open.erase({r, c})) return badOrder(w + ": run " + names[r] + " cell " + std::to_string(c) + " is listed twice");
        out.push_back({static_cast<int>(i + 1), r, c});
    }
    return out;
}

bool appendProgressLine(const fs::path& outDir, const std::string& line) {
    std::error_code ec;
    fs::create_directories(outDir, ec);
    RecordAppendOptions o;
    o.lockWait = std::chrono::seconds(2);
    o.addWithoutLock = true;
    return appendRecordLine(outDir / "progress.tsv", line, o).ok();
}

Result<InterleaveResult> runInterleave(const Interleave& plan, const RunLoader& load, const RouteResolver& resolve,
                                       const InterleaveOptions& opt) {
    using R = Result<InterleaveResult>;
    if (opt.capCells && *opt.capCells < 1) return R::fail("factory.interleave", "--cap-cells is at least 1");
    if (inOutRepo(opt.outDir)) return R::fail("factory.out_repo", "the interleave folder never lives in MidiGenesis-out");

    // Every run's arm and pool, then the canonical pairs: runs in plan order, cells in pool order.
    std::vector<LoadedRun> runs;
    std::vector<std::pair<int, int>> pairs;
    for (std::size_t r = 0; r < plan.runs.size(); ++r) {
        auto l = load(plan.runs[r]);
        if (!l.ok()) return R::fail(l.error().code, "run " + plan.runs[r].name + ": " + l.error().message);
        for (const auto& c : l.value().cells) pairs.emplace_back(static_cast<int>(r), c.number);
        runs.push_back(std::move(l.value()));
    }
    std::vector<OrderPosition> order;
    if (opt.order.isNull()) {
        order = makeOrder(plan.orderSeed, pairs);
    } else {  // MG-3690 amendment 001: research's posted positions
        std::vector<std::string> names;
        std::vector<std::vector<int>> cellNumbers(runs.size());
        for (const auto& r : plan.runs) names.push_back(r.name);
        for (const auto& [r, c] : pairs) cellNumbers[static_cast<std::size_t>(r)].push_back(c);
        auto ex = explicitOrder(opt.order, names, cellNumbers);
        if (!ex.ok()) return R(ex.error());
        order = std::move(ex.value());
    }
    JsonArray positions;
    for (const auto& p : order)
        positions.push_back(Json(JsonObject{{"position", Json(p.position)}, {"run", Json(plan.runs[p.run].name)}, {"cell", Json(p.cell)}}));
    const std::string orderSha = orderSha256(plan.orderSeed, Json(positions));
    JsonArray runRows;
    for (std::size_t r = 0; r < runs.size(); ++r)
        runRows.push_back(Json(JsonObject{{"name", Json(plan.runs[r].name)}, {"label", Json(runs[r].arm.label)},
                                          {"pool_sha256", Json(runs[r].poolSha256)}}));
    Json orderDoc(JsonObject{{"schema", Json(kOrderSchema)}, {"order_seed", Json(plan.orderSeed)}, {"plan_sha256", Json(plan.sha256)},
                             {"runs", Json(runRows)}, {"positions", Json(positions)}, {"order_sha256", Json(orderSha)}});
    if (!opt.order.isNull()) {  // MG-3690 amendment 001: the order came from a posted file, not the seed
        orderDoc["order_source"] = Json("explicit");
        orderDoc["order_file_sha256"] = Json(opt.orderFileSha256);
    }
    const fs::path orderFile = opt.outDir / "order.json";
    if (fs::exists(orderFile)) {
        auto old = loadJsonFile(orderFile);
        if (!old || !(*old == orderDoc))
            return R::fail("factory.order_changed", "this interleave folder holds another order (another seed, plan, run or pool); "
                                                    "use a new folder; nothing was sent");
    }

    // Each run's pin: its cells' positions.
    std::vector<Json> pins(runs.size());
    {
        std::vector<JsonArray> mine(runs.size());
        for (const auto& p : order) mine[p.run].push_back(Json(JsonObject{{"cell", Json(p.cell)}, {"position", Json(p.position)}}));
        for (std::size_t r = 0; r < runs.size(); ++r)
            pins[r] = Json(JsonObject{{"name", Json(plan.runs[r].name)}, {"order_seed", Json(plan.orderSeed)},
                                      {"order_sha256", Json(orderSha)}, {"positions", Json(mine[r])}});
    }
    // Plan the runs: folders planned before first (a mismatch there writes nothing), then the new ones.
    InterleaveResult res;
    res.orderSha256 = orderSha;
    res.positions = static_cast<int>(order.size());
    std::vector<std::string> planShas(runs.size());
    for (int pass = 0; pass < 2; ++pass)
        for (std::size_t r = 0; r < runs.size(); ++r) {
            const bool planned = fs::exists(plan.runs[r].run / "run.json");
            if ((pass == 0) != planned) continue;
            auto pin = planRun(runs[r].arm, runs[r].cells, runs[r].poolSha256, plan.runs[r].run, 0, opt.base.purpose,
                               runs[r].poolSchema, opt.base.protocolSha256, opt.base.pinLockSha256, pins[r], Json(), false,
                               opt.base.purposeGiven, "", runs[r].planVersion);
            if (!pin.ok()) return R::fail(pin.error().code, "run " + plan.runs[r].name + ": " + pin.error().message);
            planShas[r] = planSha256(pin.value());
        }
    for (std::size_t r = 0; r < runs.size(); ++r)
        res.plans.emplace_back(plan.runs[r].name, runs[r].arm.label, planShas[r], static_cast<int>(runs[r].cells.size()));
    if (!fs::exists(orderFile)) {
        std::error_code ec;
        fs::create_directories(opt.outDir, ec);
        if (auto s = platform::saveAtomic(orderFile, orderDoc.dump(1) + "\n"); !s.ok()) return R(s.error());
    }

    auto attempted = [&](std::size_t r, int cell) -> std::pair<bool, CellState> {
        auto st = cellStates(plan.runs[r].run);
        if (st.ok())
            for (const auto& s : st.value())
                if (s.number == cell) return {s.attempt > 0, s};
        return {false, CellState{}};
    };
    if (opt.dryRun) {
        res.state = "planned";
        for (const auto& p : order)
            if (attempted(static_cast<std::size_t>(p.run), p.cell).first) ++res.handled;
        return res;
    }

    for (std::size_t r = 0; r < runs.size(); ++r)  // MG-3911: every run, before the first send of any
        if (auto s = checkConfigDir(plan.runs[r].run, runs[r].arm); !s.ok())
            return R::fail(s.error().code, "run " + plan.runs[r].name + ": " + s.error().message);
    for (std::size_t r = 0; r < runs.size(); ++r) {  // MG-5386: songs that another plan has now, in any run
        std::vector<int> open;
        for (const auto& p : order)
            if (static_cast<std::size_t>(p.run) == r && !attempted(r, p.cell).first) open.push_back(p.cell);
        if (auto s = checkTakenOver(plan.runs[r].run, open); !s.ok())
            return R::fail(s.error().code, "run " + plan.runs[r].name + ": " + s.error().message);
    }
    const auto stopAsked = [&] { return opt.base.control && opt.base.control->stop; };  // MG-4848: Ctrl+C
    // MG-3915 FR-003: every run with a cell still to send resolves its route (and so its effort check) before the first
    // position, so a refused arm stops the interleave before any cell of any run is sent.
    for (std::size_t r = 0; r < runs.size(); ++r) {
        bool open = false;
        for (const auto& p : order)
            if (static_cast<std::size_t>(p.run) == r && !attempted(r, p.cell).first) {
                open = true;
                break;
            }
        if (!open) continue;
        if (stopAsked()) break;
        auto checked = resolve(runs[r].arm, plan.runs[r].run);
        if (!checked.ok()) return R::fail(checked.error().code, "run " + plan.runs[r].name + ": " + checked.error().message);
    }

    std::string halt;
    std::set<std::string> limitedModels;  // MG-4047: the model families whose own limit was reached
    int limitedPositions = 0;
    const std::int64_t startedAt = opt.base.clock ? opt.base.clock() : static_cast<std::int64_t>(std::time(nullptr));
    std::string lastErrorKey;
    int songsSent = 0;  // MG-4810: since this start, across the runs
    std::int64_t holdUntil = 0;  // the runs share one login: a session limit that one of them met holds all
    for (const auto& r : plan.runs) holdUntil = std::max(holdUntil, sessionLimitUntil(r.run, startedAt));
    const auto optionsOf = [&](std::size_t r) {
        RunOptions ro = opt.base;
        ro.runDir = plan.runs[r].run;
        ro.jobs = 1;
        ro.capCells.reset();
        ro.songsSentBefore = songsSent;
        ro.rerunCell.reset();
        ro.dryRun = false;
        ro.pilot = 0;
        ro.holdUntil = holdUntil;
        ro.lastErrorKey = lastErrorKey;
        ro.interleave = pins[r];
        ro.poolSchema = runs[r].poolSchema;
        ro.planVersion = runs[r].planVersion;  // MG-4574
        ro.dialect = runs[r].dialect;
        return ro;
    };
    // MG-5006: the program ended between an answer with a wrong login (or another fault of that kind) and the stop. Every run is asked
    // before the first position, so no song of another run is sent first.
    for (std::size_t r = 0; r < runs.size() && !stopAsked(); ++r) {
        if (untoldFaults(plan.runs[r].run).empty()) continue;
        RunOptions ro = optionsOf(r);
        ro.faultsOnly = true;
        auto one = runFactory(runs[r].arm, runs[r].cells, runs[r].poolSha256, resolve, ro);
        if (!one.ok()) return R::fail(one.error().code, "run " + plan.runs[r].name + ": " + one.error().message);
        if (one.value().exitCode != 4 && one.value().exitCode != 5) continue;
        const std::string said = "run " + plan.runs[r].name + ": " + one.value().message;
        if (halt.empty()) {
            res.state = halt = one.value().state;
            res.code = one.value().code;
            res.message = said;
            res.exitCode = one.value().exitCode;
        } else {
            res.message += " Also " + said;
        }
    }
    for (const auto& p : order) {
        if (!halt.empty()) break;
        const std::size_t r = static_cast<std::size_t>(p.run);
        if (attempted(r, p.cell).first) continue;  // handled earlier: never sent again (resume, rerun, uncertain)
        if (stopAsked()) {
            res.state = halt = "stopped";
            res.code = "factory.stop_asked";
            res.message = "Stop was asked before position " + std::to_string(p.position);
            res.exitCode = 5;
            break;
        }
        std::string model = runs[r].arm.model;
        std::transform(model.begin(), model.end(), model.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (std::any_of(limitedModels.begin(), limitedModels.end(), [&](const std::string& m) { return model.find(m) != std::string::npos; })) {
            ++limitedPositions;  // the arms of that model stop; the others go on in their order
            continue;
        }
        if (opt.capCells && res.sends >= *opt.capCells) {
            res.state = "paused";
            res.code = "factory.cap";
            res.message = "the cell cap is reached at position " + std::to_string(p.position);
            res.exitCode = 4;
            halt = res.state;
            break;
        }
        RunOptions ro = optionsOf(r);
        ro.onlyCell = p.cell;
        auto one = runFactory(runs[r].arm, runs[r].cells, runs[r].poolSha256, resolve, ro);
        const auto [done, cs] = attempted(r, p.cell);
        const std::string line = std::to_string(p.position) + "\t" + plan.runs[r].name + "\t" + std::to_string(p.cell) + "\t" +
                                 (one.ok() ? (done ? cs.state : std::string("not_sent")) : std::string("refused")) + "\t" +
                                 (one.ok() ? cs.code : one.error().code);
        if (!appendProgressLine(opt.outDir, line) && opt.base.print)
            opt.base.print("position " + std::to_string(p.position) + " (run " + plan.runs[r].name + ", cell " + std::to_string(p.cell) +
                           ") is missing in progress.tsv: the line could not be written");
        if (!one.ok())
            return R::fail(one.error().code, "position " + std::to_string(p.position) + " (run " + plan.runs[r].name + ", cell " +
                                                 std::to_string(p.cell) + "): " + withSongsSent(one.error().message, songsSent));
        res.sends += one.value().sends;
        songsSent += one.value().songsSent;
        lastErrorKey = one.value().errorKey;
        if (one.value().code == "factory.model_limit") {
            limitedModels.insert(one.value().modelLimit);
            if (model.find(one.value().modelLimit) == std::string::npos) limitedModels.insert(model);  // the refused arm stops too
            continue;
        }
        if (one.value().exitCode == 4 || one.value().exitCode == 5) {  // a halt of the run halts the interleave here
            res.state = one.value().state;
            res.code = one.value().code;
            res.message = "position " + std::to_string(p.position) + " (run " + plan.runs[r].name + "): " + one.value().message;
            res.exitCode = one.value().exitCode;
            halt = res.state;
            break;
        }
        if (!done) {  // the run sent nothing and did not halt: never guess, stop here
            res.state = "stopped";
            res.code = "factory.interleave_not_sent";
            res.message = "position " + std::to_string(p.position) + " was not sent by run " + plan.runs[r].name;
            res.exitCode = 5;
            halt = res.state;
            break;
        }
    }
    int open = 0, openByLimit = 0;
    for (const auto& p : order) {
        const auto [done, cs] = attempted(static_cast<std::size_t>(p.run), p.cell);
        if (done) ++res.handled;
        if (!done || cs.state == "uncertain" || cs.state == "failed" || cs.state == "refused" || cs.state == "held" || cs.state == "sending") {
            ++open;
            if (done && cs.usageLimit) ++openByLimit;  // MG-4745
        }
    }
    if (halt.empty() && !limitedModels.empty()) {
        std::string names;
        for (const auto& m : limitedModels) names += (names.empty() ? "" : ", ") + m;
        res.state = halt = "stopped";
        res.code = "factory.model_limit";
        res.message = "the limit for the model family " + names + " was reached; " + std::to_string(limitedPositions) +
                      " positions of its arms were not sent, the other arms went on; the refused cells stay open; `factory status` on their runs shows what to do";
        res.exitCode = 5;
    }
    if (halt.empty()) {
        if (open == 0) {
            res.state = "done";
            res.exitCode = 0;
        } else {
            res.state = "incomplete";
            res.code = "factory.uncertain";
            if (open > openByLimit) res.message = std::to_string(open - openByLimit) + " cells are open; settle them with `factory rerun` on their runs";
            if (openByLimit > 0) res.message += (res.message.empty() ? "" : "; ") + limitOpenCells(openByLimit);
            res.exitCode = 3;
        }
    }
    return res;
}

}  // namespace mg::ai::factory
