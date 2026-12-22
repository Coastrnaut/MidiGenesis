// `studio audit export` (MG-677, R6-043; RP-169 U7): the session audit as content-free JSON lines with a
// per-configuration summary (mg::ai::exportAudit). Reads a raw session audit JSON file or an `MGAUDIT1 plain <sha256>`
// file; a DPAPI-encrypted audit is refused (decrypting it is a per-user act of the Qt layer, never done here). Needs no
// song. Exit codes from the one R6-061 table: 0 ok (result.outcome "exported"), 2 usage, 3 I/O, 4 parse, 7 existing
// output. Qt-free, offline: no provider, no network.
#include <algorithm>
#include <map>
#include <string>

#include "studio_audit_file.h"
#include "studio_core.h"

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/audit_cost.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

// Shared with `provider ... replay:<audit>` (MG-685); declared in studio_audit_file.h.
constexpr std::size_t kMaxAuditFileBytes = 64u * 1024u * 1024u;  // same bound as the studio's audit store

Result<ai::SessionAudit> readAuditFile(const std::string& path) {
    using R = Result<ai::SessionAudit>;
    auto text = readText(path, kMaxAuditFileBytes + 1);
    if (!text.ok()) return R::fail("studio.io.audit", "cannot read the audit file: " + text.error().message);
    std::string body = std::move(text).take();
    if (body.size() > kMaxAuditFileBytes) return R::fail("studio.io.audit", "the audit file is larger than 64 MiB");
    static const std::string kPlain = "MGAUDIT1 plain ";
    static const std::string kDpapi = "MGAUDIT1 dpapi";
    if (body.rfind(kDpapi, 0) == 0)
        return R::fail("studio.io.audit_encrypted",
                       "the audit is encrypted for a Windows user; open it in the studio and save an unencrypted copy to export it");
    if (body.rfind(kPlain, 0) == 0) {
        const std::size_t nl = body.find('\n');
        if (nl == std::string::npos) return R::fail("studio.parse.audit", "the audit header is incomplete");
        const std::string hash = body.substr(kPlain.size(), nl - kPlain.size());
        std::string json = body.substr(nl + 1);
        if (sha256Hex(json) != hash) return R::fail("studio.parse.audit", "the audit body does not match its SHA-256 header");
        body = std::move(json);
    }
    auto j = Json::parse(body);
    if (!j.ok()) return R::fail("studio.parse.audit", "the audit is not valid JSON");
    auto a = ai::auditFromJson(j.value());
    if (!a.ok()) return R::fail("studio.parse.audit", a.error().message);
    return a;
}

Result<ai::PriceTable> readPrices(const Json& p) {
    using R = Result<ai::PriceTable>;
    ai::PriceTable t;
    if (p.isNull()) return t;
    if (!p.isArray()) return R::fail("studio.usage.prices", "params.prices must be an array of {model, input_per_mtok, output_per_mtok, ...}");
    for (const auto& e : p.asArray()) {
        if (!e.isObject() || !e["model"].isString()) return R::fail("studio.usage.prices", "every price needs a string 'model'");
        ai::ModelPrice m;
        m.model = e["model"].asString();
        auto num = [&](const char* k, std::optional<double>& out) -> bool {
            if (!e.contains(k)) return true;
            if (!e[k].isNumber()) return false;
            out = e[k].asDouble();
            return true;
        };
        if (!num("input_per_mtok", m.inputPerMTok) || !num("output_per_mtok", m.outputPerMTok) ||
            !num("cache_write_per_mtok", m.cacheWritePerMTok) || !num("cache_read_per_mtok", m.cacheReadPerMTok))
            return R::fail("studio.usage.prices", "prices must be numbers per million tokens");
        if (auto s = t.set(m); !s.ok()) return R::fail("studio.usage.prices", s.error().message);
    }
    return t;
}

namespace {

// MG-3080: the person's reservation ceilings per call seq. Unknown seq, repeated seq, a negative or non-number ceiling,
// or more than 4096 entries: studio.usage.reservations.
Result<std::map<int, double>> readReservations(const Json& p, const ai::SessionAudit& audit) {
    using R = Result<std::map<int, double>>;
    std::map<int, double> out;
    if (p.isNull()) return out;
    if (!p.isArray() || p.size() > 4096) return R::fail("studio.usage.reservations", "params.reservations must be an array of at most 4096 {seq, usd_ceiling}");
    for (const auto& e : p.asArray()) {
        if (!e.isObject() || !e["seq"].isInt() || !e["usd_ceiling"].isNumber() || e["usd_ceiling"].asDouble() < 0 || e["seq"].asInt() < 0)
            return R::fail("studio.usage.reservations", "every reservation needs an integer seq and a usd_ceiling of at least 0");
        const int seq = static_cast<int>(e["seq"].asInt());
        const bool inAudit = std::any_of(audit.records.begin(), audit.records.end(), [&](const ai::AuditRecord& r) { return r.seq == seq; });
        if (!inAudit) return R::fail("studio.usage.reservations", "reservation for call " + std::to_string(seq) + ", which is not in the audit");
        if (!out.emplace(seq, e["usd_ceiling"].asDouble()).second)
            return R::fail("studio.usage.reservations", "reservation for call " + std::to_string(seq) + " given twice");
    }
    return out;
}

Result<Json> cmdAuditExport(Invocation& inv) {
    std::string auditPath;
    const Json& args = inv.params["args"];
    if (inv.params["audit"].isString()) auditPath = inv.params["audit"].asString();
    if (auditPath.empty() && args.isArray() && args.size() > 0 && args.asArray()[0].isString()) auditPath = args.asArray()[0].asString();
    if (auditPath.empty()) return Result<Json>::fail("studio.usage.audit", "name the audit file: studio audit export <audit file> --out FILE");
    if (args.isArray() && args.size() > 1) return Result<Json>::fail("studio.usage.audit", "give exactly one audit file");
    const Json& out = inv.params["out"];
    if (!out.isString() || out.asString().empty()) return Result<Json>::fail("studio.usage.out", "give the output file: --out FILE");
    auto prices = readPrices(inv.params["prices"]);
    if (!prices.ok()) return Result<Json>(prices.error());
    auto audit = readAuditFile(auditPath);
    if (!audit.ok()) return Result<Json>(audit.error());
    auto ceilings = readReservations(inv.params["reservations"], audit.value());
    if (!ceilings.ok()) return Result<Json>(ceilings.error());
    const ai::AuditExport e = ai::exportAudit(audit.value(), prices.value());
    auto written = inv.writeOutput(out.asString(), e.jsonl, "jsonl");
    if (!written.ok()) return written;
    if (audit->overflow > 0)
        inv.warnings.push_back("the audit stopped recording after " + std::to_string(audit->records.size()) + " records; " +
                               std::to_string(audit->overflow) + " later calls are not in it");
    Json j = Json::object();
    j["outcome"] = "exported";
    j["records"] = Json(static_cast<std::uint64_t>(audit->records.size()));
    j["overflow"] = Json(static_cast<std::int64_t>(audit->overflow));
    j["calls"] = e.calls;
    j["summary"] = e.summary;
    j["cost"] = ai::auditCostReview(audit.value(), prices.value(), ceilings.value()).toJson();  // MG-3080
    j["output"] = written.value();
    return j;
}

// MG-2357: two recorded runs side by side, only under one task contract. Reads two files, writes and sends nothing.
Result<Json> cmdAuditCompare(Invocation& inv) {
    const Json& args = inv.params["args"];
    if (!args.isArray() || args.size() != 2 || !args.asArray()[0].isString() || !args.asArray()[1].isString() ||
        args.asArray()[0].asString().empty() || args.asArray()[1].asString().empty())
        return Result<Json>::fail("studio.usage.audit", "name two audit files: studio audit compare <audit A> <audit B>");
    auto a = readAuditFile(args.asArray()[0].asString());
    if (!a.ok()) return Result<Json>(a.error());
    auto b = readAuditFile(args.asArray()[1].asString());
    if (!b.ok()) return Result<Json>(b.error());
    const ai::AuditComparison c = ai::compareAudits(a.value(), b.value());
    if (c.mock) inv.warnings.push_back("a run used a mock or replay provider: this says nothing about a real model");
    Json j = ai::auditComparisonJson(c);
    j["outcome"] = c.comparable ? "comparable" : "not_comparable";
    return j;
}

}  // namespace

namespace {

// Catalog record (MG-684): literal JSON; a literal that does not parse leaves the record incomplete, which
// core.r6_studio_catalog_schema reports.
Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo auditExportCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["out"], "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 4096},
                 "description": "the audit file (positional word): raw session audit JSON or an MGAUDIT1 plain file"},
        "audit": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the audit file, request form"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "output JSON-lines file"},
        "overwrite": {"type": "boolean", "description": "replace an existing output file"},
        "reservations": {"type": "array", "maxItems": 4096, "description": "MG-3080: the person's budget reservation per call, the only ceiling an unknown cost may have",
                 "items": {"type": "object", "additionalProperties": false, "required": ["seq", "usd_ceiling"], "properties": {
                     "seq": {"type": "integer", "minimum": 0}, "usd_ceiling": {"type": "number", "minimum": 0}}}},
        "prices": {"type": "array", "maxItems": 256, "description": "user prices per million tokens; without one a non-mock call's usd is null",
                   "items": {"type": "object", "additionalProperties": false, "required": ["model"], "properties": {
                       "model": {"type": "string", "minLength": 1, "maxLength": 256},
                       "input_per_mtok": {"type": "number", "minimum": 0}, "output_per_mtok": {"type": "number", "minimum": 0},
                       "cache_write_per_mtok": {"type": "number", "minimum": 0}, "cache_read_per_mtok": {"type": "number", "minimum": 0}}}}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "records", "overflow", "calls", "summary", "cost", "output"], "properties": {
        "cost": {"type": "object", "description": "MG-3080: known total, upper bound only from reservations, cost per approval; also usd_upper_bound, usd_per_approval and usd_per_approval_upper_bound (number, or null when undefined)",
            "required": ["usd_known", "calls_known", "calls_upper_bound", "calls_unbounded", "ceilings_used", "ceilings_unused",
                         "approvals", "usd_per_approval_reason", "calls"],
            "properties": {"usd_known": {"type": "number"}, "calls_known": {"type": "integer", "minimum": 0},
                "calls_upper_bound": {"type": "integer", "minimum": 0}, "calls_unbounded": {"type": "integer", "minimum": 0},
                "ceilings_used": {"type": "integer", "minimum": 0}, "ceilings_unused": {"type": "integer", "minimum": 0},
                "approvals": {"type": "integer", "minimum": 0},
                "usd_per_approval_reason": {"type": "string", "enum": ["", "no approvals", "cost unknown"]},
                "calls": {"type": "array", "items": {"type": "object", "description": "one call; also usd and usd_upper_bound (number, or null)",
                    "required": ["seq", "basis"], "properties": {
                    "seq": {"type": "integer"}, "basis": {"type": "string", "enum": ["known", "upper_bound", "unbounded"]}}}}}},
        "outcome": {"type": "string", "enum": ["exported"]},
        "records": {"type": "integer", "minimum": 0}, "overflow": {"type": "integer", "minimum": 0},
        "calls": {"type": "array", "items": {"type": "object",
            "description": "one call; also usd (number, or null when unknown) and millis (integer, or null when unknown)", "required": ["seq", "provider", "class", "model", "pinned_model", "runtime", "weight_format",
            "quantisation", "stop_reason", "stop_reason_raw", "failure_code", "failure_kind", "tokens", "tool_count"],
            "properties": {"seq": {"type": "integer"}, "provider": {"type": "string"},
            "class": {"type": "string", "enum": ["mock", "replay", "local", "cloud", "offline"]}, "model": {"type": "string"},
            "pinned_model": {"type": "string"}, "model_reported": {"type": "boolean"},
            "pin_status": {"type": "string", "enum": ["held", "not held", "not reported", "not proven"],
                "description": "MG-1331: only for a pinned call. held: the answer named exactly the pinned model; not held: another model was asked for or answered; not reported: no answer named a model; not proven: an older record that claims held although its answer named no model"},
            "runtime": {"type": "string"}, "weight_format": {"type": "string"}, "quantisation": {"type": "string"},
            "stop_reason": {"type": "string"}, "stop_reason_raw": {"type": "string"}, "failure_code": {"type": "string"},
            "failure_kind": {"type": "string"}, "tokens": {"type": "object"},
            "tool_count": {"type": "integer", "minimum": 0}}}},
        "summary": {"type": "array", "items": {"type": "object",
            "description": "one configuration; also usd (number, or null when any call's cost is unknown)", "required": ["configuration", "calls", "failures", "tokens",
            "usd_unknown_calls", "millis_total", "millis_known_calls", "stop_reasons"],
            "properties": {"configuration": {"type": "object"}, "calls": {"type": "integer", "minimum": 0},
            "failures": {"type": "integer", "minimum": 0}, "tokens": {"type": "object"},
            "usd_unknown_calls": {"type": "integer", "minimum": 0}, "millis_total": {"type": "integer", "minimum": 0},
            "millis_known_calls": {"type": "integer", "minimum": 0}, "stop_reasons": {"type": "object"}}}},
        "output": {"type": "object", "required": ["format", "bytes", "sha256", "written"], "properties": {
            "format": {"type": "string"}, "bytes": {"type": "integer", "minimum": 0}, "sha256": {"type": "string"},
            "written": {"type": "boolean"}}}}})json");
    c.outcomes = {"exported"};
    c.sideEffect = "read";  // the audit is only read; --out writes a new file
    c.baseRevision = "none";
    // The catalog placeholders name no audit file, so the run examples show the documented refusals; a real run is
    // `studio audit export AUDIT.json --out {outdir}/calls.jsonl --json` (docs/cli/README.md).
    c.examples = {{{"studio", "audit", "export", "{outdir}/no-such-audit.json", "--out", "{outdir}/calls.jsonl", "--json"}, 3,
                   "an audit file that does not exist is refused with studio.io.audit and nothing is written"},
                  {{"studio", "audit", "export", "--out", "{outdir}/calls.jsonl", "--json"}, 2,
                   "without the audit file argument the command is refused with studio.usage.audit"}};
    return c;
}

CatalogInfo auditCompareCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "maxItems": 2, "items": {"type": "string", "minLength": 1, "maxLength": 4096},
                 "description": "the two audit files (positional words): raw session audit JSON or MGAUDIT1 plain files"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["outcome", "comparable", "reasons", "runs", "mock"], "properties": {
        "outcome": {"type": "string", "enum": ["comparable", "not_comparable"]},
        "comparable": {"type": "boolean", "description": "MG-2357: true only when both runs had the same prompt format, system prompt, brief, tools, output schema and budget caps"},
        "reasons": {"type": "array", "description": "every task-contract field that differs or is unknown", "items": {"type": "string",
            "enum": ["prompt_format", "system_hash", "brief_hash", "tool_schema_hash", "output_schema_hash", "budget", "setup_unknown", "contract_changed"]}},
        "mock": {"type": "boolean", "description": "a run used a mock or replay provider; it says nothing about a real model"},
        "runs": {"type": "array", "description": "the recorded facts of both runs in the order given, no ranking; empty when not comparable",
            "items": {"type": "object", "description": "one run; also effort, temperature, latency_ms_total and accepted_score_hash (null when none or unknown)",
            "required": ["provider", "provider_class", "mock", "model_requested", "models_served", "max_output_tokens", "calls", "failures", "usage",
                         "usage_unreported_calls", "outcome"],
            "properties": {"provider": {"type": "string"}, "provider_class": {"type": "string"}, "mock": {"type": "boolean"},
                "model_requested": {"type": "string"}, "models_served": {"type": "array", "items": {"type": "string"}},
                "max_output_tokens": {"type": "integer"}, "calls": {"type": "integer", "minimum": 0}, "failures": {"type": "integer", "minimum": 0},
                "usage": {"type": "object"}, "usage_unreported_calls": {"type": "integer", "minimum": 0},
                "outcome": {"type": "string", "description": "accepted, answered, no_calls or the last call's failure code"}}}}}})json");
    c.outcomes = {"comparable", "not_comparable"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "audit", "compare", "{outdir}/no-such-a.json", "{outdir}/no-such-b.json", "--json"}, 3,
                   "an audit file that does not exist is refused with studio.io.audit"},
                  {{"studio", "audit", "compare", "{outdir}/no-such-a.json", "--json"}, 2,
                   "one audit file is not a comparison: refused with studio.usage.audit"}};
    return c;
}

}  // namespace

void addAuditCommands(Registry& r) {
    CommandRow row{"audit export",
                   "the session audit as content-free JSON lines with a per-configuration summary (--out FILE; no song needed)",
                   nullptr,
                   false,
                   {0, 1, 2, 3, 4, 7},
                   cmdAuditExport};
    row.catalog = auditExportCatalog();
    row.songOptional = true;
    r.add(std::move(row));
    CommandRow compare{"audit compare",
                       "two session audits side by side, only when both runs had the same prompt, tools and budget (no song needed)",
                       nullptr,
                       false,
                       {0, 1, 2, 3, 4},
                       cmdAuditCompare};
    compare.catalog = auditCompareCatalog();
    compare.songOptional = true;
    r.add(std::move(compare));
}

}  // namespace mg::studio
