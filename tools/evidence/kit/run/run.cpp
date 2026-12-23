// MG-1043: `kit run`. Refusals before any operation (exit 7 unless noted, nothing entered): plan_tampered,
// run_dir_not_empty, operation_unknown (exit 5), authorization_missing (paid and local_model: every attempt recorded
// not_run, run status refused). An environment pin mismatch is not a refusal: every attempt not_run, run status
// not_run, exit 0. Then attempts in plan order; each status change is one line appended to attempts.jsonl (append +
// flush, the journal convention of journal.h; the pause hook of journal.h drives the kill test). Artifacts are
// written as artifacts/<attempt id>-<name>.part, then renamed; the terminal line follows the rename. --resume keeps
// every attempt with a terminal line, records a started attempt without one as failed (interrupted), removes stray
// .part files and runs the rest. Modes, paths and executables come only from the plan and the command line.
#include "run.h"

#include "../ops/registry.h"
#include "canonjson.h"
#include "files.h"
#include "journal.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <thread>

namespace mgevidence::kit {

namespace {

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }
[[noreturn]] void refuse7(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.kit." + code, message);
}

// planned and started are journal states, not terminal statuses (data-model.md)
const std::set<std::string> kTerminal = {"ok",     "failed",   "timeout",   "child_failed", "not_run",
                                         "not_sent", "cancelled", "incomplete",  // incomplete: MG-1044 kit recover
                                         "refused"};  // MG-1109: a plan-path refusal (refusal_code ws.*) of a scoped arm

struct Journal {
    fs::path path;
    void append(const mg::Json& line) {
        std::ofstream f(path, std::ios::binary | std::ios::app);
        f << dumps(line, Form::Compact) << '\n';
        f.flush();
        if (!f) throw EvidenceError(kExitIo, "evidence.io.write", "cannot append to attempts.jsonl");
    }
};

mg::Json line(const std::string& attempt, const std::string& status, const std::string& mode) {
    mg::Json l = mg::Json::object();
    l["attempt_id"] = attempt;
    l["status"] = status;
    l["code"] = "";
    l["message"] = "";
    l["mode"] = mode;
    mg::Json spy = mg::Json::object();
    spy["mock_calls"] = std::int64_t{0};
    spy["real_sends"] = std::int64_t{0};
    l["spy"] = spy;
    l["layers"] = "";
    l["label"] = "native";
    l["artifact"] = nullptr;
    l["worst"] = nullptr;
    // MG-1044 lineage and refusal fields: a kit-run attempt is its own unit (a retry would name retry_of)
    l["unit"] = attempt;
    l["retry_of"] = "";
    l["replicate"] = std::int64_t{0};
    l["refusal_code"] = "";
    l["reason"] = "";
    return l;
}

mg::Json actualEnvironment() {
    mg::Json e = mg::Json::object();
    e["build_id"] = sha256(mg::thisBuild().versionJsonLine());
    e["toolchain"] = mg::toolchainReport(mg::thisToolchain());  // MG-2609: exact versions, not compared with a pin
    e["tool_version"] = toolVersion();
    e["platform"] = std::string(mg::platform::kPlatformName);
    mg::Json ops = mg::Json::object();
    for (const auto& op : operations()) ops[op.id] = op.version;
    e["operation_versions"] = ops;
    std::string host = mg::platform::getEnv("COMPUTERNAME").value_or(mg::platform::getEnv("HOSTNAME").value_or(""));
    e["host"] = host;
    e["cpu_count"] = static_cast<std::int64_t>(std::thread::hardware_concurrency());
    std::error_code ec;
    e["temp_dir"] = pathToUtf8(fs::temp_directory_path(ec));
    return e;
}

std::set<std::string> filesOutside(const fs::path& root) {
    std::set<std::string> out;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        const std::string rel = pathToUtf8(fs::relative(it->path(), root, ec));
        if (rel == "artifacts" || rel == "work" || rel == "responses" || rel == "requests") {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file(ec) && rel != "attempts.jsonl" && rel != "result.json" && rel != "index.csv" &&
            rel != "plan.json") out.insert(rel);
    }
    return out;
}

}  // namespace

fs::path freshCellWorkspace(const fs::path& root, const std::string& cellId) {
    const fs::path work = root / "work" / pathFromUtf8(cellId);
    std::error_code ec;
    fs::remove_all(work, ec);
    if (!ec) fs::create_directories(work / "cache", ec);
    if (ec || !fs::is_directory(work / "cache", ec) || !fs::is_empty(work / "cache", ec))
        throw EvidenceError(kExitValidation, "evidence.kit.cell_workspace",
                            "cannot make a fresh private folder for cell " + cellId + ": " + pathToUtf8(work));
    return work;
}

std::string workspaceListingSha256(const fs::path& dir) {
    std::vector<std::string> rows;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        const std::string rel = relativeUtf8(it->path(), dir);
        if (it->is_directory(ec)) rows.push_back(rel + "\tdir\t-");
        else {
            const auto b = readBytes(it->path());
            rows.push_back(rel + "\t" + std::to_string(b ? b->size() : 0) + "\t" + (b ? sha256(*b) : std::string("-")));
        }
    }
    std::sort(rows.begin(), rows.end());
    std::string text;
    for (const auto& r : rows) text += r + "\n";
    return sha256(text);
}

Command runCommand() {
    Command c;
    c.name = "kit run";
    c.summary = "MG-1043: run a kit plan (no-send modes through the transport spy; paid and local_model refused); "
                "MG-1322: --resume --rerun-interrupted runs an interrupted cell once more (no-send modes only)";
    c.schema = kResultSchema;
    c.usage = "--plan FILE --run-dir DIR [--environment FILE] [--studio EXE] [--pins FILE] [--mock-replies DIR] [--resume [--rerun-interrupted]]";
    c.valueOptions = {"plan", "run-dir", "environment", "studio", "pins", "mock-replies", "test-pause-file", "test-pause-at"};
    c.flagOptions = {"resume", "rerun-interrupted"};
    c.run = [](const Args& a) {
        const auto planFile = a.value("plan"), runDir = a.value("run-dir");
        if (!planFile || !runDir) usage("--plan and --run-dir are required");
        if (const auto f = a.value("test-pause-file"))
            runall::installPauseHook(pathFromUtf8(*f), a.value("test-pause-at") ? std::stoll(*a.value("test-pause-at")) : 0);
        const bool resume = a.flag("resume");
        const Input pin = readInput(*planFile, 64 * kMaxInputBytes);
        const mg::Json& plan = pin.doc;
        if (!plan.isObject() || plan["schema"].asString() != kPlanSchema) refuse("version_unknown", "schema", "a plan is " + std::string(kPlanSchema));
        if (plan["plan_sha256"].asString() != planSha256(plan))
            refuse7("plan_tampered", "the plan's content does not match its plan_sha256; plan again instead of editing it");
        const std::string mode = plan["mode"].asString();
        // MG-1322: a cell the run stopped in may be run once more, only on resume and only where nothing is sent for
        // real; refused before plan.json, artifacts/ or work/ is written
        const bool rerunInterrupted = a.flag("rerun-interrupted");
        if (rerunInterrupted && !resume) usage("--rerun-interrupted needs --resume");
        if (rerunInterrupted && (mode == "paid" || mode == "local_model"))
            refuse7("rerun_not_allowed", "mode " + mode + " never reruns an interrupted cell; an uncertain send is not resent");
        const auto& attempts = plan["attempts"].asArray();
        std::vector<const Operation*> ops;
        for (std::size_t i = 0; i < attempts.size(); ++i) {
            const Operation* op = findOperation(attempts[i]["operation"].asString(), attempts[i]["version"].asInt());
            if (!op)
                refuse("operation_unknown", "attempts[" + std::to_string(i) + "]",
                       "operation " + attempts[i]["operation"].asString() + " version " + std::to_string(attempts[i]["version"].asInt()) +
                           " is not registered");
            ops.push_back(op);
        }
        const fs::path root = pathFromUtf8(*runDir);
        std::error_code ec;
        if (!resume && fs::exists(root, ec) && !fs::is_empty(root, ec)) refuse7("run_dir_not_empty", *runDir + " is not empty (use --resume)");
        // MG-1043 T030: a resume continues only the run of this plan; checked before any operation and any write
        // (a stopped run's folder holds plan.json, attempts.jsonl, artifacts/ or work/; a run stopped before plan.json was
        // written, or one whose cell folders are left over, is still a run of its own and resumes, MG-1764)
        if (resume && fs::exists(root, ec) && !fs::is_empty(root, ec)) {
            const bool runLayout = fs::exists(root / "plan.json", ec) || fs::exists(root / "attempts.jsonl", ec) ||
                                   fs::is_directory(root / "artifacts", ec) || fs::is_directory(root / "work", ec);
            if (!runLayout)
                refuse7("run_dir_not_empty", *runDir + " is not empty and is not a run folder (no plan.json, attempts.jsonl, artifacts or work)");
            if (fs::exists(root / "plan.json", ec)) {
                const std::string had = readInput(pathToUtf8(root / "plan.json"), 64 * kMaxInputBytes).doc["plan_sha256"].asString();
                if (had != plan["plan_sha256"].asString())
                    refuse7("plan_tampered", "the run folder was started with plan " + had + ", not " +
                                                 plan["plan_sha256"].asString() + "; resume it with its own plan");
            }
        }
        fs::create_directories(root / "artifacts", ec);
        fs::create_directories(root / "work", ec);
        Journal j{root / "attempts.jsonl"};
        // MG-1044: the plan travels with the run folder so `kit replay` reads one folder
        if (!fs::exists(root / "plan.json", ec) && !writeBytes(root / "plan.json", pin.bytes))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write plan.json");

        // what the journal already holds (resume)
        std::map<std::string, std::string> last;
        std::vector<mg::Json> lines;
        if (resume) {
            if (const auto bytes = readBytes(j.path)) {
                std::istringstream in(*bytes);
                for (std::string l; std::getline(in, l);) {
                    auto v = mg::Json::parse(l);
                    if (!v.ok()) continue;  // a torn last line from a kill
                    lines.push_back(v.value());
                    last[v.value()["attempt_id"].asString()] = v.value()["status"].asString();
                }
            }
            for (const auto& e : fs::directory_iterator(root / "artifacts", ec))
                if (e.path().extension() == ".part") fs::remove(e.path(), ec);
            for (const auto& at : attempts) {
                const std::string id = at["attempt_id"].asString();
                if (last.count(id) && last[id] == "started") {
                    mg::Json l = line(id, "failed", mode);
                    l["code"] = "evidence.kit.interrupted";
                    l["message"] = "interrupted: the run stopped after this attempt started";
                    j.append(l);
                    lines.push_back(l);
                    last[id] = "failed";
                }
            }
        }
        // MG-1322 (data-model.md): the cells run once more, each with the 1-based journal line of its interrupted line
        std::map<std::string, std::int64_t> rerun;
        if (rerunInterrupted && (mode == "offline_development" || mode == "mock" || mode == "replay")) {
            std::map<std::string, std::int64_t> interruptedAt;
            std::set<std::string> secondTry;
            if (const auto bytes = readBytes(j.path)) {
                std::istringstream in(*bytes);
                std::int64_t n = 0;
                for (std::string l; std::getline(in, l);) {
                    ++n;
                    auto v = mg::Json::parse(l);
                    if (!v.ok()) continue;
                    const std::string id = v.value()["attempt_id"].asString();
                    if (v.value()["attempt"].asInt() == 2) secondTry.insert(id);
                    const std::string st = v.value()["status"].asString();
                    if (st == "failed" && v.value()["code"].asString() == "evidence.kit.interrupted") interruptedAt[id] = n;
                    else if (kTerminal.count(st)) interruptedAt.erase(id);  // it finished for its own reason later
                }
            }
            for (const auto& [id, n] : interruptedAt) {
                if (secondTry.count(id) || last[id] != "failed") continue;
                bool kept = false;
                for (const auto& e : fs::directory_iterator(root / "artifacts", ec)) {
                    const std::string name = pathToUtf8(e.path().filename());
                    if (e.path().extension() != ".part" && name.rfind(id + "-", 0) == 0) kept = true;
                }
                if (!kept) rerun[id] = n;
            }
        }
        auto record = [&](const mg::Json& l) {
            j.append(l);
            lines.push_back(l);
            last[l["attempt_id"].asString()] = l["status"].asString();
        };

        // planned: one journal line per attempt not yet in the journal (a resumed run keeps its earlier lines)
        for (const auto& at : attempts)
            if (!last.count(at["attempt_id"].asString())) record(line(at["attempt_id"].asString(), "planned", mode));

        mg::Json env = mg::Json::object();
        const mg::Json actual = actualEnvironment();
        env["actual"] = actual;
        env["pin"] = nullptr;
        env["mismatch"] = nullptr;
        env["report_only_differences"] = mg::Json::array();
        std::string runStatus;
        if (mode == "paid" || mode == "local_model") {
            for (const auto& at : attempts) {
                mg::Json l = line(at["attempt_id"].asString(), "not_run", mode);
                l["code"] = "evidence.kit.authorization_missing";
                l["message"] = "mode " + mode + " needs an authorization record (MG-1078, X06); nothing was entered";
                record(l);
            }
            runStatus = "refused";
        } else if (const auto envFile = a.value("environment")) {
            const Input ein = readInput(*envFile);
            const mg::Json& p = ein.doc;
            if (!p.isObject() || p["schema"].asString() != kEnvironmentSchema)
                refuse("version_unknown", "schema", "an environment pin is " + std::string(kEnvironmentSchema));
            env["pin"] = p;
            for (const char* f : {"build_id", "tool_version", "platform", "operation_versions"}) {
                if (!p.contains(f)) refuse("missing_field", f, "a pinned field is required (" + *envFile + ")");
                if (!(p[f] == actual[f]) && env["mismatch"].isNull()) env["mismatch"] = f;
            }
            for (const char* f : {"host", "cpu_count", "temp_dir"})
                if (p.contains(f) && !(p[f] == actual[f])) env["report_only_differences"].push(f);
            if (!env["mismatch"].isNull()) {
                for (const auto& at : attempts) {
                    mg::Json l = line(at["attempt_id"].asString(), "not_run", mode);
                    l["code"] = "evidence.kit.environment_mismatch";
                    l["message"] = "environment_mismatch: " + env["mismatch"].asString();
                    record(l);
                }
                runStatus = "not_run";
            }
        }

        Transport transport;
        transport.mode = mode;
        transport.recordDir = root / "responses";
        // MG-1109: the run's pins (mg.kit.pins/1) and scripted mock replies (mode mock only), both from the command line
        mg::Json pins = mg::Json::object();
        if (const auto pf = a.value("pins")) {
            const Input pi = readInput(*pf);
            if (!pi.doc.isObject() || pi.doc["schema"].asString() != "mg.kit.pins/1") refuse("version_unknown", "schema", "a pins file is mg.kit.pins/1");
            pins = pi.doc;
        }
        if (const auto md = a.value("mock-replies")) {
            if (mode != "mock") usage("--mock-replies is for mode mock only");
            for (const auto& e : fs::directory_iterator(pathFromUtf8(*md), ec))
                if (e.path().extension() == ".txt")
                    if (const auto b = readBytes(e.path())) transport.mockReplies[pathToUtf8(e.path().stem())] = *b;
        }
        auto makeCtx = [&](std::size_t i) {
            const mg::Json& at = attempts[i];
            OpContext ctx;
            ctx.attemptId = at["attempt_id"].asString();
            mg::Json arm;
            for (const auto& x : plan["definition"]["arms"].asArray())
                if (x["id"].asString() == at["arm"].asString()) arm = x;
            ctx.params = arm["params"].isObject() ? arm["params"] : mg::Json::object();
            ctx.brief = plan["briefs"].asArray()[static_cast<std::size_t>(at["brief_index"].asInt())];
            ctx.seed = static_cast<std::uint64_t>(at["seed"].asInt());
            ctx.briefSeed = at["brief_seed"].asString();
            ctx.mode = mode;
            ctx.studio = a.value("studio").value_or("");
            ctx.transport = &transport;
            ctx.runDir = root;
            ctx.plan = &plan;
            ctx.attempt = at;
            ctx.pins = pins;
            return ctx;
        };
        // MG-1109: every pre-dispatch step runs before the first attempt is dispatched (requests stored once per brief)
        std::map<std::string, mg::Json> prepared;
        if (runStatus.empty()) {
            for (std::size_t i = 0; i < attempts.size(); ++i) {
                const std::string id = attempts[i]["attempt_id"].asString();
                if ((last.count(id) && kTerminal.count(last[id]) && !rerun.count(id)) || !ops[i]->prepare) continue;
                const PrepOutcome p = ops[i]->prepare(makeCtx(i));
                if (!p.ok) {
                    mg::Json l = line(id, "failed", mode);
                    l["code"] = p.code;
                    l["message"] = p.message;
                    l["reason"] = p.message;
                    for (const auto& [k, v] : p.fields.asObject()) l[k] = v;
                    // MG-1322: a rerun whose preparation failed has had its second try; it is not started below or later
                    if (const auto again = rerun.find(id); again != rerun.end()) {
                        l["attempt"] = std::int64_t{2};
                        l["rerun_of"] = again->second;
                        rerun.erase(again);
                    }
                    record(l);
                    continue;
                }
                prepared[id] = p.fields;
            }
        }
        auto withPrepared = [&](mg::Json l, const std::string& id) {
            if (prepared.count(id))
                for (const auto& [k, v] : prepared.at(id).asObject()) l[k] = v;
            return l;
        };
        if (runStatus.empty()) {
            for (std::size_t i = 0; i < attempts.size(); ++i) {
                const mg::Json& at = attempts[i];
                const std::string id = at["attempt_id"].asString();
                if (last.count(id) && kTerminal.count(last[id]) && !rerun.count(id)) continue;
                const Operation& op = *ops[i];
                // MG-1322: the rerun's lines say which try they are and which interrupted line they rerun
                const std::int64_t rerunOf = rerun.count(id) ? rerun.at(id) : 0;
                rerun.erase(id);
                auto tryOf = [&](mg::Json l) {
                    if (rerunOf) {
                        l["attempt"] = std::int64_t{2};
                        l["rerun_of"] = rerunOf;
                    }
                    return l;
                };
                if (mode == "dry_run") {
                    mg::Json l = withPrepared(line(id, "not_sent", mode), id);
                    mg::Json w = mg::Json::object();
                    w["calls"] = std::int64_t{op.usesTransport ? op.maxCalls : 0};
                    w["max_output_bytes"] = op.maxOutputBytes;
                    w["worst_usd"] = "unpriced";
                    l["worst"] = w;
                    record(l);
                    continue;
                }
                mg::Json started = withPrepared(line(id, "started", mode), id);
                started["layers"] = op.timeoutS ? "child" : "in_process";
                // MG-1764: a fresh private folder (with cache/) per cell, named on the started line with its listing hash
                fs::path work;
                try {
                    work = freshCellWorkspace(root, id);
                } catch (const EvidenceError& e) {
                    record(tryOf(started));
                    mg::Json l = tryOf(line(id, "failed", mode));
                    l["code"] = e.code;
                    l["message"] = e.what();
                    l["reason"] = e.what();
                    record(l);
                    continue;
                }
                started["workspace"] = "work/" + id;
                started["cache"] = "work/" + id + "/cache";
                started["workspace_listing_sha256"] = workspaceListingSha256(work);
                record(tryOf(started));
                const auto before = filesOutside(root);
                OpContext ctx = makeCtx(i);
                ctx.workDir = work;
                ctx.cacheDir = work / "cache";
                ctx.studio = a.value("studio").value_or("");
                ctx.transport = &transport;
                if (prepared.count(id)) ctx.prepared = prepared.at(id);
                transport.beginAttempt(id);
                const std::int64_t callsBefore = transport.mockCalls;
                OpOutcome o = op.fn(ctx);
                mg::Json l = tryOf(withPrepared(line(id, o.status, mode), id));
                for (const auto& [k, v] : o.fields.asObject()) l[k] = v;
                l["code"] = o.code;
                l["message"] = o.message;
                l["reason"] = o.message;
                l["layers"] = o.layer;
                if (transport.recorded.size() > 0) l["responses"] = transport.recorded;
                l["label"] = o.mock ? "mock" : "native";
                l["spy"]["mock_calls"] = transport.mockCalls - callsBefore;
                l["processes_started"] = std::int64_t{o.processesStarted};
                if (o.exitCode) l["exit_code"] = std::int64_t{*o.exitCode};
                const auto after = filesOutside(root);
                std::vector<std::string> escaped;
                for (const auto& f : after)
                    if (!before.count(f)) escaped.push_back(f);
                if (!escaped.empty()) {
                    l["status"] = "failed";
                    l["code"] = "evidence.kit.output_escape";
                    l["message"] = "output_escape: the operation wrote " + escaped.front() + " outside its output folder";
                } else if (o.status == "ok" && static_cast<std::int64_t>(o.artifact.size()) > op.maxOutputBytes) {
                    l["status"] = "failed";
                    l["code"] = "evidence.kit.output_too_large";
                    l["message"] = "the output is larger than the operation's declared maximum";
                } else if (o.status == "ok") {
                    const std::string name = id + (rerunOf ? "-a2-" : "-") + o.artifactName;
                    const fs::path part = root / "artifacts" / (name + ".part"), final = root / "artifacts" / name;
                    // MG-1044 FR-006: never write onto an accepted artifact
                    if (fs::exists(final, ec))
                        refuse7("no_overwrite", "artifacts/" + name + " already exists; the run never writes onto an accepted artifact");
                    if (!writeBytes(part, o.artifact)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + name);
                    killPoint("artifact:" + id);
                    fs::rename(part, final, ec);
                    if (ec) throw EvidenceError(kExitIo, "evidence.io.rename", "cannot rename " + name);
                    killPoint("index:" + id);  // MG-1044: artifact -> index row -> terminal line
                    {
                        const bool fresh = !fs::exists(root / "index.csv", ec);
                        std::ofstream idx(root / "index.csv", std::ios::binary | std::ios::app);
                        if (fresh) idx << "path,bytes,sha256\n";
                        idx << "artifacts/" << name << "," << o.artifact.size() << "," << sha256(o.artifact) << "\n";
                        idx.flush();
                        if (!idx) throw EvidenceError(kExitIo, "evidence.io.write", "cannot append to index.csv");
                    }
                    killPoint("terminal:" + id);
                    mg::Json art = mg::Json::object();
                    art["name"] = name;
                    art["bytes"] = static_cast<std::int64_t>(o.artifact.size());
                    art["sha256"] = sha256(o.artifact);
                    l["artifact"] = art;
                }
                fs::remove_all(work, ec);
                record(l);
            }
        }

        // result over the whole journal (a resumed run counts every line)
        mg::Json byStatus = mg::Json::object();
        std::int64_t mockCalls = 0, processes = 0, artifacts = 0, inProcess = 0, child = 0;
        for (const auto& [id, st] : last) byStatus[st] = byStatus[st].asInt() + 1;
        for (const auto& l : lines) {
            if (!kTerminal.count(l["status"].asString())) continue;
            mockCalls += l["spy"]["mock_calls"].asInt();
            processes += l["processes_started"].asInt();
            if (!l["artifact"].isNull()) ++artifacts;
            if (l["layers"].asString() == "child") ++child;
            if (l["layers"].asString() == "in_process") ++inProcess;
        }
        if (runStatus.empty()) {
            bool allOk = true;
            for (const auto& at : attempts) allOk = allOk && last[at["attempt_id"].asString()] == "ok";
            runStatus = allOk ? "ok" : "completed_with_failures";
        }
        mg::Json r = mg::Json::object();
        r["schema"] = kResultSchema;
        r["definition_sha256"] = plan["definition_sha256"];
        r["plan_sha256"] = plan["plan_sha256"];
        r["mode"] = mode;
        r["status"] = runStatus;
        r["environment"] = env;
        r["attempts_total"] = static_cast<std::int64_t>(attempts.size());
        r["by_status"] = byStatus;
        mg::Json spy = mg::Json::object();
        spy["mock_calls"] = mockCalls;
        spy["real_sends"] = transport.realSends;
        r["spy"] = spy;
        r["processes_started"] = processes;
        mg::Json layers = mg::Json::object();
        layers["in_process"] = inProcess;
        layers["child"] = child;
        r["layers"] = layers;
        r["artifacts"] = artifacts;
        r["checks"] = static_cast<std::int64_t>(plan["definition"]["checks"].size());
        r["tool_version"] = toolVersion();
        const auto st = mg::platform::saveAtomic(root / "result.json", dumps(r, Form::PrettyUnicode) + "\n");
        if (!st.ok()) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write result.json");
        if (runStatus == "refused")
            refuse7("authorization_missing", "mode " + mode + " is refused until an authorization record exists (MG-1078); every attempt not_run");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit
