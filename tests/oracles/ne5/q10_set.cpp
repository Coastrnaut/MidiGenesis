// NE5' Q10 commands and reports (MG-1149 T017, T023, T024; contracts/ne5-q10-cli.md, q10-reports.md).
// `q10` writes one song report, `set` one set report with the per-arm counts, pilot verdict and sensitivity
// membership, `check` compares reports with the hand-written expectation file, `freeze` writes the frozen record.
// Console output never carries a class, flag or per-arm count (Q sealing), except `check` lines on fixture rows.
#include <fstream>
#include <iostream>
#include <sstream>

#include "../fileformat/sha256.h"
#include "../metric_family/json.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

// --key value pairs; `multi` keys may repeat.
std::map<std::string, std::vector<std::string>> parseArgs(const std::vector<std::string>& args,
                                                          const std::set<std::string>& keys,
                                                          const std::set<std::string>& multi = {}) {
    std::map<std::string, std::vector<std::string>> m;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string k = args[i].rfind("--", 0) == 0 ? args[i].substr(2) : "";
        if (!keys.count(k) || i + 1 >= args.size()) throw Q10Refusal("ne5.usage", "unknown or incomplete argument " + args[i]);
        if (m.count(k) && !multi.count(k)) throw Q10Refusal("ne5.usage", "argument given twice: " + args[i]);
        m[k].push_back(args[++i]);
    }
    for (const std::string& k : keys)
        if (!m.count(k)) throw Q10Refusal("ne5.usage", "--" + k + " is missing");
    for (const auto& [k, v] : m)
        for (const std::string& p : v) checkForbidden(p);
    return m;
}

void writeNew(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary);
    f.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!f) throw std::runtime_error("cannot write " + p.generic_string());
}

std::string jsonList(const std::set<std::string>& v) {
    std::string o = "[";
    for (const std::string& s : v) o += (o.size() > 1 ? ", " : "") + jsonStr(s);
    return o + "]";
}

std::string countsObj(const std::map<std::string, int>& m) {
    std::string o = "{";
    for (const auto& [k, n] : m) o += (o.size() > 1 ? ", " : "") + jsonStr(k) + ": " + std::to_string(n);
    return o + "}";
}

std::string songReport(const SongResult& r, const Version& v, const std::map<std::string, std::string>& inputs) {
    std::map<std::string, int> origins = {{"deterministic_expansion", 0}, {"model_direct", 0},
                                          {"model_selected_tool", 0},     {"native_autonomous", 0},
                                          {"silent_fallback", 0},         {"unattributed", 0}};
    for (const auto& [k, n] : r.originCounts) origins[k] = n;
    std::string f = "[";
    for (std::size_t i = 0; i < r.failures.size(); ++i) {
        const Failure& x = r.failures[i];
        f += std::string(i ? ",\n    " : "\n    ") + "{\"class\": " + jsonStr(x.cls) + ", \"detail\": " + jsonStr(x.detail) +
             ", \"flag\": " + jsonStr(x.flag) + ", \"kind\": " + jsonStr(x.kind) + ", \"note\": " + jsonStr(x.note) +
             ", \"stage\": " + jsonStr(x.stage) + ", \"window\": " + std::to_string(x.window) + "}";
    }
    f += r.failures.empty() ? "]" : "\n  ]";
    std::string in = "{";
    for (const auto& [k, h] : inputs) in += (in.size() > 1 ? ", " : "") + jsonStr(k) + ": " + jsonStr(h);
    in += "}";
    return "{\n  \"arm\": " + jsonStr(r.arm) + ",\n  \"cases_sha256\": " + jsonStr(v.casesSha) + ",\n  \"cause\": " +
           jsonStr(r.cause) + ",\n  \"endpoint_hash\": " + jsonStr(v.id.endpointHash) + ",\n  \"failures\": " + f +
           ",\n  \"flags\": " + jsonList(r.flags) + ",\n  \"frozen_record_sha256\": " + jsonStr(v.recordSha) +
           ",\n  \"inputs\": " + in + ",\n  \"origin_counts\": " + countsObj(origins) + ",\n  \"q10\": " +
           std::to_string(r.q10) + ",\n  \"rule_sha256\": " + jsonStr(v.ruleSha) +
           ",\n  \"schema\": \"ne5.q10.song.v1\",\n  \"song_id\": " + jsonStr(r.songId) +
           ",\n  \"unattributed_reasons\": " + countsObj(r.unattributedReasons) + "\n}\n";
}

const oracle::JValue* field(const oracle::JValue& j, const std::string& k) {
    return (j.kind == oracle::JValue::Kind::Object && j.has(k)) ? &j[k] : nullptr;
}

}  // namespace

std::string jsonStr(const std::string& s) {
    static const char* hex = "0123456789abcdef";
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += static_cast<char>(c);
        } else if (c < 0x20) {
            o += "\\u00";
            o += hex[c >> 4];
            o += hex[c & 0xF];
        } else {
            o += static_cast<char>(c);
        }
    }
    return o + "\"";
}

SongResult runQ10(const fs::path& caseDir, const fs::path& out, const Version& v) {
    checkForbidden(caseDir.generic_string());
    checkForbidden(out.generic_string());
    std::error_code ec;
    if (fs::exists(out, ec)) throw Q10Refusal("ne5.out.exists", out.generic_string());
    const Case c = readCase(caseDir);
    SongResult r = evaluate(c);
    fs::create_directories(out);
    // The MG-1148 multiset files of the same SMF (its own verdict is a separate fact).
    if (fs::exists(caseDir / "ne5-song.json", ec)) {
        try {
            runSong((caseDir / "ne5-song.json").generic_string(), out.generic_string(), v.id);
        } catch (const Refusal& e) {
            throw Q10Refusal("ne5.input.unreadable", std::string("MG-1148 multiset: ") + e.what());
        }
    }
    writeNew(out / "song-report.json", songReport(r, v, c.inputs));
    return r;
}

int q10Command(const std::string& argv0, const std::vector<std::string>& args) {
    auto a = parseArgs(args, {"frozen", "rule", "cases", "case", "out"});
    const Version v = checkVersion(argv0, a["frozen"][0], a["rule"][0], a["cases"][0]);
    const fs::path out(a["out"][0]);
    const SongResult r = runQ10(fs::path(a["case"][0]), out, v);
    std::cout << "ne5 q10 " << r.songId << " written " << (out / "song-report.json").generic_string() << "\n";
    return 0;
}

int setCommand(const std::string& argv0, const std::vector<std::string>& args) {
    auto a = parseArgs(args, {"frozen", "rule", "cases", "set", "cases-root", "out"});
    const Version v = checkVersion(argv0, a["frozen"][0], a["rule"][0], a["cases"][0]);
    const fs::path out(a["out"][0]), root(a["cases-root"][0]);
    std::error_code ec;
    if (fs::exists(out, ec)) throw Q10Refusal("ne5.out.exists", out.generic_string());
    bool ok = false;
    const std::string text = readFileOrEmpty(fs::path(a["set"][0]), ok);
    if (!ok) throw Q10Refusal("ne5.input.unreadable", a["set"][0]);
    struct Cell {
        std::string id, arm, caseId, role, other;
    };
    std::string setId;
    std::vector<Cell> cells;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line);
        std::string w;
        ls >> w;
        if (w == "set") ls >> setId;
        else if (w == "cell") {
            Cell c;
            ls >> c.id >> c.arm >> c.caseId >> c.role >> c.other;
            if (c.other.empty()) throw Q10Refusal("ne5.input.unreadable", "malformed cell line: " + line);
            cells.push_back(c);
        }
    }
    if (setId.empty() || cells.empty()) throw Q10Refusal("ne5.input.unreadable", "set file lacks set id or cells");
    fs::create_directories(out);
    struct Arm {
        int initiated = 0, unattributed = 0;
        std::map<std::string, int> classes = {{"ambiguous", 0}, {"instrument", 0}, {"model", 0}, {"none", 0}};
        std::map<std::string, int> flags;
    };
    std::map<std::string, Arm> arms;
    bool anyPilot = false, noGo = false;
    std::string sens = "[", cellList = "[";
    for (const Cell& c : cells) {
        const SongResult r = runQ10(root / c.caseId, out / c.id, v);
        Arm& arm = arms[c.arm];
        ++arm.initiated;
        ++arm.classes[r.cause];
        for (const std::string& f : r.flags) ++arm.flags[f];
        arm.unattributed += r.unattributed;
        if (c.role == "pilot") {
            anyPilot = true;
            noGo = noGo || r.cause == "instrument";
        } else {
            const std::string m = r.q10 == 1 ? "not_failed"
                                  : (c.other == "none" && (r.cause == "instrument" || r.cause == "ambiguous"))
                                      ? "excluded"
                                      : "stays_failure";
            sens += std::string(sens.size() > 1 ? ", " : "") + "{\"cell_id\": " + jsonStr(c.id) + ", \"membership\": " +
                    jsonStr(m) + "}";
        }
        cellList += std::string(cellList.size() > 1 ? ", " : "") + "{\"cell_id\": " + jsonStr(c.id) +
                    ", \"song_report\": " + jsonStr(c.id + "/song-report.json") + "}";
    }
    std::string perArm = "{";
    for (const auto& [name, arm] : arms) {
        perArm += std::string(perArm.size() > 1 ? ", " : "") + "\n    " + jsonStr(name) + ": {";
        bool first = true;
        for (const auto& [k, n] : arm.classes) {
            if (k == "instrument") perArm += ", \"initiated\": " + std::to_string(arm.initiated);
            perArm += std::string(first ? "" : ", ") + jsonStr(k) + ": " + std::to_string(n);
            if (k == "ambiguous") perArm += ", \"flags\": " + countsObj(arm.flags);
            first = false;
        }
        perArm += ", \"unattributed_notes\": " + std::to_string(arm.unattributed) + "}";
    }
    perArm += "\n  }";
    const std::string report = "{\n  \"cells\": " + cellList + "],\n  \"endpoint_hash\": " + jsonStr(v.id.endpointHash) +
                               ",\n  \"frozen_record_sha256\": " + jsonStr(v.recordSha) + ",\n  \"per_arm\": " + perArm +
                               ",\n  \"pilot_verdict\": " + jsonStr(anyPilot ? (noGo ? "no-go" : "go") : "n/a") +
                               ",\n  \"schema\": \"ne5.q10.set.v1\",\n  \"sensitivity\": " + sens +
                               "],\n  \"set_id\": " + jsonStr(setId) + "\n}\n";
    writeNew(out / "set-report.json", report);
    std::cout << "ne5 set " << setId << " written " << (out / "set-report.json").generic_string() << "\n";
    return 0;
}

int checkCommand(const std::vector<std::string>& args) {
    auto a = parseArgs(args, {"expected", "cases-file", "results"}, {"results"});
    bool ok = false;
    const std::string expected = readFileOrEmpty(fs::path(a["expected"][0]), ok);
    if (!ok) throw Q10Refusal("ne5.input.unreadable", a["expected"][0]);
    const std::string cases = readFileOrEmpty(fs::path(a["cases-file"][0]), ok);
    if (!ok) throw Q10Refusal("ne5.input.unreadable", a["cases-file"][0]);
    std::istringstream in(expected);
    std::string line, header;
    std::getline(in, header);
    if (!header.empty() && header.back() == '\r') header.pop_back();
    const std::string pin = header.substr(header.rfind(' ') + 1);
    if (header.rfind("# source ", 0) != 0 || pin != oracle::sha256Hex(cases))
        throw Q10Refusal("ne5.expect.source_mismatch", "expectation file pins " + pin + ", case file is " +
                                                           oracle::sha256Hex(cases));
    auto load = [&](const std::string& id, const std::string& file, oracle::JValue& j) {
        for (const std::string& d : a["results"]) {
            bool found = false;
            const std::string t = readFileOrEmpty(fs::path(d) / id / file, found);
            if (!found) continue;
            try {
                j = oracle::parseJson(t);
                return true;
            } catch (const std::exception&) {
                return false;
            }
        }
        return false;
    };
    int rows = 0;
    std::vector<std::string> bad;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line.rfind("kind\t", 0) == 0) continue;
        std::vector<std::string> f;
        std::istringstream ls(line);
        std::string cell;
        while (std::getline(ls, cell, '\t')) f.push_back(cell);
        if (f.size() != 8) throw Q10Refusal("ne5.input.unreadable", "expectation row has not 8 fields: " + line);
        ++rows;
        oracle::JValue j;
        std::string want, got = "no report";
        if (f[0] == "song") {
            want = "q10=" + f[3] + " cause=" + f[4] + " flags=" + f[5];
            if (load(f[1], "song-report.json", j) && field(j, "q10") && field(j, "cause") && field(j, "flags")) {
                std::string flags;
                for (const oracle::JValue& x : j["flags"].arr) flags += (flags.empty() ? "" : ",") + x.s();
                got = "q10=" + std::to_string(j["q10"].i()) + " cause=" + j["cause"].s() +
                      " flags=" + (flags.empty() ? "-" : flags);
            }
        } else if (f[0] == "set") {
            want = "verdict=" + f[6];
            if (load(f[1], "set-report.json", j) && field(j, "pilot_verdict")) got = "verdict=" + j["pilot_verdict"].s();
        } else if (f[0] == "sens") {
            want = "membership=" + f[7];
            if (load(f[1], "set-report.json", j) && field(j, "sensitivity") && j["sensitivity"].size() == 1)
                got = "membership=" + j["sensitivity"][0]["membership"].s();
        } else {
            throw Q10Refusal("ne5.input.unreadable", "unknown expectation row kind " + f[0]);
        }
        if (want != got) bad.push_back(f[1] + ": expected " + want + ", got " + got);
    }
    if (bad.empty()) {
        std::cout << "ne5 check PASS " << rows << "/" << rows << "\n";
        return 0;
    }
    std::cout << "ne5 check FAIL " << bad.size() << " mismatches\n";
    for (const std::string& b : bad) std::cout << b << "\n";
    return 5;
}

int freezeCommand(const std::string& argv0, const std::vector<std::string>& args) {
    auto a = parseArgs(args, {"rule", "cases", "out"});
    freeze(argv0, a["rule"][0], a["cases"][0], a["out"][0]);
    std::cout << "ne5 freeze written " << a["out"][0] << "\n";
    return 0;
}

}  // namespace ne5::q10
