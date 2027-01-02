// MG-1833 (CAP-0328 part 2, specs/1833-mg-1833-song-workspace-operator-guard-part-2/contracts/provenance-check.md):
// `mg_evidence provenance-check --attempts ATTEMPTS.jsonl --plan PLAN.json --registration REG.json
// [--attempt-records RECORDS.jsonl] [--wire-log WIRE.jsonl] --out REPORT.json`. After a run, it compares
//   1. the run's recorded calls (attempts.jsonl lines with "kind": "call") with the frozen plan's steps: the count, the
//      order, every command line (built as the operator builds it: program, "studio", args; op_verbs.cpp planSteps) and
//      each recorded exit against the step's expected exits;
//   2. the timeout on each recorded command line (`--timeout N` or `--timeout=N`) with the registration's timeout_s;
//      a line without a timeout, or with two different values, is a mismatch;
//   3. each call's requested model, served models and effort with the registration. They come from the per-attempt
//      records (`attempt_id` and `context` with model_requested, model_served as a list, effort: the names kit fidelity
//      reads), each joined to a wire line of the same attempt_id or request_id (kit or studio wire log; `announce` lines
//      skipped). A legacy paid-lane wire log (lines with `event`) gives the requested model as the dispatch line's `model`
//      and the served model as the result line's `response_model`, joined by `id`; it has no effort. No wire log carries
//      model or effort fields (research, 2026-12-23).
// A call that failed has no served model: an attempt record with an empty `model_served` list, or a legacy call whose result
// line is missing or names no model. It is a mismatch of its own (`call_failed`); every other call is still compared.
// Any mismatch, no wire log, or a rule without a source (listed as not checked) gives `not_run` / `provenance_mismatch` (report written, exit 5); otherwise `pass`
// (exit 0). A malformed or unreadable input is refused (exit 7, evidence.provenance.input) and no report is written.
// Read-only: it reads its inputs, writes only --out, starts no program, opens no connection, reads no environment
// variable or credential, and never prints a secret-like value (shown as "<secret-like value>").
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"
#include "secret.h"

#include "midigenesis/core/json.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kReportSchema = "mg.evidence.provenance/1";
constexpr const char* kSecretShown = "<secret-like value>";

[[noreturn]] void badInput(const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.provenance.input", message);
}

struct Call {  // one recorded call
    std::string program, config;
    std::vector<std::string> argv;  // program, "studio", args...
    std::int64_t exit = 0;
};
struct Step {  // one frozen plan step
    std::vector<std::string> argv;
    std::optional<std::string> config;
    std::vector<std::int64_t> expectedExit;
};
struct Registration {
    std::string modelRequested, modelPinned, effort;
    std::int64_t timeoutS = 0;
};
struct ModelCall {  // one call's models and effort, from an attempt record or a legacy wire log
    std::string id, modelRequested;
    std::vector<std::string> modelServed;  // empty: the call failed
    std::optional<std::string> effort;     // absent in a legacy wire log
    std::string failure = "no result line";  // what a failed call lacks
};
struct Wire {
    std::set<std::string> ids;      // attempt_id / request_id of every kit or studio call line
    std::vector<ModelCall> legacy;  // dispatch/result pairs of a legacy paid-lane wire log
    std::size_t lines = 0;          // call lines (announce lines not counted)
};

// ---- reading (every defect is a typed refusal, before any comparison) ----

std::string readInput(const std::string& path, const std::string& option) {
    const fs::path base = fs::absolute(pathFromUtf8(".")).lexically_normal();
    const fs::path p = fs::absolute(pathFromUtf8(path)).lexically_normal();
    if (auto r = refusedPath(p, base, "--" + option)) throw EvidenceError(kExitRefused, r->code, r->message);
    const auto bytes = readBytes(p);
    if (!bytes) badInput("cannot read the --" + option + " file");
    return *bytes;
}

// Non-blank lines of a JSONL file, each parsed as a JSON object.
std::vector<mg::Json> jsonLines(const std::string& bytes, const std::string& what) {
    std::vector<mg::Json> out;
    std::size_t start = 0, lineNo = 0;
    while (start <= bytes.size()) {
        std::size_t end = bytes.find('\n', start);
        if (end == std::string::npos) end = bytes.size();
        std::string line = bytes.substr(start, end - start);
        start = end + 1;
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;
        auto parsed = mg::Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) badInput(what + " line " + std::to_string(lineNo) + " is not a JSON object");
        out.push_back(parsed.value());
    }
    return out;
}

std::string text(const mg::Json& o, const char* key, const std::string& where) {
    if (!o.contains(key) || !o[key].isString() || o[key].asString().empty())
        badInput(where + ": `" + key + "` must be non-empty text");
    return o[key].asString();
}

std::vector<std::string> textList(const mg::Json& o, const char* key, const std::string& where) {
    if (!o.contains(key) || !o[key].isArray()) badInput(where + ": `" + key + "` must be a list of text");
    std::vector<std::string> out;
    for (const auto& v : o[key].asArray()) {
        if (!v.isString()) badInput(where + ": `" + key + "` must be a list of text");
        out.push_back(v.asString());
    }
    return out;
}

std::vector<Call> readCalls(const std::string& bytes) {
    std::vector<Call> calls;
    std::size_t i = 0;
    for (const auto& rec : jsonLines(bytes, "attempts")) {
        ++i;
        if (rec["kind"].asString() != "call") continue;  // only the operator's call records
        const std::string where = "attempts record " + std::to_string(i);
        Call c;
        c.program = text(rec, "program", where);
        if (!rec.contains("config") || !rec["config"].isString()) badInput(where + ": `config` must be text");
        c.config = rec["config"].asString();
        if (!rec.contains("exit") || !rec["exit"].isInt()) badInput(where + ": `exit` must be an integer");
        c.exit = rec["exit"].asInt();
        c.argv = {c.program, "studio"};
        for (auto& a : textList(rec, "args", where)) c.argv.push_back(std::move(a));
        calls.push_back(std::move(c));
    }
    return calls;
}

std::vector<Step> readPlan(const std::string& bytes) {
    auto parsed = mg::Json::parse(bytes);
    if (!parsed.ok() || !parsed.value().isObject()) badInput("the plan is not a JSON object");
    const mg::Json& p = parsed.value();
    if (!p["steps"].isArray()) badInput("the plan has no `steps` list");
    std::vector<Step> steps;
    std::size_t i = 0;
    for (const auto& s : p["steps"].asArray()) {
        const std::string where = "plan step " + std::to_string(++i);
        if (!s.isObject()) badInput(where + " is not an object");
        Step st;
        st.argv = textList(s, "argv", where);
        if (st.argv.empty()) badInput(where + ": `argv` is empty");
        if (s.contains("config")) {
            if (!s["config"].isString()) badInput(where + ": `config` must be text");
            st.config = s["config"].asString();
        }
        if (!s["expected_exit"].isArray() || s["expected_exit"].asArray().empty())
            badInput(where + ": `expected_exit` must be a non-empty list of integers");
        for (const auto& e : s["expected_exit"].asArray()) {
            if (!e.isInt()) badInput(where + ": `expected_exit` must be a non-empty list of integers");
            st.expectedExit.push_back(e.asInt());
        }
        steps.push_back(std::move(st));
    }
    return steps;
}

Registration readRegistration(const std::string& bytes) {
    auto parsed = mg::Json::parse(bytes);
    if (!parsed.ok() || !parsed.value().isObject()) badInput("the registration is not a JSON object");
    const mg::Json& r = parsed.value();
    Registration reg;
    reg.modelRequested = text(r, "model_requested", "registration");
    reg.modelPinned = text(r, "model_pinned", "registration");
    reg.effort = text(r, "effort", "registration");
    if (!r["timeout_s"].isInt() || r["timeout_s"].asInt() <= 0) badInput("registration: `timeout_s` must be a positive integer");
    reg.timeoutS = r["timeout_s"].asInt();
    return reg;
}

// Per-attempt records: every line names its attempt and holds the models and effort in its context.
std::vector<ModelCall> readAttemptRecords(const std::string& bytes) {
    std::vector<ModelCall> calls;
    std::size_t i = 0;
    for (const auto& r : jsonLines(bytes, "attempt records")) {
        ++i;
        const std::string where = "attempt record " + std::to_string(i);
        ModelCall m;
        m.id = text(r, "attempt_id", where);
        const mg::Json& ctx = r["context"];
        if (!ctx.isObject()) badInput(where + ": `context` must be an object");
        m.modelRequested = text(ctx, "model_requested", where + " context");
        if (!ctx["model_served"].isArray()) badInput(where + ": context `model_served` must be a list (empty for a failed call)");
        m.failure = "no served model";
        for (const auto& s : ctx["model_served"].asArray()) {
            if (!s.isString()) badInput(where + ": context `model_served` must hold text");
            m.modelServed.push_back(s.asString());
        }
        m.effort = text(ctx, "effort", where + " context");
        calls.push_back(std::move(m));
    }
    return calls;
}

std::string idText(const mg::Json& v, const std::string& where) {
    if (v.isString()) return v.asString();
    if (v.isInt()) return std::to_string(v.asInt());
    badInput(where + ": `id` must be text or an integer");
}

// A kit or studio wire log (ids only; no model or effort field) or a legacy paid-lane wire log (event lines).
Wire readWire(const std::string& bytes) {
    Wire wire;
    std::vector<std::string> order;
    std::map<std::string, ModelCall> legacy;
    std::size_t i = 0;
    for (const auto& w : jsonLines(bytes, "wire log")) {
        ++i;
        if (w.contains("announce")) continue;  // key announcements, not calls (kit fidelity reader)
        const std::string where = "wire log line " + std::to_string(i);
        if (w.contains("event")) {  // legacy paid-lane wire log (src/analysis/corpus.cpp)
            const std::string ev = text(w, "event", where);
            if (ev != "dispatch" && ev != "result") continue;  // other events carry no model
            const std::string id = idText(w["id"], where);
            if (!legacy.count(id)) order.push_back(id);
            ModelCall& m = legacy[id];
            m.id = id;
            if (ev == "dispatch") m.modelRequested = text(w, "model", where);
            else {
                m.failure = "no served model";
                const mg::Json& served = w["response_model"];
                if (!served.isNull() && !served.isString()) badInput(where + ": `response_model` must be text");
                if (served.isString() && !served.asString().empty()) m.modelServed = {served.asString()};
            }
            ++wire.lines;
            continue;
        }
        if (w["attempt_id"].isString()) wire.ids.insert(w["attempt_id"].asString());
        else if (w["request_id"].isString()) wire.ids.insert(w["request_id"].asString());
        else badInput(where + ": a call line needs `attempt_id` or `request_id`");
        ++wire.lines;
    }
    for (const auto& id : order) {
        const ModelCall& m = legacy[id];
        if (m.modelRequested.empty()) badInput("wire log call " + id + " needs a dispatch line with `model`");
        wire.legacy.push_back(m);
    }
    return wire;
}

// ---- secret-like values are never shown ----

bool secretValue(const std::string& v) { return secretLike({v}).has_value() || secretLikeText(v); }

std::vector<std::string> shownArgv(const std::vector<std::string>& argv) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < argv.size(); ++i) {
        bool hide = secretValue(argv[i]);
        if (!hide && i > 0) hide = secretLike({argv[i - 1], argv[i]}) == std::optional<std::size_t>(1);  // --x-key VALUE
        out.push_back(hide ? kSecretShown : argv[i]);
    }
    return out;
}

std::string shown(const std::string& v) { return secretValue(v) ? kSecretShown : v; }

std::string joined(const std::vector<std::string>& words, const char* sep = " ") {
    std::string s;
    for (std::size_t i = 0; i < words.size(); ++i) s += (i ? sep : "") + words[i];
    return s;
}

// The timeout values on one command line, in order of appearance.
std::vector<std::string> timeoutsOf(const std::vector<std::string>& argv) {
    std::vector<std::string> values;
    for (std::size_t i = 0; i < argv.size(); ++i) {
        if (argv[i] == "--timeout") values.push_back(i + 1 < argv.size() ? argv[i + 1] : "");
        else if (argv[i].rfind("--timeout=", 0) == 0) values.push_back(argv[i].substr(10));
    }
    return values;
}

Outcome runCheck(const Args& a) {
    const auto attemptsPath = a.value("attempts"), planPath = a.value("plan"), regPath = a.value("registration"),
               outPath = a.value("out"), wirePath = a.value("wire-log"), recordsPath = a.value("attempt-records");
    if (!attemptsPath || !planPath || !regPath || !outPath)
        throw EvidenceError(kExitUsage, "evidence.usage.argument",
                            "--attempts FILE, --plan FILE, --registration FILE and --out FILE are required");
    const fs::path outAbs = fs::absolute(pathFromUtf8(*outPath)).lexically_normal();
    if (auto r = refusedPath(outAbs, fs::absolute(pathFromUtf8(".")).lexically_normal(), "--out"))
        throw EvidenceError(kExitRefused, r->code, r->message);
    for (const auto& in : {attemptsPath, planPath, regPath, wirePath, recordsPath})
        if (in && fs::absolute(pathFromUtf8(*in)).lexically_normal() == outAbs)
            badInput("--out names one of the inputs; the check never writes over a record");

    const std::vector<Call> calls = readCalls(readInput(*attemptsPath, "attempts"));
    const std::vector<Step> steps = readPlan(readInput(*planPath, "plan"));
    const Registration reg = readRegistration(readInput(*regPath, "registration"));
    std::optional<Wire> wire;
    if (wirePath) wire = readWire(readInput(*wirePath, "wire-log"));
    std::optional<std::vector<ModelCall>> records;
    if (recordsPath) records = readAttemptRecords(readInput(*recordsPath, "attempt-records"));

    mg::JsonArray mismatches;
    auto add = [&](const std::string& kind, const char* key, mg::Json at, const std::string& expected,
                   const std::string& found) {
        mg::JsonObject m;
        m["kind"] = kind;
        if (key) m[key] = std::move(at);
        m["expected"] = expected;
        m["found"] = found;
        mismatches.emplace_back(std::move(m));
    };

    // 1. count, order, command lines and exits against the frozen plan
    if (calls.size() != steps.size())
        add("count", nullptr, mg::Json(), std::to_string(steps.size()) + " planned calls",
            std::to_string(calls.size()) + " recorded calls");
    const std::size_t paired = std::min(calls.size(), steps.size());
    bool reordered = false;
    if (calls.size() == steps.size()) {
        std::vector<std::string> rec, plan;
        for (const auto& c : calls) rec.push_back(joined(c.argv, "\x1f"));
        for (const auto& s : steps) plan.push_back(joined(s.argv, "\x1f"));
        if (rec != plan) {
            std::vector<std::string> recSorted = rec, planSorted = plan;
            std::sort(recSorted.begin(), recSorted.end());
            std::sort(planSorted.begin(), planSorted.end());
            reordered = recSorted == planSorted;  // the same command lines in other positions
        }
        if (reordered)
            for (std::size_t i = 0; i < paired; ++i)
                if (rec[i] != plan[i])
                    add("order", "step", mg::Json(static_cast<std::int64_t>(i + 1)), joined(shownArgv(steps[i].argv)),
                        joined(shownArgv(calls[i].argv)));
    }
    for (std::size_t i = 0; i < paired; ++i) {
        const Call& c = calls[i];
        const Step& s = steps[i];
        const mg::Json step(static_cast<std::int64_t>(i + 1));
        if (!reordered && c.argv != s.argv) {
            const auto ep = shownArgv(s.argv), fp = shownArgv(c.argv);
            std::size_t k = 0;
            while (k < ep.size() && k < fp.size() && s.argv[k] == c.argv[k]) ++k;
            add("argv", "step", step, k < ep.size() ? "argv[" + std::to_string(k) + "] " + ep[k] : "argv[" + std::to_string(k) + "] (none)",
                k < fp.size() ? "argv[" + std::to_string(k) + "] " + fp[k] : "argv[" + std::to_string(k) + "] (none)");
        }
        if (s.config && *s.config != c.config) add("argv", "step", step, "config " + shown(*s.config), "config " + shown(c.config));
        if (std::find(s.expectedExit.begin(), s.expectedExit.end(), c.exit) == s.expectedExit.end()) {
            std::vector<std::string> ex;
            for (auto e : s.expectedExit) ex.push_back(std::to_string(e));
            add("exit", "step", step, joined(ex, ","), std::to_string(c.exit));
        }
    }

    // 2. the timeout on every recorded command line against the registration
    const std::string wantTimeout = std::to_string(reg.timeoutS);
    for (std::size_t i = 0; i < calls.size(); ++i) {
        const auto values = timeoutsOf(calls[i].argv);
        const std::set<std::string> distinct(values.begin(), values.end());
        const mg::Json step(static_cast<std::int64_t>(i + 1));
        if (values.empty()) add("timeout", "step", step, wantTimeout, "(none)");
        else if (distinct.size() > 1) {
            std::vector<std::string> shownValues;
            for (const auto& v : values) shownValues.push_back(shown(v));
            add("timeout", "step", step, wantTimeout, joined(shownValues, ","));
        } else if (*distinct.begin() != wantTimeout) add("timeout", "step", step, wantTimeout, shown(*distinct.begin()));
    }

    // 3. every call's models and effort against the registration. Sources: the attempt records (joined to the wire
    // log), else a legacy wire log's dispatch/result lines (no effort). A rule without a source is never a pass.
    mg::JsonArray notChecked;
    std::size_t failedCalls = 0;
    const bool fromRecords = records && !records->empty();
    const std::vector<ModelCall>* modelCalls = nullptr;
    if (fromRecords) modelCalls = &*records;
    else if (wire && !wire->legacy.empty()) modelCalls = &wire->legacy;
    if (!wire || wire->lines == 0) notChecked.emplace_back("wire_log");
    if (!modelCalls) {
        for (const char* rule : {"model_requested", "model_served", "effort"}) notChecked.emplace_back(rule);
    } else {
        bool effortSeen = false, servedSeen = false;
        for (const auto& m : *modelCalls) {
            const mg::Json call(shown(m.id));
            servedSeen = servedSeen || !m.modelServed.empty();
            if (m.modelServed.empty()) {
                ++failedCalls;
                add("call_failed", "call", call, "an answer", m.failure);
            }
            if (m.modelRequested != reg.modelRequested)
                add("model_requested", "call", call, shown(reg.modelRequested), shown(m.modelRequested));
            for (const auto& served : m.modelServed)
                if (served != reg.modelPinned) add("model_served", "call", call, shown(reg.modelPinned), shown(served));
            if (m.effort) {
                effortSeen = true;
                if (*m.effort != reg.effort) add("effort", "call", call, shown(reg.effort), shown(*m.effort));
            }
            if (fromRecords && wire && wire->lines > 0 && !wire->ids.count(m.id))
                add("wire_missing", "call", call, "a wire line of this attempt", "none");
        }
        if (!servedSeen) notChecked.emplace_back("model_served");
        if (!effortSeen) notChecked.emplace_back("effort");
    }

    const bool pass = mismatches.empty() && notChecked.empty();
    const std::size_t nMismatches = mismatches.size(), nNotChecked = notChecked.size();
    mg::Json counts = mg::Json::object();
    counts["recorded"] = static_cast<std::int64_t>(calls.size());
    counts["planned"] = static_cast<std::int64_t>(steps.size());
    counts["wire_calls"] = wire ? mg::Json(static_cast<std::int64_t>(wire->lines)) : mg::Json();
    counts["model_calls"] = static_cast<std::int64_t>(modelCalls ? modelCalls->size() : 0);
    counts["failed_calls"] = static_cast<std::int64_t>(failedCalls);
    mg::Json report = mg::Json::object();
    report["schema"] = kReportSchema;
    report["verdict"] = pass ? "pass" : "not_run";
    report["reason"] = pass ? mg::Json() : mg::Json("provenance_mismatch");
    report["counts"] = counts;
    report["not_checked"] = mg::Json(std::move(notChecked));
    report["mismatches"] = mg::Json(std::move(mismatches));
    const std::string doc = dumps(report, Form::Pretty);
    if (!atomicWrite(outAbs, doc)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the --out report");
    if (!pass)
        throw EvidenceError(kExitValidation, "evidence.provenance.provenance_mismatch",
                            "not_run provenance_mismatch: " + std::to_string(nMismatches) + " mismatch(es), " +
                                std::to_string(nNotChecked) + " rule(s) not checked; see the --out report");
    mg::Json result = mg::Json::object();
    result["verdict"] = "pass";
    result["counts"] = counts;
    result["report_sha256"] = sha256(doc);
    Outcome o = Outcome::ok(result);
    o.text = "provenance-check: pass recorded=" + std::to_string(calls.size()) + " planned=" + std::to_string(steps.size()) +
             " wire_calls=" + std::to_string(wire->lines) + "\n";
    return o;
}

}  // namespace

Command provenanceCheckCommand() {
    Command c;
    c.name = "provenance-check";
    c.summary = "MG-1833: after a run, compare its calls with the frozen plan and its models, effort and timeout with the "
                "registration; any mismatch marks it not_run provenance_mismatch (read-only)";
    c.schema = kReportSchema;
    c.usage = "--attempts ATTEMPTS.jsonl --plan PLAN.json --registration REG.json [--attempt-records RECORDS.jsonl] "
              "[--wire-log WIRE.jsonl] --out REPORT.json [--json]";
    c.valueOptions = {"attempts", "plan", "registration", "attempt-records", "wire-log", "out"};
    c.run = runCheck;
    return c;
}

}  // namespace mgevidence
