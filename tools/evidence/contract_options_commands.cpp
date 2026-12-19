// MG-3727 (research P7): `mg_evidence contract-options --specs <dir> [--known <list>]`. Every option a specs contract
// names for an mg_evidence command must be one the command's own option table accepts (cli.h Command), so a contract
// cannot promise an option the tool lacks (the MG-3713 T015 run met `fidelity-report --members members.json`). Only
// fenced code blocks are read: a line starting with `mg_evidence` (optionally after `$ `) and its indented
// continuation lines. Gated spec folders are frozen records and are never edited; their historical drift is listed in
// tools/evidence/contract_options_known.txt with a reason. Exit 0 pass, 2 usage, 3 io, 5 a finding not on the list.
#include "cli.h"
#include "commands.h"
#include "files.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <system_error>
#include <tuple>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonObject;

[[noreturn]] void fail(int exit, const std::string& code, const std::string& message) { throw EvidenceError(exit, code, message); }

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> v;
    std::string cur;
    std::istringstream in(text);
    while (std::getline(in, cur)) {
        if (!cur.empty() && cur.back() == '\r') cur.pop_back();
        v.push_back(cur);
    }
    return v;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::istringstream in(s);
    for (std::string x; in >> x;) w.push_back(x);
    return w;
}

std::string trimLeft(const std::string& s) {
    const auto p = s.find_first_not_of(" \t");
    return p == std::string::npos ? std::string() : s.substr(p);
}

// `--name` from a word such as `[--jobs`, `--out=x`, `(--json)` or `` `--members` ``; empty when the word names none.
std::string optionOf(std::string w) {
    while (!w.empty() && (w.front() == '[' || w.front() == '(' || w.front() == '`' || w.front() == '|')) w.erase(w.begin());
    if (w.rfind("--", 0) != 0 || w.size() < 3) return {};
    std::string name;
    for (std::size_t i = 2; i < w.size(); ++i) {
        const char c = w[i];
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') name += c;
        else break;
    }
    return name.empty() || name.front() == '-' ? std::string() : name;
}

struct Finding {
    std::string contract, command, option;
    int line = 0;
};

using Key = std::tuple<std::string, std::string, std::string>;

Outcome runContractOptions(const Args& a) {
    const auto specsOpt = a.value("specs");
    if (!specsOpt || specsOpt->empty()) fail(kExitUsage, "evidence.usage.argument", "--specs is required");
    const fs::path specs = pathFromUtf8(*specsOpt);
    std::error_code ec;
    if (!fs::is_directory(specs, ec)) fail(kExitIo, "evidence.io.read", "--specs " + *specsOpt + " is not a readable folder");

    // The tool's own option tables: the single source of truth.
    std::map<std::string, const Command*> byName;
    const auto cmds = builtinCommands();
    for (const auto& c : cmds) byName[c.name] = &c;

    std::map<Key, std::string> known;  // (contract, command, option) -> reason
    if (const auto k = a.value("known")) {
        const auto text = readBytes(pathFromUtf8(*k));
        if (!text) fail(kExitIo, "evidence.io.read", "cannot read --known " + *k);
        for (const auto& l : lines(*text)) {
            if (l.empty() || l.front() == '#') continue;
            std::vector<std::string> f;
            std::size_t start = 0;
            for (int i = 0; i < 3; ++i) {
                const auto tab = l.find('\t', start);
                if (tab == std::string::npos) fail(kExitValidation, "evidence.validation.contract_option", "malformed known line: " + l);
                f.push_back(l.substr(start, tab - start));
                start = tab + 1;
            }
            known[{f[0], f[1], f[2]}] = l.substr(start);
        }
    }

    std::vector<fs::path> files;
    for (const auto& dir : fs::directory_iterator(specs, ec)) {
        const fs::path contracts = dir.path() / "contracts";
        if (!fs::is_directory(contracts, ec)) continue;
        for (const auto& f : fs::directory_iterator(contracts, ec))
            if (f.path().extension() == ".md") files.push_back(f.path());
    }
    std::sort(files.begin(), files.end());

    std::vector<Finding> findings;
    std::int64_t lineCount = 0, rawCount = 0;
    for (const auto& file : files) {
        const auto text = readBytes(file);
        if (!text) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(file));
        const std::string rel = pathToUtf8(file.lexically_relative(specs));
        const auto ls = lines(*text);
        bool fenced = false;
        std::string fence;
        for (std::size_t i = 0; i < ls.size(); ++i) {
            const std::string t = trimLeft(ls[i]);
            if (t.rfind("```", 0) == 0 || t.rfind("~~~", 0) == 0) {
                const std::string mark = t.substr(0, 3);
                if (!fenced) fenced = true, fence = mark;
                else if (mark == fence) fenced = false;
                continue;
            }
            if (!fenced) continue;
            std::string body = t.rfind("$ ", 0) == 0 ? t.substr(2) : t;
            if (body.rfind("mg_evidence ", 0) != 0) continue;
            // Continuation lines: indented, inside the block, not a new command line or a fence.
            std::size_t j = i + 1;
            while (j < ls.size() && !ls[j].empty() && (ls[j][0] == ' ' || ls[j][0] == '\t')) {
                const std::string u = trimLeft(ls[j]);
                if (u.rfind("mg_evidence ", 0) == 0 || u.rfind("$ ", 0) == 0 || u.rfind("```", 0) == 0 || u.rfind("~~~", 0) == 0) break;
                body += " " + u;
                ++j;
            }
            const int lineNo = static_cast<int>(i + 1);
            i = j - 1;
            const auto w = words(body);
            if (w.size() < 2 || w[1].rfind("--", 0) == 0) continue;  // mg_evidence --help, --version
            ++lineCount;
            const Command* cmd = nullptr;
            std::size_t used = 0;
            if (w.size() >= 3 && byName.count(w[1] + " " + w[2])) cmd = byName.at(w[1] + " " + w[2]), used = 3;
            else if (byName.count(w[1])) cmd = byName.at(w[1]), used = 2;
            if (!cmd) {
                findings.push_back({rel, w[1], "-", lineNo});
                continue;
            }
            if (cmd->raw) {
                ++rawCount;  // a raw command parses its own words
                continue;
            }
            std::set<std::string> seen;
            for (std::size_t k = used; k < w.size(); ++k) {
                const std::string o = optionOf(w[k]);
                if (o.empty() || o == "json" || o == "help" || cmd->valueOptions.count(o) || cmd->listOptions.count(o) ||
                    cmd->flagOptions.count(o) || !seen.insert(o).second)
                    continue;
                findings.push_back({rel, cmd->name, "--" + o, lineNo});
            }
        }
    }

    Json found = Json::array(), knownJ = Json::array(), stale = Json::array();
    std::set<Key> matched;
    std::vector<std::string> bad;
    for (const auto& f : findings) {
        const Key key{f.contract, f.command, f.option};
        JsonObject o;
        o["contract"] = f.contract;
        o["tool"] = "mg_evidence";
        o["command"] = f.command;
        o["option"] = f.option;
        o["line"] = static_cast<std::int64_t>(f.line);
        if (known.count(key)) {
            matched.insert(key);
            o["reason"] = known.at(key);
            knownJ.push(Json(std::move(o)));
            continue;
        }
        found.push(Json(std::move(o)));
        bad.push_back(f.contract + ":" + std::to_string(f.line) + ": mg_evidence " + f.command + " " +
                      (f.option == "-" ? std::string("is not a command of the tool") : f.option + " is not an option of the tool"));
    }
    for (const auto& [key, reason] : known)
        if (!matched.count(key)) {
            JsonObject o;
            o["contract"] = std::get<0>(key);
            o["command"] = std::get<1>(key);
            o["option"] = std::get<2>(key);
            stale.push(Json(std::move(o)));
        }
    if (!bad.empty()) {
        std::string msg = std::to_string(bad.size()) + " contract option(s) the tool does not have:";
        for (const auto& b : bad) msg += "\n  " + b;
        fail(kExitValidation, "evidence.validation.contract_option", msg);
    }
    JsonObject r;
    r["schema"] = "mg.evidence.contract_options/1";
    r["contracts"] = static_cast<std::int64_t>(files.size());
    r["lines"] = lineCount;
    r["raw_lines"] = rawCount;
    r["findings"] = found;
    r["known"] = knownJ;
    r["stale"] = stale;
    std::string text = "contract-options: " + std::to_string(files.size()) + " contracts, " + std::to_string(lineCount) +
                       " mg_evidence lines, 0 unknown findings, " + std::to_string(knownJ.size()) + " known, " +
                       std::to_string(stale.size()) + " stale\n";
    Outcome out = Outcome::ok(Json(std::move(r)));
    out.text = text;
    return out;
}

}  // namespace

std::vector<Command> contractOptionsCommands() {
    Command c;
    c.name = "contract-options";
    c.summary = "MG-3727: every option a specs contract names for an mg_evidence command exists in that command's table";
    c.schema = "mg.evidence.contract_options/1";
    c.usage = "--specs <specs-dir> [--known <list.txt>]";
    c.valueOptions = {"specs", "known"};
    c.run = runContractOptions;
    return {c};
}

}  // namespace mgevidence
