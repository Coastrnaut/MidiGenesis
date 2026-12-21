// MG-1220: `mg_evidence lane-switch announce` and `mg_evidence lane-switch guard`
// (specs/1220-mg-1220-lane-backend-switch/contracts/lane-switch.md).
// Owner rulings (PM relay 17:40 EST 2026-12-11): Q4 a lane switches to the Claude Code CLI only when its protocol names
// the switch in advance, the switch is announced and logged, and the refused cell reruns as attempt 2 of the same cell;
// Q3 a CLI lane stops at weekly usage +5 points or 85%; Q2 the CLI runs only for explicit CLI lanes or an announced switch.
// A 429 rate limit never switches (CLAUDE.md "Paid key switching").
// The step never launches the rerun: it writes the attempt-2 specification whose `rerun_args` the lane driver appends to
// its mg_real_run call (MG-1215 `--backend cli`, not yet built: the documented seam). It reads only the files named on
// the command line; it starts no program, reads no environment variable or credential file and uses no network (Q6).
// Exit codes: 0 pass, 2 usage, 3 unreadable input, 7 refused with nothing written.
#include "cli_backend.h"

#include "attempt_ledger.h"

#include "canonjson.h"
#include "commands.h"
#include "files.h"
#include "run.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kCellSchema = "mg.evidence.lane_cell/1";
constexpr const char* kMarkerName = "backend-switched.txt";

[[noreturn]] void refuse(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "lane_switch." + code, message);
}

std::string need(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--" + name + " is required");
    return *v;
}

std::string readIn(const std::string& path) {
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + path);
    return *bytes;
}

void writeOut(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!atomicWrite(p, text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + p.generic_string());
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (const char c : text) {
        if (c == '\n') {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string trimmed(const std::string& s) {
    const auto b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t") - b + 1);
}

// A log line `word key=value key=value ...`: first word and its key=value pairs.
struct LogLine {
    std::string word;
    std::vector<std::string> rest;  // the remaining words as written
    std::map<std::string, std::string> kv;
};

LogLine parseLine(const std::string& raw) {
    LogLine l;
    std::istringstream in(trimmed(raw));
    in >> l.word;
    std::string w;
    while (in >> w) {
        l.rest.push_back(w);
        if (const auto eq = w.find('='); eq != std::string::npos && eq > 0) l.kv[w.substr(0, eq)] = w.substr(eq + 1);
    }
    return l;
}

// Protocol: `backend_switch: cli` names every lane; `backend_switch: cli lanes=A,B` names the listed ones.
bool protocolNamesLane(const std::string& protocol, const std::string& lane) {
    for (const auto& raw : lines(protocol)) {
        const LogLine l = parseLine(raw);
        if (l.word != "backend_switch:" || l.rest.empty() || l.rest[0] != "cli") continue;
        const auto it = l.kv.find("lanes");
        if (it == l.kv.end()) return true;
        std::string item;
        std::istringstream list(it->second);
        while (std::getline(list, item, ','))
            if (item == lane) return true;
    }
    return false;
}

std::string safeName(const std::string& id) {
    std::string out;
    for (const char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
                        c == '_' || c == '.';
        out += ok ? c : '_';
    }
    return out.empty() || out == "." || out == ".." ? std::string("cell") : out;
}

std::string appendLine(const std::string& log, const std::string& line) {
    std::string out = log;
    if (!out.empty() && out.back() != '\n') out += '\n';
    return out + line + "\n";
}

struct Cell {
    mg::Json doc;
    std::string id;
};

Cell readCell(const std::string& text) {
    std::string err;
    const auto parsed = parseJson(text, &err);
    if (!parsed || !parsed->isObject()) refuse("cell", "the cell file is not a JSON object");
    const mg::Json& c = *parsed;
    if (c["schema"].asString() != kCellSchema) refuse("cell", std::string("schema must be ") + kCellSchema);
    if (!c["cell_id"].isString() || c["cell_id"].asString().empty()) refuse("cell", "`cell_id` must be non-empty text");
    if (!c["brief_id"].isString()) refuse("cell", "`brief_id` must be text");
    for (const char* k : {"row", "seed", "order", "attempt"})
        if (!c[k].isInt()) refuse("cell", std::string("`") + k + "` must be an integer");
    if (!c["settings"].isObject()) refuse("cell", "`settings` must be an object");
    if (!c["backend"].isString() || (c["backend"].asString() != "api" && c["backend"].asString() != "cli"))
        refuse("cell", "`backend` must be api or cli");
    if (!c["mock"].isBool()) refuse("cell", "`mock` must be true or false");
    return {c, c["cell_id"].asString()};
}

Outcome runAnnounce(const Args& a) {
    const std::string lane = need(a, "lane");
    const std::string protocolPath = need(a, "protocol");
    const std::string logPath = need(a, "lane-log");
    const std::string cellPath = need(a, "cell");
    const std::string attempt1Path = need(a, "attempt1-log");
    const fs::path runDir = pathFromUtf8(need(a, "run-dir"));
    const std::string now = a.value("now").value_or(run::utcNow());

    const std::string protocol = readIn(protocolPath);
    const std::string laneLog = readIn(logPath);
    const Cell cell = readCell(readIn(cellPath));

    // Checks in contract order; the first failure is reported and nothing is written.
    if (cell.doc["backend"].asString() == "cli" || cell.doc["attempt"].asInt() != 1)
        refuse("already_cli", "cell " + cell.id + " is not attempt 1 on the API; a cell never switches back and forth");
    std::error_code ec;
    if (fs::exists(runDir / kMarkerName, ec)) refuse("already_switched", std::string("lane already switched: ") + kMarkerName);
    if (!protocolNamesLane(protocol, lane))
        refuse("not_named", "the protocol does not name `backend_switch: cli` for lane " + lane + " (owner Q4)");

    const std::string protocolSha = mg::sha256Hex(protocol);
    const auto logLines = lines(laneLog);
    std::optional<std::size_t> stopAt;
    for (std::size_t i = 0; i < logLines.size(); ++i) {
        const LogLine l = parseLine(logLines[i]);
        if ((l.word == "spend_refusal" || l.word == "rate_limit") && l.kv.count("cell") && l.kv.at("cell") == cell.id)
            stopAt = i;
    }
    if (!stopAt) refuse("no_last_key_refusal", "the lane log has no stop line for cell " + cell.id);
    const LogLine stop = parseLine(logLines[*stopAt]);
    if (stop.word == "rate_limit")
        refuse("rate_limit", "cell " + cell.id + " last stopped on a rate limit; a 429 never switches");
    const auto lastKey = stop.kv.find("last_key");
    if (lastKey == stop.kv.end() || lastKey->second != "yes")
        refuse("no_last_key_refusal", "the spend refusal of cell " + cell.id + " was not on the lane's last key");
    bool inAdvance = false;
    for (std::size_t i = 0; i < *stopAt; ++i) {
        const LogLine l = parseLine(logLines[i]);
        if (l.word == "protocol_sha256" && !l.rest.empty() && l.rest[0] == protocolSha) inAdvance = true;
    }
    if (!inAdvance)
        refuse("not_in_advance", "the protocol's sha256 " + protocolSha + " is not logged before the refusal (owner Q4)");
    const auto attempt1 = readBytes(pathFromUtf8(attempt1Path));
    if (!attempt1) refuse("attempt1_log_missing", "the attempt-1 log cannot be read: " + attempt1Path);

    const std::string keyLabel = stop.kv.count("key_label") ? stop.kv.at("key_label") : std::string("unknown");
    mg::Json next = cell.doc;
    next["attempt"] = static_cast<std::int64_t>(2);
    next["backend"] = "cli";
    next["rerun_of_attempt"] = static_cast<std::int64_t>(1);
    mg::Json a1 = mg::Json::object();
    a1["path"] = attempt1Path;
    a1["sha256"] = mg::sha256Hex(*attempt1);
    next["attempt1_log"] = a1;
    mg::Json sw = mg::Json::object();
    sw["lane"] = lane;
    sw["reason"] = "spend_refusal";
    sw["key_label"] = keyLabel;
    sw["protocol_sha256"] = protocolSha;
    sw["utc"] = now;
    next["switch"] = sw;
    mg::JsonArray args;
    for (const char* w : {"--backend", "cli", "--attempt", "2"}) args.emplace_back(std::string(w));
    next["rerun_args"] = mg::Json(std::move(args));
    const fs::path specPath = runDir / "cells" / safeName(cell.id) / "attempt-2.json";
    const std::string specText = dumps(next, Form::Pretty);

    const std::string marker = "lane=" + lane + " utc=" + now + " cell=" + cell.id +
                               " reason=spend_refusal protocol_sha256=" + protocolSha + "\n";
    // MG-2092: the stage's attempt ledger is checked before any write (a damaged ledger or an attempt 2 already
    // announced refuses the whole step with nothing written).
    const ledger::Ledger led = ledger::read(runDir);
    ledger::Event e1{lane, cell.id, 1, "spend_refusal", "api", "refused on the lane's last key", now, {}, {}};
    ledger::Event e2{lane, cell.id, 2, "announced", "cli", "announced backend switch (MG-1220)", now, {}, {}};
    bool hasAttempt1 = false;
    for (const auto& e : led.events)
        if (e.cell == cell.id && e.attempt == 1) hasAttempt1 = true;
    std::string ledgerLines;
    std::vector<ledger::Event> probe = led.events;
    if (!hasAttempt1) {
        ledger::checkAppend(probe, e1);
        probe.push_back(e1);
        ledgerLines += ledger::line(e1);
    }
    ledger::checkAppend(probe, e2);
    ledgerLines += ledger::line(e2);
    const std::string announce = "backend_switch lane=" + lane + " from=api to=cli cell=" + cell.id +
                                 " refused_attempt=1 rerun_attempt=2 key_label=" + keyLabel +
                                 " protocol_sha256=" + protocolSha + " utc=" + now;
    writeOut(specPath, specText);
    writeOut(runDir / kMarkerName, marker);
    writeOut(pathFromUtf8(logPath), appendLine(laneLog, announce));
    ledger::append(runDir, led, ledgerLines);

    mg::Json result = mg::Json::object();
    result["lane"] = lane;
    result["cell_id"] = cell.id;
    result["attempt"] = static_cast<std::int64_t>(2);
    result["backend"] = "cli";
    result["spec"] = specPath.generic_string();
    result["spec_sha256"] = mg::sha256Hex(specText);
    Outcome o = Outcome::ok(result);
    o.text = "lane-switch: announced lane=" + lane + " cell=" + cell.id + " attempt=2 backend=cli\n";
    return o;
}

double reading(const Args& a, const std::string& name) {
    const std::string v = need(a, name);
    try {
        std::size_t used = 0;
        const double d = std::stod(v, &used);
        if (used != v.size() || d < 0 || d > 100) throw std::invalid_argument(v);
        return d;
    } catch (const std::exception&) {
        refuse("usage", "--" + name + " must be a weekly usage percent from 0 to 100");
    }
}

std::string fmt(double d) {
    std::ostringstream s;
    s << d;
    return s.str();
}

Outcome runGuard(const Args& a) {
    const std::string lane = need(a, "lane");
    const fs::path runDir = pathFromUtf8(need(a, "run-dir"));
    const std::string logPath = need(a, "lane-log");
    const std::string now = a.value("now").value_or(run::utcNow());
    const double start = reading(a, "weekly-start");
    const double cur = reading(a, "weekly-now");
    const std::string laneLog = readIn(logPath);

    const auto started = a.value("started-backend");
    if (started && *started != "cli")
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--started-backend accepts only cli");
    bool allowed = started.has_value();
    if (!allowed) {
        const auto marker = readBytes(runDir / kMarkerName);
        if (marker) allowed = parseLine(*marker).word == "lane=" + lane;
    }
    if (!allowed)
        refuse("no_marker", "lane " + lane + " was not started with --backend cli and has no announced switch (owner Q2, Q4)");
    if (cur - start >= 5.0 || cur >= 85.0)
        refuse("weekly_limit", "weekly usage " + fmt(cur) + "% (start " + fmt(start) +
                                   "%) reached the owner's stop (+5 points or 85%, Q3); stop the lane");

    const std::string line = "cli_cell_guard lane=" + lane + " weekly_start=" + fmt(start) + " weekly_now=" + fmt(cur) +
                             " utc=" + now;
    writeOut(pathFromUtf8(logPath), appendLine(laneLog, line));
    mg::Json result = mg::Json::object();
    result["lane"] = lane;
    result["weekly_start"] = start;
    result["weekly_now"] = cur;
    Outcome o = Outcome::ok(result);
    o.text = "lane-switch guard: ok lane=" + lane + " weekly_start=" + fmt(start) + " weekly_now=" + fmt(cur) + "\n";
    return o;
}

}  // namespace

Command laneSwitchAnnounceCommand() {
    Command c;
    c.name = "lane-switch announce";
    c.summary = "announced switch of a lane to the Claude Code CLI after a last-key spend refusal (MG-1220, owner Q4)";
    c.schema = kCellSchema;
    c.usage = "--lane L --protocol FILE --lane-log FILE --cell FILE --attempt1-log FILE --run-dir DIR [--now UTC] [--json]";
    c.valueOptions = {"lane", "protocol", "lane-log", "cell", "attempt1-log", "run-dir", "now"};
    c.run = runAnnounce;
    return c;
}

Command laneSwitchGuardCommand() {
    Command c;
    c.name = "lane-switch guard";
    c.summary = "check before each CLI cell: explicit CLI start or announced switch, weekly usage stop (MG-1220, owner Q2, Q3)";
    c.schema = kCellSchema;
    c.usage = "--lane L --run-dir DIR --lane-log FILE --weekly-start P --weekly-now P [--started-backend cli] [--now UTC] [--json]";
    c.valueOptions = {"lane", "run-dir", "lane-log", "weekly-start", "weekly-now", "started-backend", "now"};
    c.run = runGuard;
    return c;
}

}  // namespace mgevidence
