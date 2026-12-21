// MG-2092: `mg_evidence attempt-ledger append|list` (specs/2092-mg-2092-experiment-runner-mg-evidence-system-create/
// contracts/cli.md). Append-only: the earlier bytes of the ledger are written back unchanged and one line follows.
// Reads and writes only `<run dir>/attempts-ledger.jsonl`; no network, provider, key or credential.
#include "attempt_ledger.h"

#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "run.h"

#include "midigenesis/core/json.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <set>
#include <utility>

namespace mgevidence::ledger {

namespace {

const std::set<std::string> kStatuses = {"started", "ok", "failed", "spend_refusal", "rate_limit", "announced", "not_run"};
const std::set<std::string> kBackends = {"api", "cli", "none"};

[[noreturn]] void usage(const std::string& m) { throw EvidenceError(kExitUsage, "evidence.usage.argument", m); }
[[noreturn]] void damaged(const std::string& m) { throw EvidenceError(kExitRefused, "evidence.attempt_ledger.damaged", m); }

std::string str(const mg::Json& v) { return dumps(v, Form::Compact); }

bool isHex64(const std::string& s) {
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
}

// MG-1325: written only with a claim, so a line without one keeps its earlier bytes.
std::string networkFields(const Event& e) {
    if (e.network.empty()) return {};
    std::string out = ",\"network\":" + str(mg::Json(e.network));
    if (!e.captureSha256.empty()) out += ",\"capture_sha256\":" + str(mg::Json(e.captureSha256));
    return out;
}

}  // namespace

void validate(const Event& e) {
    if (e.stage.empty() || e.stage.size() > 120) usage("--stage must be 1 to 120 characters");
    if (e.cell.empty() || e.cell.size() > 200) usage("--cell must be 1 to 200 characters");
    if (e.attempt < 1 || e.attempt > 99) usage("--attempt must be a whole number from 1 to 99");
    if (!kStatuses.count(e.status))
        usage("--status must be started, ok, failed, spend_refusal, rate_limit, announced or not_run");
    if (!kBackends.count(e.backend)) usage("--backend must be api, cli or none");
    if (e.note.size() > 500) usage("--note must be at most 500 characters");
    for (const std::string* s : {&e.stage, &e.cell, &e.note})
        if (s->find('\n') != std::string::npos || s->find('\r') != std::string::npos) usage("values must be one line");
}

std::string line(const Event& e) {
    return std::string("{\"schema\":") + str(mg::Json(std::string(kEventSchema))) + ",\"stage\":" + str(mg::Json(e.stage)) +
           ",\"cell\":" + str(mg::Json(e.cell)) + ",\"attempt\":" + std::to_string(e.attempt) +
           ",\"status\":" + str(mg::Json(e.status)) + ",\"backend\":" + str(mg::Json(e.backend)) +
           ",\"note\":" + str(mg::Json(e.note)) + ",\"utc\":" + str(mg::Json(e.utc)) + networkFields(e) + "}\n";
}

Ledger read(const fs::path& runDir) {
    Ledger l;
    const fs::path p = runDir / kLedgerName;
    std::error_code ec;
    if (!fs::exists(p, ec)) return l;
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p));
    l.bytes = *bytes;
    if (l.bytes.empty()) return l;
    if (l.bytes.back() != '\n') damaged("the ledger's last line has no line break (a torn write): " + pathToUtf8(p));
    std::size_t start = 0, n = 0;
    while (start < l.bytes.size()) {
        const std::size_t end = l.bytes.find('\n', start);
        const std::string text = l.bytes.substr(start, end - start);
        start = end + 1;
        ++n;
        const auto j = parseJson(text);
        const std::string where = "line " + std::to_string(n) + " of " + pathToUtf8(p);
        if (!j || !j->isObject() || (*j)["schema"].asString() != kEventSchema) damaged(where + " is not a " + kEventSchema + " event");
        const mg::Json& o = *j;
        if (!o["stage"].isString() || !o["cell"].isString() || !o["attempt"].isInt() || !o["status"].isString() ||
            !o["backend"].isString() || !o["note"].isString() || !o["utc"].isString())
            damaged(where + " lacks an event field");
        Event e{o["stage"].asString(), o["cell"].asString(), o["attempt"].asInt(), o["status"].asString(),
                o["backend"].asString(), o["note"].asString(), o["utc"].asString(), {}, {}};
        // MG-1325: a no-network claim is labelled observed (with its capture's hash) or declared; anything else, a bare
        // "none" included, is not a claim this tool writes.
        if (o.asObject().count("network")) {
            e.network = o["network"].isString() ? o["network"].asString() : std::string("?");
            if (o.asObject().count("capture_sha256") && o["capture_sha256"].isString()) e.captureSha256 = o["capture_sha256"].asString();
            const bool observed = e.network == "observed_none" && isHex64(e.captureSha256);
            const bool declared = e.network == "declared_none" && !o.asObject().count("capture_sha256");
            if (!observed && !declared)
                damaged(where + " has a network claim that is neither observed_none with a capture hash nor declared_none");
        } else if (o.asObject().count("capture_sha256")) {
            damaged(where + " has a capture hash without a network claim");
        }
        l.events.push_back(std::move(e));
    }
    return l;
}

namespace {
// The second lowest attempt of `cell` with a spend refusal, or 0 when it halted at most once.
long long secondHalt(const std::vector<Event>& events, const std::string& cell) {
    std::set<long long> halted;
    for (const auto& x : events)
        if (x.cell == cell && x.status == "spend_refusal") halted.insert(x.attempt);
    return halted.size() < 2 ? 0 : *std::next(halted.begin());
}
}  // namespace

std::vector<std::string> doubleHalts(const std::vector<Event>& events) {
    std::vector<std::string> out;
    for (const auto& x : events)
        if (std::find(out.begin(), out.end(), x.cell) == out.end() && secondHalt(events, x.cell) != 0) out.push_back(x.cell);
    return out;
}

void checkAppend(const std::vector<Event>& events, const Event& e) {
    if (const long long second = secondHalt(events, e.cell); second != 0 && e.attempt > second)
        throw EvidenceError(kExitRefused, "evidence.attempt_ledger.double_halt",
                            "cell " + e.cell + " halted on a spend refusal twice (the second at attempt " + std::to_string(second) +
                                "); no further attempt is made: report the double halt");
    long long highest = 0;
    for (const auto& x : events) {
        if (x.cell != e.cell) continue;
        if (x.attempt == e.attempt && x.status == e.status)
            throw EvidenceError(kExitRefused, "evidence.attempt_ledger.duplicate",
                                "cell " + e.cell + " attempt " + std::to_string(e.attempt) + " " + e.status + " is already recorded");
        highest = std::max(highest, x.attempt);
    }
    if (e.attempt < highest)
        throw EvidenceError(kExitRefused, "evidence.attempt_ledger.order",
                            "cell " + e.cell + " already has attempt " + std::to_string(highest) + "; attempt " +
                                std::to_string(e.attempt) + " cannot follow it");
}

void checkCapture(const std::vector<Event>& events, const Event& e, const CaptureNames& names, const fs::path& runDir) {
    for (const auto& x : events)
        if (x.captureSha256 == e.captureSha256 && (x.stage != e.stage || x.cell != e.cell || x.attempt != e.attempt))
            throw EvidenceError(kExitRefused, "evidence.attempt_ledger.capture_used",
                                "this egress capture already backs stage " + x.stage + " cell " + x.cell + " attempt " + std::to_string(x.attempt));
    std::error_code ec;
    const fs::path real = fs::canonical(runDir, ec);
    if (ec) throw EvidenceError(kExitIo, "evidence.io.read", "cannot resolve the run folder " + pathToUtf8(runDir));
    const std::pair<const char*, std::pair<std::string, std::string>> pairs[] = {
        {"run folder", {names.run, pathToUtf8(real.filename())}},
        {"stage", {names.stage, e.stage}},
        {"cell", {names.cell, e.cell}},
        {"attempt", {std::to_string(names.attempt), std::to_string(e.attempt)}}};
    for (const auto& [what, values] : pairs)
        if (values.first != values.second)
            throw EvidenceError(kExitRefused, "evidence.attempt_ledger.capture_mismatch",
                                std::string("the egress capture observed ") + what + " \"" + values.first + "\", but the attempt being recorded has " +
                                    what + " \"" + values.second + "\"");
}

void append(const fs::path& runDir, const Ledger& old, const std::string& newLines) {
    const fs::path p = runDir / kLedgerName;
    if (!atomicWrite(p, old.bytes + newLines)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
}

}  // namespace mgevidence::ledger

namespace mgevidence {

namespace {

fs::path runDirOf(const Args& a) {
    const auto v = a.value("run-dir");
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--run-dir is required");
    const fs::path d = pathFromUtf8(*v);
    std::error_code ec;
    if (!fs::is_directory(d, ec)) throw EvidenceError(kExitIo, "evidence.io.read", "the run folder does not exist: " + *v);
    return d;
}

// MG-1325: --network none [--egress-capture FILE]. The label comes from the capture, never from the operator.
// Returns the attempt the capture names (MG-3800); empty without a capture.
std::optional<ledger::CaptureNames> applyNetworkClaim(const Args& a, ledger::Event& e) {
    const auto net = a.value("network");
    const auto cap = a.value("egress-capture");
    if (!net) {
        if (cap) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--egress-capture needs --network none");
        return std::nullopt;
    }
    if (*net != "none") throw EvidenceError(kExitUsage, "evidence.usage.argument", "--network must be none");
    if (!cap) {
        e.network = "declared_none";
        return std::nullopt;
    }
    auto refuse = [](const std::string& m) { throw EvidenceError(kExitRefused, "evidence.attempt_ledger.capture", m); };
    const auto bytes = readBytes(pathFromUtf8(*cap));
    if (!bytes) refuse("cannot read the egress capture " + *cap);
    const auto j = parseJson(*bytes);
    if (j && j->isObject() && (*j)["schema"].asString() == "mg.evidence.egress_capture/1")
        refuse("the egress capture has version 1, which names no attempt; version 2 is needed");
    if (!j || !j->isObject() || (*j)["schema"].asString() != ledger::kCaptureSchema)
        refuse("the egress capture is not a " + std::string(ledger::kCaptureSchema) + " object");
    ledger::CaptureNames names;
    for (const auto& [k, to] : {std::pair{"run", &names.run}, std::pair{"stage", &names.stage}, std::pair{"cell", &names.cell}}) {
        if (!(*j)[k].isString() || (*j)[k].asString().empty()) refuse(std::string("the egress capture does not name its ") + k);
        *to = (*j)[k].asString();
    }
    if (!(*j)["attempt"].isInt() || (*j)["attempt"].asInt() < 1) refuse("the egress capture does not name its attempt");
    names.attempt = (*j)["attempt"].asInt();
    std::int64_t seen = 0;
    for (const char* k : {"transport_attempts", "network_objects", "host_lookups"}) {
        const mg::Json& v = (*j)[k];
        if (!v.isInt() || v.asInt() < 0) refuse(std::string("the egress capture lacks a whole-number ") + k);
        seen += v.asInt();
    }
    if (seen > 0)
        throw EvidenceError(kExitRefused, "evidence.attempt_ledger.egress_observed",
                            "the egress capture shows network use (" + std::to_string(seen) + " events); the attempt cannot claim no network");
    e.network = "observed_none";
    e.captureSha256 = sha256(*bytes);
    return names;
}

mg::Json eventJson(const ledger::Event& e) {
    auto j = parseJson(ledger::line(e));
    return j ? *j : mg::Json::object();
}

Outcome runAppend(const Args& a) {
    const fs::path dir = runDirOf(a);
    ledger::Event e;
    e.stage = a.value("stage").value_or("");
    e.cell = a.value("cell").value_or("");
    const std::string at = a.value("attempt").value_or("");
    if (at.empty() || at.size() > 2 || at.find_first_not_of("0123456789") != std::string::npos)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--attempt must be a whole number from 1 to 99");
    e.attempt = std::stoll(at);
    e.status = a.value("status").value_or("");
    e.backend = a.value("backend").value_or("none");
    e.note = a.value("note").value_or("");
    e.utc = a.value("now").value_or(run::utcNow());
    ledger::validate(e);
    const auto observed = applyNetworkClaim(a, e);
    const ledger::Ledger old = ledger::read(dir);
    if (observed) ledger::checkCapture(old.events, e, *observed, dir);
    ledger::checkAppend(old.events, e);
    ledger::append(dir, old, ledger::line(e));
    mg::Json r = mg::Json::object();
    r["path"] = pathToUtf8(dir / ledger::kLedgerName);
    r["line"] = static_cast<std::int64_t>(old.events.size() + 1);
    r["event"] = eventJson(e);
    Outcome o = Outcome::ok(r);
    o.text = "attempt-ledger: line " + std::to_string(old.events.size() + 1) + " cell=" + e.cell + " attempt=" +
             std::to_string(e.attempt) + " status=" + e.status + "\n";
    return o;
}

Outcome runList(const Args& a) {
    const fs::path dir = runDirOf(a);
    const ledger::Ledger l = ledger::read(dir);
    mg::Json r = mg::Json::object();
    mg::JsonArray events;
    std::string text;
    for (const auto& e : l.events) {
        events.push_back(eventJson(e));
        text += e.stage + "\t" + e.cell + "\t" + std::to_string(e.attempt) + "\t" + e.status + "\t" + e.backend + "\t" + e.utc + "\n";
    }
    r["path"] = pathToUtf8(dir / ledger::kLedgerName);
    r["events"] = mg::Json(std::move(events));
    r["count"] = static_cast<std::int64_t>(l.events.size());
    mg::JsonArray halts;  // MG-1325: reported, never retried
    for (const auto& c : ledger::doubleHalts(l.events)) {
        halts.push_back(mg::Json(c));
        text += "double halt: " + c + "\n";
    }
    r["double_halts"] = mg::Json(std::move(halts));
    Outcome o = Outcome::ok(r);
    o.text = text;
    return o;
}

}  // namespace

Command attemptLedgerAppendCommand() {
    Command c;
    c.name = "attempt-ledger append";
    c.summary = "append one attempt event to a stage's append-only attempt ledger (MG-2092)";
    c.schema = "mg.evidence.attempt_ledger/1";
    c.usage = "--run-dir DIR --stage S --cell C --attempt N --status STATUS [--backend api|cli|none] [--note TEXT] [--now UTC] "
              "[--network none [--egress-capture FILE]] [--json]";
    c.valueOptions = {"run-dir", "stage", "cell", "attempt", "status", "backend", "note", "now", "network", "egress-capture"};
    c.run = runAppend;
    return c;
}

Command attemptLedgerListCommand() {
    Command c;
    c.name = "attempt-ledger list";
    c.summary = "list a stage's attempt ledger in file order (MG-2092)";
    c.schema = "mg.evidence.attempt_ledger/1";
    c.usage = "--run-dir DIR [--json]";
    c.valueOptions = {"run-dir"};
    c.run = runList;
    return c;
}

}  // namespace mgevidence
