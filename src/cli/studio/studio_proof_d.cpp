// MG-3592 T011: `studio proof-d record <project-dir> --budget <proof-budget.jsonl> --run <id> [--out <dir>]
// [--outcomes <file>]`. Builds the proof D live record from the project's Claude Code call records
// (<project>/provider/claude-cli/calls.jsonl, schema mg.studio_cli_call/1, MG-3588), its refusal log (refusals.jsonl) and the
// durable proof budget (mg.proof_budget_row/1). Writes <out>/<id>/record.json (default out/proof-d) and returns the
// summary table for docs/lab/engineering/reports/proof-d-record.md. Reads names and hashes only: replies, transcripts,
// credentials, keys and request logs are never read or copied. Offline; starts nothing.
// Contract: specs/3592-mg-3592-proof-d-cases/contracts/proof-d.md.
#include <map>
#include <set>
#include <sstream>
#include <string>

#include "studio_core.h"

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/record_append.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// One JSON object per line. MG-4774: a line that does not read (cut off, for example) doesn't hide the others; it is named in
// `damaged`, so the record is never called complete.
Result<std::vector<Json>> readJsonLines(const fs::path& file, const char* what, JsonArray& damaged) {
    std::error_code ec;
    if (!fs::exists(file, ec)) return Error{"studio.io.proofd", std::string("cannot read ") + what};
    const auto lines = readRecordLines(file);
    if (!lines.ok()) return Error{"studio.io.proofd", std::string("cannot read ") + what};
    std::vector<Json> out;
    for (const auto& line : lines.value()) {
        auto j = Json::parse(line.text);
        if (j.ok() && j.value().isObject()) out.push_back(std::move(j).take());
        else damaged.push_back(Json(JsonObject{{"file", Json(std::string(what))}, {"line", Json(static_cast<std::int64_t>(line.number))}}));
    }
    return out;
}

// Refusal codes that stop the live protocol (contracts/proof-d.md, the protocol's stop rules).
bool stopCode(const std::string& c) {
    return c == "cli.api_key_source" || c == "cli.usage.unknown" || c == "cli.usage.weekly_stop" || c == "cli.calls.cap" ||
           c == "cli.proof.budget_spent" || c == "cli.proof.budget_unknown" || c == "regen.outside_scope";
}

std::string cell(const Json& j) {
    if (j.isString()) return j.asString();
    if (j.isNull()) return "-";
    return j.dump();
}

Result<Json> cmdRecord(Invocation& inv) {
    using R = Result<Json>;
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 1 || !args.asArray()[0].isString())
        return R::fail("studio.usage.proofd", "give the project folder: studio proof-d record <project-dir> --budget <file> --run <id>");
    const std::string run = inv.params["run"].asString();
    if (run.empty() || run.find_first_of("/\\:") != std::string::npos || run == "." || run == "..")
        return R::fail("studio.usage.proofd", "--run <id> is required: one folder name (no slashes)");
    const fs::path project = pathFromUtf8(args.asArray()[0].asString());
    const fs::path provider = project / "provider" / "claude-cli";
    std::error_code ec;
    if (!fs::exists(provider / "calls.jsonl", ec))
        return R::fail("studio.refused.proofd.no_audit", "the project has no Claude Code call records (provider/claude-cli/calls.jsonl)");
    const std::string budgetPath = inv.params["budget"].asString();
    if (budgetPath.empty() || !fs::exists(pathFromUtf8(budgetPath), ec))
        return R::fail("studio.refused.proofd.no_budget", "the proof budget record is missing: give --budget <proof-budget.jsonl>");
    auto budget = ai::readProofBudget(pathFromUtf8(budgetPath), false);
    if (!budget) return R::fail("studio.refused.proofd.no_budget", budget.error().message);
    JsonArray damaged;
    auto calls = readJsonLines(provider / "calls.jsonl", "calls.jsonl", damaged);
    if (!calls) return R(calls.error());
    // MG-4716 (MG-3655 FR-010): records of different arms (the Claude API route beside Claude Code) are never read as one set.
    if (const Status pooled = ai::apiroute::checkArmsNotPooled(calls.value()); !pooled.ok()) return R(pooled.error());
    std::vector<Json> refusals;
    if (fs::exists(provider / "refusals.jsonl", ec)) {
        auto r = readJsonLines(provider / "refusals.jsonl", "refusals.jsonl", damaged);
        if (!r) return R(r.error());
        refusals = std::move(r).take();
    }
    // Optional verb outcomes (MG-3589/3590): one object per line {call_number, outcome, delta, scope_leak}.
    std::map<std::int64_t, Json> outcomes;
    if (const std::string o = inv.params["outcomes"].asString(); !o.empty()) {
        auto r = readJsonLines(pathFromUtf8(o), "the outcomes file", damaged);
        if (!r) return R(r.error());
        for (auto& j : r.value()) outcomes[j["call_number"].asInt()] = j;
    }

    const ai::ProofUse used = ai::proofUse(budget.value(), ai::ProofRun::D);
    const int dSends = used.share, total = used.total;
    int cutOff = 0;  // MG-4775: lines whose writing was cut off; each counts as used, but proves no fifth send of D
    for (const auto& row : budget.value()) cutOff += row.cutOff ? 1 : 0;
    const bool overCap = dSends - cutOff > ai::proofShare(ai::ProofRun::D) || total > ai::kProofBudgetTotal;

    JsonArray rows;
    std::ostringstream table;
    table << "| attempt | verb | preview sha256 | sent sha256 | reply sha256 | outcome | cli version | auth mode | five-hour | weekly | "
             "reading source, age | run end | stop rule |\n";
    table << "|---|---|---|---|---|---|---|---|---|---|---|---|---|\n";
    int mismatched = 0, leaks = 0;
    std::string firstStop;
    for (const auto& c : calls.value()) {
        if (c["schema"].asString() != "mg.studio_cli_call/1") return R::fail("studio.parse.proofd", "calls.jsonl holds a record of another schema");
        if (c["proof_run"].asString() != "D") continue;  // only proof D sends are D's record
        const std::int64_t n = c["call_number"].asInt();
        const Json oc = outcomes.count(n) ? outcomes[n] : Json();
        const bool hashOk = c["sent_sha256"].asString() == c["outbound_sha256"].asString();
        const bool leak = oc["scope_leak"].asBool(false);
        if (!hashOk) ++mismatched;
        if (leak) ++leaks;
        std::string stop = leak ? "scope_leak" : (c["failure_code"].asString() == "cli.usage.weekly_stop" ? "weekly_stop" : "");
        if (!stop.empty() && firstStop.empty()) firstStop = stop;
        Json row = Json::object();
        row["attempt"] = Json(n);
        row["verb"] = c["verb"];
        row["preview_sha256"] = c["outbound_sha256"];
        row["sent_sha256"] = c["sent_sha256"];
        row["sent_matches_preview"] = hashOk;
        row["reply_sha256"] = c["reply_sha256"];
        row["outcome"] = oc.isNull() ? Json("not_recorded") : oc["outcome"];
        row["delta"] = oc["delta"];
        row["cli_version"] = c["cli_version"];
        row["flags"] = c["flags"];
        row["auth_mode"] = c["auth_mode"];
        row["usage"] = c["usage"];
        row["run_end"] = c["run_end"];
        row["failure_code"] = c["failure_code"];
        row["mock"] = c["mock"];
        row["stop_rule"] = stop.empty() ? Json(nullptr) : Json(stop);
        const Json& u = c["usage"];
        table << "| " << n << " | " << cell(c["verb"]) << " | " << cell(c["outbound_sha256"]) << " | " << cell(c["sent_sha256"]) << " | "
              << cell(c["reply_sha256"]) << " | " << cell(row["outcome"]) << " | " << cell(c["cli_version"]) << " | "
              << cell(c["auth_mode"]) << " | " << cell(u["five_hour_percent"]) << " | " << cell(u["weekly_percent"]) << " | "
              << cell(u["source"]) << ", " << cell(u["age_seconds"]) << " s | " << cell(c["run_end"]) << " | " << (stop.empty() ? "-" : stop)
              << " |\n";
        rows.push_back(std::move(row));
    }
    JsonArray stops;
    for (const auto& r : refusals) {
        const std::string code = r["code"].asString();
        if (!stopCode(code)) continue;
        stops.push_back(Json(JsonObject{{"at", r["at"]}, {"code", code}, {"verb", r["verb"]}}));
        if (firstStop.empty()) firstStop = code;
    }
    table << "\nD sends " << dSends << " of 4; proof budget " << total << " of 24"
          << (overCap ? " (OVER CAP)" : "")
          << (cutOff ? ". Lines cut off while they were written: " + std::to_string(cutOff) + "; each counts as one used send of every proof" : std::string())
          << ". Stop rule: " << (firstStop.empty() ? "none" : firstStop) << ".\n";
    std::string damagedText;
    for (const Json& d : damaged) damagedText += (damagedText.empty() ? "" : ", ") + d["file"].asString() + " line " + std::to_string(d["line"].asInt());
    if (!damaged.empty()) table << "Not complete, these lines can't be read: " << damagedText << ".\n";
    const bool complete = damaged.empty();

    Json rec = Json::object();
    rec["schema"] = "mg.proofd.record/1";
    rec["run"] = run;
    rec["rows"] = Json(std::move(rows));
    rec["refusal_stops"] = Json(std::move(stops));
    rec["d_sends"] = Json(dSends);
    rec["d_share"] = Json(ai::proofShare(ai::ProofRun::D));
    rec["budget_total"] = Json(total);
    rec["budget_cap"] = Json(ai::kProofBudgetTotal);
    rec["over_cap"] = overCap;
    if (cutOff) rec["budget_cut_off_lines"] = Json(cutOff);
    if (!complete) rec["damaged_lines"] = Json(std::move(damaged));
    rec["sent_preview_mismatches"] = Json(mismatched);
    rec["scope_leaks"] = Json(leaks);
    rec["stop_rule"] = firstStop.empty() ? Json(nullptr) : Json(firstStop);

    const std::string outDir = inv.params["out"].isString() && !inv.params["out"].asString().empty() ? inv.params["out"].asString()
                                                                                                       : std::string("out/proof-d");
    const fs::path target = pathFromUtf8(outDir) / pathFromUtf8(run);
    const std::string file = pathToUtf8(target / "record.json"), text = rec.dump(2) + "\n";
    // MG-5008: a practice run makes no folder. The real run makes it, so a missing one is no fault.
    const bool wouldMakeFolder = inv.dryRun && !fs::is_directory(target, ec);
    if (!inv.dryRun) fs::create_directories(target, ec);
    if (!inv.dryRun && ec) return R::fail("studio.io.proofd", "the run folder cannot be created");
    if (wouldMakeFolder)
        if (auto place = inv.checkOutputPlace(file); !place.ok() && place.error().code != "studio.io.output") return R(place.error());
    auto w = wouldMakeFolder ? R(Json(JsonObject{{"format", "json"}, {"bytes", Json(static_cast<std::uint64_t>(text.size()))},
                                                 {"sha256", sha256Hex(text)}, {"written", false}}))
                             : inv.writeOutput(file, text, "json");
    if (!w.ok()) return R(w.error());

    Json j = Json::object();
    j["schema"] = "mg.proofd.record/1";
    j["outcome"] = overCap ? "over_cap" : (mismatched || leaks || !complete ? "mismatch" : "ok");
    j["attempts"] = Json(static_cast<std::int64_t>(rec["rows"].size()));
    j["d_sends"] = Json(dSends);
    j["budget_total"] = Json(total);
    j["over_cap"] = overCap;
    j["stop_rule"] = firstStop.empty() ? std::string("none") : firstStop;  // "none" when no stop rule fired
    j["summary"] = table.str();
    j["written"] = w.value();
    if (overCap) inv.warnings.push_back("proofd.over_cap: the proof budget shows more than 4 D sends or more than 24 in total");
    if (!complete) inv.warnings.push_back("proofd.damaged_lines: these lines can't be read, so the record isn't complete: " + damagedText);
    return j;
}

CatalogInfo recordCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "the project folder whose provider/claude-cli call records are read"},
        "budget": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "required: the studio's proof-budget.jsonl"},
        "run": {"type": "string", "minLength": 1, "maxLength": 128, "description": "required: the run id (one folder name)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the folder that receives <run>/record.json (default out/proof-d)"},
        "outcomes": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "optional verb outcomes, one JSON object per line"},
        "overwrite": {"type": "boolean", "description": "replace an existing record.json"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "outcome", "attempts", "d_sends", "budget_total", "over_cap", "summary"], "properties": {
        "schema": {"type": "string", "enum": ["mg.proofd.record/1"]}, "outcome": {"type": "string", "enum": ["ok", "mismatch", "over_cap"]},
        "attempts": {"type": "integer", "minimum": 0}, "d_sends": {"type": "integer", "minimum": 0}, "budget_total": {"type": "integer", "minimum": 0},
        "over_cap": {"type": "boolean"}, "stop_rule": {"type": "string", "description": "the first refusal that stops the protocol, or none"}, "summary": {"type": "string"}, "written": {"type": "object"}}})json");
    c.outcomes = {"ok", "mismatch", "over_cap"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "proof-d", "record", "{outdir}", "--json"}, 2, "without --run is studio.usage.proofd"},
                  {{"studio", "proof-d", "record", "{outdir}", "--run", "r1", "--budget", "{outdir}/b.jsonl", "--json"}, 7,
                   "a project without call records is studio.refused.proofd.no_audit"}};
    return c;
}

}  // namespace

void addProofDCommands(Registry& r) {
    CommandRow record{"proof-d record",
                      "build the proof D live record from a project's Claude Code call records and the proof budget (hashes only); outcome ok | mismatch | over_cap",
                      nullptr, false, {0, 1, 2, 3, 4, 7}, cmdRecord};
    record.catalog = recordCatalog();
    record.songOptional = true;
    r.add(std::move(record));
}

}  // namespace mg::studio
