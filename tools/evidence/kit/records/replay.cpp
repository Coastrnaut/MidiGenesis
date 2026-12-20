// MG-1044 `kit replay --run-dir DIR --out DIR2 [--studio EXE]` (mg.kit.replay/1): re-runs a recorded kit run offline.
// First the versions: the run's plan (DIR/plan.json, its plan_sha256 checked), its recorded tool version and every
// attempt's operation id/version must be available here; otherwise the result names each missing item as
// `unavailable: ...` and nothing runs. Then every recorded `ok` attempt with an artifact reruns through the MG-1043
// registry with the recorded seeds into DIR2: native operations compare output hashes (`equal`/`differs`);
// transport-using operations read the recorded responses (responses/<attempt id>-<seq>.json) through the spy in mode
// `replay` (real sends 0); a missing recorded response gives `unavailable: response <file>` for that attempt. Other
// attempts are listed `not_compared` with their recorded status. Exit 0 even with unavailable items (listed).
// MG-1764: a recorded response whose own attempt_id or seq is not the cell's is refused (`refused: receipt of another
// cell <file>` / `refused: receipt sequence <file>`), the operation does not run and `refused_receipts` counts it.
#include "record.h"

#include "../ops/registry.h"
#include "../run/run.h"
#include "canonjson.h"

namespace mgevidence::kit::rec {

Command replayCommand() {
    Command c;
    c.name = "kit replay";
    c.summary = "MG-1044: re-run a recorded kit run offline (native rerun, recorded responses through the spy; never a model call)";
    c.schema = "mg.kit.replay/1";
    c.usage = "--run-dir DIR --out DIR2 [--studio EXE]";
    c.valueOptions = {"run-dir", "out", "studio"};
    c.run = [](const Args& a) {
        const fs::path dir = pathFromUtf8(need(a, "run-dir")), out = pathFromUtf8(need(a, "out"));
        std::error_code ec;
        if (fs::exists(out, ec) && !fs::is_empty(out, ec)) refuse7("replay_out_not_empty", pathToUtf8(out) + " is not empty");
        const Input pin = readInput(pathToUtf8(dir / "plan.json"), 64 * kMaxInputBytes);
        const mg::Json& plan = pin.doc;
        if (plan["schema"].asString() != kPlanSchema || plan["plan_sha256"].asString() != planSha256(plan))
            refuse7("plan_tampered", "the run's plan.json does not match its plan_sha256");
        const Ledger L = readLedger(dir);
        mg::Json unavailable = mg::Json::array();
        if (const auto res = readBytes(dir / "result.json")) {
            auto r = mg::Json::parse(*res);
            if (r.ok()) {
                const std::string tv = r.value()["environment"]["actual"]["tool_version"].asString();
                if (!tv.empty() && tv != toolVersion()) unavailable.push("unavailable: tool version " + tv);
            }
        }
        std::set<std::string> missingOps;
        for (const auto& at : plan["attempts"].asArray())
            if (!findOperation(at["operation"].asString(), at["version"].asInt()))
                missingOps.insert("unavailable: operation " + at["operation"].asString() + "/" + std::to_string(at["version"].asInt()));
        for (const auto& m : missingOps) unavailable.push(m);
        mg::Json rows = mg::Json::array();
        Transport transport;
        transport.mode = "replay";
        std::int64_t counts[3] = {0, 0, 0};  // equal, differs, unavailable
        std::int64_t refusedReceipts = 0;     // MG-1764
        if (unavailable.size() == 0) {
            fs::create_directories(out, ec);
            for (const auto& at : plan["attempts"].asArray()) {
                const std::string id = at["attempt_id"].asString();
                const Attempt* rec = L.find(id);
                mg::Json row = mg::Json::object();
                row["attempt_id"] = id;
                if (!rec || rec->status != "ok" || !rec->merged["artifact"].isObject()) {
                    row["result"] = "not_compared";
                    row["recorded_status"] = rec ? rec->status : "absent";
                    rows.push(row);
                    continue;
                }
                const Operation& op = *findOperation(at["operation"].asString(), at["version"].asInt());
                transport.replayResponses.clear();
                std::string missing, refused;
                if (op.usesTransport) {
                    const mg::Json& resp = rec->merged["responses"];
                    if (!resp.isArray() || resp.size() == 0) missing = "responses/" + id + "-1.json";
                    else
                        for (const auto& rsp : resp.asArray()) {
                            const auto b = readBytes(dir / pathFromUtf8(rsp["file"].asString()));
                            std::optional<mg::Json> doc;
                            if (b) {
                                auto parsed = mg::Json::parse(*b);
                                if (parsed.ok()) doc = parsed.value();
                            }
                            if (!doc || sha256(*b) != rsp["sha256"].asString()) {
                                missing = rsp["file"].asString();
                                break;
                            }
                            // MG-1764: a receipt belongs to exactly one cell and one sequence number
                            if ((*doc)["attempt_id"].asString() != id) {
                                refused = "refused: receipt of another cell " + rsp["file"].asString();
                                break;
                            }
                            if ((*doc)["seq"].asInt() != rsp["seq"].asInt()) {
                                refused = "refused: receipt sequence " + rsp["file"].asString();
                                break;
                            }
                            transport.replayResponses[id + "-" + std::to_string(rsp["seq"].asInt())] = (*doc)["response"].asString();
                        }
                }
                if (op.timeoutS && !a.value("studio")) missing = "studio (cli_export needs --studio)";
                if (!refused.empty()) {
                    row["result"] = refused;
                    ++refusedReceipts;
                    rows.push(row);
                    continue;
                }
                if (!missing.empty()) {
                    row["result"] = "unavailable: response " + missing;
                    ++counts[2];
                    rows.push(row);
                    continue;
                }
                OpContext ctx;
                ctx.attemptId = id;
                mg::Json arm;
                for (const auto& x : plan["definition"]["arms"].asArray())
                    if (x["id"].asString() == at["arm"].asString()) arm = x;
                ctx.params = arm["params"].isObject() ? arm["params"] : mg::Json::object();
                ctx.brief = plan["briefs"].asArray()[static_cast<std::size_t>(at["brief_index"].asInt())];
                ctx.seed = static_cast<std::uint64_t>(at["seed"].asInt());
                ctx.briefSeed = at["brief_seed"].asString();
                ctx.mode = "replay";
                ctx.workDir = freshCellWorkspace(out, id);  // MG-1764: fresh private folder and cache per cell
                ctx.cacheDir = ctx.workDir / "cache";
                ctx.studio = a.value("studio").value_or("");
                ctx.transport = &transport;
                transport.beginAttempt(id);
                const OpOutcome o = op.fn(ctx);
                fs::remove_all(ctx.workDir, ec);
                const std::string recorded = rec->merged["artifact"]["sha256"].asString();
                const std::string now = o.status == "ok" ? sha256(o.artifact) : "";
                if (o.status == "ok") writeBytes(out / pathFromUtf8(id + "-" + o.artifactName), o.artifact);
                row["result"] = now == recorded ? "equal" : "differs";
                row["recorded_sha256"] = recorded;
                row["replay_sha256"] = now;
                ++counts[now == recorded ? 0 : 1];
                rows.push(row);
            }
            fs::remove(out / "work", ec);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.replay/1";
        r["plan_sha256"] = plan["plan_sha256"];
        r["unavailable"] = unavailable;
        r["attempts"] = rows;
        r["equal"] = counts[0];
        r["differs"] = counts[1];
        r["unavailable_attempts"] = counts[2];
        r["refused_receipts"] = refusedReceipts;
        mg::Json spy = mg::Json::object();
        spy["replay_calls"] = transport.mockCalls;
        spy["real_sends"] = transport.realSends;
        r["spy"] = spy;
        r["ran"] = unavailable.size() == 0;
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::rec
