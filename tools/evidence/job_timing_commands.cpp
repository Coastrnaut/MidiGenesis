// MG-1326 (contract: specs/1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres/contracts/
// job-timing.md): `mg_evidence job-timing record | check | show`. record builds one timing record from a marks file,
// checks it and appends it whole (or not at all) to <run>/job-timing.jsonl; check gives a read-only verdict per line;
// show prints the operator's table, where a refused record shows its reason and no numbers. Offline: no program start,
// no network, no environment variable or credential read.
#include "canonjson.h"
#include "cli.h"
#include "files.h"
#include "job_timing.h"
#include "refusals.h"

#include <string>
#include <system_error>
#include <vector>

namespace mgevidence {

namespace {

inline constexpr const char* kJobTimingShowSchema = "mg.evidence.job_timing_show/1";

[[noreturn]] void inputError(const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.job_timing.input", message);
}

std::string required(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage", std::string("--") + name + " is required");
    return *v;
}

fs::path checkedPath(const std::string& given, const std::string& position) {
    const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
    const fs::path p = fs::absolute(pathFromUtf8(given)).lexically_normal();
    if (auto r = refusedPath(p, base, position)) throw EvidenceError(kExitRefused, r->code, r->message);
    return p;
}

struct Line {
    std::size_t number = 0;
    std::string text;
};

// The lines of a JSONL file with their 1-based numbers; the empty piece after the last line break is not a line.
std::vector<Line> jsonlLines(const std::string& bytes) {
    std::vector<Line> out;
    std::size_t start = 0, n = 0;
    while (start < bytes.size()) {
        std::size_t end = bytes.find('\n', start);
        if (end == std::string::npos) end = bytes.size();
        std::string text = bytes.substr(start, end - start);
        if (!text.empty() && text.back() == '\r') text.pop_back();
        out.push_back({++n, std::move(text)});
        start = end + 1;
    }
    return out;
}

struct Verdict {
    std::size_t line = 0;
    mg::Json record;  // null when the line is not JSON
    std::string reason;  // "" when ok
};

std::vector<Verdict> verdicts(const std::string& bytes) {
    std::vector<Verdict> out;
    for (const auto& l : jsonlLines(bytes)) {
        Verdict v;
        v.line = l.number;
        const auto parsed = parseJson(l.text);
        if (!parsed) {
            v.reason = "malformed";
        } else {
            v.record = *parsed;
            v.reason = checkTiming(v.record);
        }
        out.push_back(std::move(v));
    }
    return out;
}

std::string pad(const std::string& s, std::size_t width) {
    return s.size() < width ? s + std::string(width - s.size(), ' ') : s + " ";
}

std::string cell(const mg::Json& v) { return v.isInt() ? std::to_string(v.asInt()) : std::string("-"); }

std::string jobOf(const mg::Json& r) {
    return r.isObject() && r["job"].isString() && !r["job"].asString().empty() ? r["job"].asString() : std::string("-");
}

std::string attemptOf(const mg::Json& r) { return r.isObject() ? cell(r["attempt"]) : std::string("-"); }

Command recordCommand() {
    Command c;
    c.name = "job-timing record";
    c.summary = "MG-1326: build one job timing record from a marks file, check it and append it to <run>/job-timing.jsonl";
    c.schema = kJobTimingSchema;
    c.usage = "--marks FILE --run DIR [--json]";
    c.valueOptions = {"marks", "run"};
    c.run = [](const Args& a) {
        const fs::path marks = checkedPath(required(a, "marks"), "--marks");
        const fs::path run = checkedPath(required(a, "run"), "--run");
        const auto text = readBytes(marks);
        if (!text) inputError("cannot read the marks file");
        std::error_code ec;
        if (!fs::is_directory(run, ec)) inputError("the run folder does not exist");

        mg::Json rec;
        try {
            rec = buildRecord(*text);
        } catch (const JobTimingRefused& e) {
            throw EvidenceError(kExitValidation, "evidence.job_timing." + e.reason,
                                std::string("the timing record is refused: ") + e.what() + "; nothing was written");
        } catch (const JobTimingMalformed& e) {
            throw EvidenceError(kExitValidation, "evidence.job_timing.malformed",
                                std::string("the marks file is malformed: ") + e.what() + "; nothing was written");
        }
        const std::string reason = checkTiming(rec);
        if (!reason.empty())
            throw EvidenceError(kExitValidation, "evidence.job_timing." + reason,
                                "the timing record is refused: " + reason + "; nothing was written");

        const fs::path file = run / kJobTimingFile;
        std::string existing;
        if (fs::exists(file, ec)) {
            const auto bytes = readBytes(file);
            if (!bytes) inputError("cannot read the existing job-timing.jsonl");
            existing = *bytes;
        }
        for (const auto& l : jsonlLines(existing)) {
            const auto old = parseJson(l.text);
            if (old && old->isObject() && (*old)["job"] == rec["job"] && (*old)["attempt"] == rec["attempt"])
                throw EvidenceError(kExitValidation, "evidence.job_timing.duplicate",
                                    "job " + rec["job"].asString() + " attempt " + std::to_string(rec["attempt"].asInt()) +
                                        " is already recorded (line " + std::to_string(l.number) + "); nothing was written");
        }
        if (!existing.empty() && existing.back() != '\n') existing += '\n';
        // The whole file is replaced in one rename, so the new line is either all there or not there.
        if (!atomicWrite(file, existing + dumps(rec, Form::Compact) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write job-timing.jsonl; nothing was written");

        Outcome o = Outcome::ok(rec);
        o.text = "job timing: " + rec["job"].asString() + " attempt " + std::to_string(rec["attempt"].asInt()) +
                 " recorded (" + rec["provider_source"].asString() + ")\n";
        return o;
    };
    return c;
}

Command checkCommand() {
    Command c;
    c.name = "job-timing check";
    c.summary = "MG-1326: check every job timing record of a job-timing.jsonl (read-only): ok or the refusal reason per line";
    c.schema = kJobTimingCheckSchema;
    c.usage = "--file FILE [--json]";
    c.valueOptions = {"file"};
    c.run = [](const Args& a) {
        const fs::path file = checkedPath(required(a, "file"), "--file");
        const auto bytes = readBytes(file);
        if (!bytes) inputError("cannot read the timing file");
        mg::Json lines = mg::Json::array();
        std::int64_t ok = 0, refused = 0;
        std::string text;
        for (const auto& v : verdicts(*bytes)) {
            mg::Json row = mg::Json::object();
            row["line"] = static_cast<std::int64_t>(v.line);
            row["job"] = v.record.isObject() && v.record["job"].isString() ? v.record["job"] : mg::Json(nullptr);
            row["attempt"] = v.record.isObject() && v.record["attempt"].isInt() ? v.record["attempt"] : mg::Json(nullptr);
            row["verdict"] = v.reason.empty() ? std::string("ok") : v.reason;
            lines.push(row);
            if (v.reason.empty()) ++ok;
            else ++refused;
            text += std::to_string(v.line) + ": " + (v.reason.empty() ? std::string("ok") : v.reason) + "\n";
        }
        text += "job timing check: " + std::to_string(ok) + " ok, " + std::to_string(refused) + " refused\n";
        mg::Json r = mg::Json::object();
        r["schema"] = kJobTimingCheckSchema;
        r["lines"] = lines;
        r["ok"] = ok;
        r["refused"] = refused;
        Outcome o = Outcome::ok(r);
        o.exit = refused > 0 ? kExitValidation : kExitOk;
        o.text = text;
        return o;
    };
    return c;
}

Command showCommand() {
    Command c;
    c.name = "job-timing show";
    c.summary = "MG-1326: show queue, provider, write and other time per job attempt; unknown values as -, refused records without numbers";
    c.schema = kJobTimingShowSchema;
    c.usage = "--file FILE|RUN-DIR";
    c.valueOptions = {"file"};
    c.run = [](const Args& a) {
        fs::path file = checkedPath(required(a, "file"), "--file");
        std::error_code ec;
        if (fs::is_directory(file, ec)) file /= kJobTimingFile;
        mg::Json r = mg::Json::object();
        r["schema"] = kJobTimingShowSchema;
        if (!fs::exists(file, ec)) {  // an older run without timing: said so, never shown as 0
            r["status"] = "not_recorded";
            r["rows"] = mg::Json::array();
            Outcome o = Outcome::ok(r);
            o.text = "timing: not_recorded\n";
            return o;
        }
        const auto bytes = readBytes(file);
        if (!bytes) inputError("cannot read the timing file");

        std::string text = pad("job", 11) + pad("attempt", 9) + pad("job_ms", 8) + pad("queue", 7) + pad("provider", 10) +
                           pad("busy", 6) + pad("write", 7) + pad("other", 7) + pad("source", 16) + "mock\n";
        std::int64_t sumJob = 0, sumQueue = 0, sumSpan = 0, sumBusy = 0, sumWrite = 0, sumOther = 0;
        std::int64_t unknownProvider = 0, unknownWrite = 0, mockRows = 0, refusedRows = 0;
        mg::Json rows = mg::Json::array();
        for (const auto& v : verdicts(*bytes)) {
            mg::Json row = mg::Json::object();
            row["line"] = static_cast<std::int64_t>(v.line);
            row["job"] = jobOf(v.record);
            row["attempt"] = attemptOf(v.record);
            if (!v.reason.empty()) {  // a refused record is never shown as numbers
                ++refusedRows;
                row["refused"] = v.reason;
                rows.push(row);
                text += pad(jobOf(v.record), 11) + pad(attemptOf(v.record), 9) + pad("-", 8) + "refused: " + v.reason + "\n";
                continue;
            }
            const mg::Json& x = v.record;
            const bool mock = x["provider_mock"].asBool(false);
            row["record"] = x;
            rows.push(row);
            text += pad(jobOf(x), 11) + pad(attemptOf(x), 9) + pad(cell(x["job_ms"]), 8) + pad(cell(x["queue_ms"]), 7) +
                    pad(cell(x["provider_span_ms"]), 10) + pad(cell(x["provider_busy_ms"]), 6) + pad(cell(x["write_ms"]), 7) +
                    pad(cell(x["other_ms"]), 7) + pad(x["provider_source"].asString(), 16) + (mock ? "yes" : "no") + "\n";
            if (mock) {  // mock calls are never presented as real latency
                ++mockRows;
                continue;
            }
            sumJob += x["job_ms"].asInt();
            sumQueue += x["queue_ms"].asInt();
            sumOther += x["other_ms"].asInt();
            if (x["provider_span_ms"].isInt()) sumSpan += x["provider_span_ms"].asInt();
            else if (x["provider_source"].asString() != "none_sent") ++unknownProvider;
            if (x["provider_busy_ms"].isInt()) sumBusy += x["provider_busy_ms"].asInt();
            if (x["write_ms"].isInt()) sumWrite += x["write_ms"].asInt();
            else ++unknownWrite;
        }
        text += pad("total (measured)", 20) + pad(std::to_string(sumJob), 8) + pad(std::to_string(sumQueue), 7) +
                pad(std::to_string(sumSpan), 10) + pad(std::to_string(sumBusy), 6) + pad(std::to_string(sumWrite), 7) +
                pad(std::to_string(sumOther), 7) + "unknown rows: " + std::to_string(unknownProvider) + " provider";
        if (unknownWrite > 0) text += ", " + std::to_string(unknownWrite) + " write";
        if (mockRows > 0) text += "; mock rows not counted: " + std::to_string(mockRows);
        text += "\n";
        r["status"] = "recorded";
        r["rows"] = rows;
        mg::Json totals = mg::Json::object();
        totals["job_ms"] = sumJob;
        totals["queue_ms"] = sumQueue;
        totals["provider_span_ms"] = sumSpan;
        totals["provider_busy_ms"] = sumBusy;
        totals["write_ms"] = sumWrite;
        totals["other_ms"] = sumOther;
        totals["unknown_provider_rows"] = unknownProvider;
        totals["unknown_write_rows"] = unknownWrite;
        totals["mock_rows"] = mockRows;
        totals["refused_rows"] = refusedRows;
        r["totals_measured"] = totals;
        Outcome o = Outcome::ok(r);
        o.text = text;
        return o;
    };
    return c;
}

}  // namespace

std::vector<Command> jobTimingCommands() {
    std::vector<Command> all;
    all.push_back(recordCommand());
    all.push_back(checkCommand());
    all.push_back(showCommand());
    return all;
}

}  // namespace mgevidence
