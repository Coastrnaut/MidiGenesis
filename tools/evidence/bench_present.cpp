// MG-1354 (contract: specs/1354-mg-1354-privacy-provider-experiment-runner-mg-evidence-system-presen/contracts/
// bench-present.md): `mg_evidence bench-present --run DIR [--json]` presents one bench run folder honestly. A model
// name reported by a local or compatible endpoint is an unverified claim; a Claude model name is the provider's
// report; neither is ever shown as verified. A cell whose answers came from the checkpoint (replayed) is flagged and
// left out of the run's total. Reads DIR/result.json and DIR/cells.jsonl only; starts no program, reads no
// environment variable or credential and opens no connection.
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"
#include "midigenesis/core/json.h"

#include <cstdio>
#include <set>
#include <string>

namespace mgevidence {

namespace {

[[noreturn]] void refuse(const std::string& rule, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.bench_present." + rule, message);
}

std::string usd6(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6f", v);
    return b;
}

}  // namespace

Command benchPresentCommand() {
    Command c;
    c.name = "bench-present";
    c.summary = "MG-1354: present a bench run: endpoint model names as unverified claims, replayed cells left out of the total";
    c.schema = "mg.evidence.bench_present/1";
    c.usage = "--run DIR [--json]";
    c.valueOptions = {"run"};
    c.run = [](const Args& a) {
        const auto run = a.value("run");
        if (!run || run->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--run is required");
        const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
        const fs::path dir = fs::absolute(pathFromUtf8(*run)).lexically_normal();
        if (auto r = refusedPath(dir, base, "--run")) throw EvidenceError(kExitRefused, r->code, r->message);

        const auto summaryBytes = readBytes(dir / "result.json");
        if (!summaryBytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read result.json");
        auto parsed = mg::Json::parse(*summaryBytes);
        if (!parsed.ok() || !parsed.value().isObject()) refuse("summary", "result.json is not a JSON object");
        const mg::Json summary = parsed.value();
        if (summary["command"].asString() != "bench") refuse("not_bench", "result.json is not a bench run summary");
        if (!summary["provider"].isString() || !summary["model"].isString())
            refuse("summary", "result.json needs provider and model as text");
        const std::string provider = summary["provider"].asString(), requested = summary["model"].asString();
        const bool mock = summary["mock"].asBool(false);
        const std::string label = mock ? "mock" : provider == "claude" ? "provider_reported" : "endpoint_claim_unverified";

        const auto rowsBytes = readBytes(dir / "cells.jsonl");
        if (!rowsBytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read cells.jsonl");
        if (!rowsBytes->empty() && rowsBytes->back() != '\n') refuse("row", "cells.jsonl does not end in a line break");

        mg::Json cells = mg::Json::array();
        std::set<std::string> keys;
        double total = 0, excluded = 0;
        std::int64_t replayed = 0, unknown = 0, differs = 0, n = 0;
        std::size_t start = 0, lineNo = 0;
        while (start < rowsBytes->size()) {
            const std::size_t end = rowsBytes->find('\n', start);
            const std::string line = rowsBytes->substr(start, end - start);
            start = end + 1;
            ++lineNo;
            const std::string where = "cells.jsonl line " + std::to_string(lineNo);
            auto row = mg::Json::parse(line);
            if (!row.ok() || !row.value().isObject()) refuse("row", where + " is not a JSON object");
            const mg::Json& r = row.value();
            for (const char* f : {"arm", "prompt", "seed", "requests", "usd"})
                if (!r.contains(f)) refuse("row", where + " has no " + f);
            if (!r["requests"].isInt() || !r["usd"].isNumber()) refuse("row", where + " needs requests as an integer and usd as a number");
            const std::string key = r["arm"].asString() + "|" + r["prompt"].asString() + "|" + std::to_string(r["seed"].asInt());
            if (!keys.insert(key).second) refuse("duplicate_cell", where + " repeats the cell " + key);
            std::string replay = "unknown";
            mg::Json count = nullptr;
            if (r.contains("replayed_requests")) {
                const mg::Json& x = r["replayed_requests"];
                if (!x.isInt() || x.asInt() < 0 || x.asInt() > r["requests"].asInt())
                    refuse("row", where + " has replayed_requests outside 0.." + std::to_string(r["requests"].asInt()));
                count = x.asInt();
                replay = x.asInt() > 0 ? "replayed" : "not_replayed";
            }
            const double usd = r["usd"].asDouble();
            const bool counted = replay != "replayed";
            if (counted) total += usd;
            else excluded += usd;
            if (replay == "replayed") ++replayed;
            if (replay == "unknown") ++unknown;
            const std::string served = r["model"].asString().empty() ? requested : r["model"].asString();
            if (served != requested) ++differs;
            ++n;
            mg::Json cell = mg::Json::object();
            cell["arm"] = r["arm"];
            cell["prompt"] = r["prompt"];
            cell["seed"] = r["seed"];
            cell["served_model"] = served;
            cell["requested_model"] = requested;
            cell["model_label"] = label;
            cell["model_verified"] = false;
            cell["model_differs"] = served != requested;
            cell["replay"] = replay;
            cell["replayed_requests"] = count;
            cell["usd"] = usd6(usd);
            cell["counted_in_total"] = counted;
            cells.push(cell);
        }

        mg::Json rep = mg::Json::object();
        rep["schema"] = "mg.evidence.bench_present/1";
        rep["provider"] = provider;
        rep["requested_model"] = requested;
        rep["mock"] = mock;
        rep["cells"] = cells;
        rep["usd_total"] = usd6(total);
        rep["usd_replayed_excluded"] = usd6(excluded);
        const mg::Json& wire = summary["wire_log_totals"]["charged_usd"];
        rep["charged_usd_wire"] = wire.isNumber() ? mg::Json(usd6(wire.asDouble())) : mg::Json(nullptr);
        mg::Json counts = mg::Json::object();
        counts["cells"] = n;
        counts["replayed"] = replayed;
        counts["replay_unknown"] = unknown;
        counts["model_differs"] = differs;
        counts["endpoint_claims"] = label == "endpoint_claim_unverified" ? n : std::int64_t{0};
        rep["counts"] = counts;
        rep["note"] = mock ? mg::Json("mock: not a result") : mg::Json(nullptr);

        std::string text = "bench present: " + provider + " " + requested + " cells " + std::to_string(n) + " (replayed " +
                           std::to_string(replayed) + ", replay unknown " + std::to_string(unknown) + ")\n";
        text += "usd total " + usd6(total) + " (replayed excluded " + usd6(excluded) + "); charged per wire log " +
                (wire.isNumber() ? usd6(wire.asDouble()) : std::string("unknown")) + "\n";
        text += "model label " + label + "; model verified: no; cells with a different served model " + std::to_string(differs) + "\n";
        if (mock) text += "mock: not a result\n";
        Outcome o = Outcome::ok(rep);
        o.text = text;
        return o;
    };
    return c;
}

}  // namespace mgevidence
