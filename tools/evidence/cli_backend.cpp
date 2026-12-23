// MG-1221: `mg_evidence backend-fields --in CELLS.jsonl [--out REPORT.json]` and the validator of the cell record
// contract mg.evidence.cell_backend/1 (cli_backend.h). Exit codes (MG-1023 table): 0 every cell valid, 7 refused at the
// first defect (no report), 2 usage, 3 io. Reads only --in; never opens a transcript, an environment variable or a
// credential file, starts no program and uses no network (owner Q6, Q7).
#include "cli_backend.h"

#include "canonjson.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <utility>

namespace mgevidence {

namespace clibackend {

namespace {

[[noreturn]] void refuse(const std::string& detail, int line, const std::string& cell, const std::string& field,
                         const std::string& reason) {
    throw EvidenceError(kExitRefused, "backend_fields." + detail,
                        "line " + std::to_string(line) + " cell " + (cell.empty() ? "?" : cell) + ": " + field + ": " +
                            reason);
}

std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool secretLikeName(const std::string& name) {
    static const std::vector<std::string> kParts = {"api_key", "apikey",     "auth_token", "access_token",
                                                    "authorization", "credential", "password", "secret"};
    const std::string n = lower(name);
    return std::any_of(kParts.begin(), kParts.end(), [&](const std::string& p) { return n.find(p) != std::string::npos; });
}

bool isHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

struct LineCtx {
    int line;
    std::string cell;
    const mg::Json& rec;

    const mg::Json& need(const std::string& field) const {
        if (!rec.contains(field) || rec[field].isNull()) refuse("missing", line, cell, field, "required field absent");
        return rec[field];
    }
    std::string text(const std::string& field) const {
        const mg::Json& v = need(field);
        if (!v.isString() || v.asString().empty()) refuse("missing", line, cell, field, "must be non-empty text");
        return v.asString();
    }
    std::int64_t integer(const std::string& field, std::int64_t lo, std::int64_t hi) const {
        const mg::Json& v = need(field);
        if (!v.isInt() || v.asInt() < lo || v.asInt() > hi)
            refuse("range", line, cell, field,
                   "must be an integer in " + std::to_string(lo) + ".." + (hi == INT64_MAX ? "" : std::to_string(hi)));
        return v.asInt();
    }
    void equals(const std::string& field, const std::string& want) const {
        const std::string got = text(field);
        if (got != want) refuse("mismatch", line, cell, field, "must be " + want + ", got " + got);
    }
    void hex(const std::string& field) const {
        if (!isHex64(text(field))) refuse("format", line, cell, field, "must be 64 lower-case hex digits");
    }
};

void cliFields(const LineCtx& c, bool mock) {
    const std::string version = c.text("cli_version");
    if (version == "not_reported" && !mock)
        refuse("cli_version_unreported", c.line, c.cell, "cli_version",
               "not_reported is accepted only on a mock cell (owner Q5: CLI version per cell)");
    c.hex("cli_binary_sha256");
    c.text("host");
    c.equals("auth_mode", "subscription");
    const mg::Json& flags = c.need("isolation_flags");
    if (!flags.isObject()) refuse("missing", c.line, c.cell, "isolation_flags", "must be an object");
    for (const auto& item : kIsolationItems)
        if (!flags.contains(item) || flags[item].isNull())
            refuse("isolation_incomplete", c.line, c.cell, "isolation_flags." + item, "research v2 isolation item absent");
    const mg::Json& cm = c.need("cannot_match");
    if (!cm.isArray()) refuse("missing", c.line, c.cell, "cannot_match", "must be a list");
    std::set<std::string> have;
    for (const auto& e : cm.asArray())
        if (e.isString()) have.insert(e.asString());
    for (const auto& item : kCannotMatchMinimum)
        if (!have.count(item)) refuse("cannot_match_incomplete", c.line, c.cell, "cannot_match", "lacks " + item);
    c.equals("cost_basis", "estimate_subscription");
    c.hex("transcript_sha256");
    if (c.rec.contains("transcript_path") && !c.rec["transcript_path"].isNull()) {
        const std::string p = c.rec["transcript_path"].isString() ? c.rec["transcript_path"].asString() : "";
        const bool relative = !p.empty() && p[0] != '/' && p[0] != '\\' && p.find(':') == std::string::npos;
        if (!relative || p.rfind("out/", 0) != 0 || p.find("..") != std::string::npos)
            refuse("transcript_outside_out", c.line, c.cell, "transcript_path",
                   "transcripts stay in out/ run folders (owner Q7); give a relative path starting out/");
    }
}

}  // namespace

CellSet validateCellRecords(const std::string& text) {
    CellSet set;
    std::set<std::pair<std::string, std::int64_t>> seen;
    int lineNo = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t nl = text.find('\n', pos);
        std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;
        std::string err;
        const auto parsed = parseJson(line, &err);
        if (!parsed || !parsed->isObject()) refuse("parse", lineNo, "", "line", "not a JSON object");
        const mg::Json& rec = *parsed;
        for (const auto& [name, value] : rec.asObject()) {
            (void)value;
            if (secretLikeName(name))  // the value is never printed (owner Q6)
                refuse("secret_field", lineNo, "", "<secret-like name>", "secret-like field refused; value not read");
        }
        const std::string cell = rec["cell_id"].isString() ? rec["cell_id"].asString() : "";
        LineCtx c{lineNo, cell, rec};
        CellRecord r;
        r.line = lineNo;
        r.cellId = c.text("cell_id");
        r.attempt = c.integer("attempt", 1, INT64_MAX);
        r.backend = c.text("backend");
        if (r.backend != "api" && r.backend != "cli")
            refuse("unknown_backend", lineNo, cell, "backend", "must be api or cli, got " + r.backend);
        const mg::Json& mock = c.need("mock");
        if (!mock.isBool()) refuse("missing", lineNo, cell, "mock", "must be true or false");
        r.mock = mock.asBool();
        c.text("requested_model");
        r.loopTurnBudget = c.integer("loop_turn_budget", 1, 32);
        c.equals("turns_counted_by", r.backend);
        if (r.backend == "api") {
            for (const auto& f : kCliOnlyFields)
                if (rec.contains(f)) refuse("api_has_cli_field", lineNo, cell, f, "a CLI-only field on an API cell");
            ++set.api;
        } else {
            cliFields(c, r.mock);
            r.cliVersion = rec["cli_version"].asString();
            ++set.cli;
        }
        if (rec.contains("safety_stop_group")) {  // MG-4164: optional; the words of the factory cells line
            const mg::Json& g = rec["safety_stop_group"];
            r.safetyStopGroup = g.isString() ? g.asString() : "";
            if (r.safetyStopGroup != "answered_after_safety_stop" && r.safetyStopGroup != "safety_stop_unknown")
                refuse("safety_stop_group", lineNo, cell, "safety_stop_group", "must be answered_after_safety_stop or safety_stop_unknown");
        }
        if (!seen.insert({r.cellId, r.attempt}).second)
            refuse("duplicate", lineNo, cell, "cell_id", "cell and attempt " + std::to_string(r.attempt) + " repeated");
        set.cells.push_back(std::move(r));
    }
    if (set.cells.empty()) throw EvidenceError(kExitRefused, "backend_fields.empty", "no cell records: a check over zero cells proves nothing");
    return set;
}

}  // namespace clibackend

namespace {

std::string readIn(const std::string& path) {
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + path);
    return *bytes;
}

Outcome runFields(const Args& a) {
    const auto in = a.value("in");
    if (!in) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--in FILE is required");
    const auto set = clibackend::validateCellRecords(readIn(*in));
    mg::JsonArray cells;
    for (const auto& r : set.cells) {
        mg::JsonObject o;
        o["cell_id"] = r.cellId;
        o["attempt"] = r.attempt;
        o["backend"] = r.backend;
        o["mock"] = r.mock;
        o["loop_turn_budget"] = r.loopTurnBudget;
        if (r.backend == "cli") o["cli_version"] = r.cliVersion;
        cells.emplace_back(std::move(o));
    }
    mg::Json report = mg::Json::object();
    report["schema"] = clibackend::kFieldsReportSchema;
    report["cell_schema"] = clibackend::kCellSchema;
    report["cells"] = mg::Json(std::move(cells));
    mg::Json counts = mg::Json::object();
    counts["api"] = set.api;
    counts["cli"] = set.cli;
    counts["cells"] = static_cast<std::int64_t>(set.cells.size());
    report["counts"] = counts;
    const std::string text = dumps(report, Form::Pretty);
    if (const auto out = a.value("out"))
        if (!atomicWrite(pathFromUtf8(*out), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + *out);
    mg::Json result = mg::Json::object();
    result["counts"] = counts;
    result["report_sha256"] = mg::sha256Hex(text);
    Outcome o = Outcome::ok(result);
    o.text = "backend-fields: ok cells=" + std::to_string(set.cells.size()) + " api=" + std::to_string(set.api) +
             " cli=" + std::to_string(set.cli) + "\n";
    return o;
}

}  // namespace

std::vector<Command> cliBackendCommands() {
    Command f;
    f.name = "backend-fields";
    f.summary = "check that every experiment cell record names its backend and carries the fields it needs (MG-1221)";
    f.schema = clibackend::kFieldsReportSchema;
    f.usage = "--in CELLS.jsonl [--out REPORT.json] [--json]";
    f.valueOptions = {"in", "out"};
    f.run = runFields;
    return {f, backendCheckCommand(), laneSwitchAnnounceCommand(), laneSwitchGuardCommand()};
}

}  // namespace mgevidence
