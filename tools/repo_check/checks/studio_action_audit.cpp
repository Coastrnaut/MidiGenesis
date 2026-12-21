// studio-action-audit (CTest governance.r6_studio_action_audit, docs.r6_studio_action_audit; MG-694): the
// studio action audit. Joins the IA catalogue's actions and dialogs, the legacy `midigenesis` and `midigenesis_ws`
// commands (their `--help` usage lines), the MCP tools (the committed interop tool fixture) and every command named in
// backticks by a frozen experiment entry with the one hand-edited coverage map, and writes the audit as
// tests/resources/generated/reference/cli/studio-action-audit.json and .md. Contract:
// specs/694-mg-694-studio-action-audit-ia-catalogue-legacy-commands/contracts/audit.md.
//   mg_repo_check studio-action-audit [--root DIR] --inputs DIR [--write | --rows] [--self-test]
// --inputs holds studio-catalog.json (`midigenesis_ws studio --help --json`), midigenesis-help.txt and
// midigenesis_ws-help.txt (captured by tests/cli/studio/audit/studio_action_audit.cmake; this program starts no
// process). MG-1860: a planned value naming a feature the ledger records as pass is a `planned_passed` defect (rows and
// every planned_commands entry). Check mode prints one `AUDIT <kind> <detail>` line per defect and the summary line; --write rewrites both
// files first; --rows checks the committed JSON's row coverage and counts (docs test). Reads files only; offline.
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* kIa = "resources/ux/ia-catalogue.json";
const char* kMcp = "tests/fixtures/mcp/interop/tools.catalog.txt";
const char* kExperiments = "docs/lab/round6/experiments-r6.md";
const char* kMap = "tests/cli/studio/audit/coverage-map.json";
const char* kLedger = ".autonomy/ledger.json";  // read only: the MG ids a planned value may name
const char* kOutJson = "tests/resources/generated/reference/cli/studio-action-audit.json";
const char* kOutMd = "tests/resources/generated/reference/cli/studio-action-audit.md";
const char* kSchema = "mg.studio.action_audit/1";
const char* kMapSchema = "mg.studio.action_audit.map/1";
const char* kPassedHint = "mark the row studio with its command or name the open feature";

struct Inputs {
    Json ia, catalog, map;
    std::string mgHelp, wsHelp, mcpList, experiments;
    std::optional<std::set<std::string>> ledgerIds;  // feature ids of the ledger; absent when it cannot be read
    std::set<std::string> passedIds;                  // MG-1860: ledger features whose state is pass
    std::string ledgerProblem;                        // why the ledger could not be read (real runs)
    bool formOnlyMgIds = false;                       // self-test only: check MG ids by form when no ledger is given
};

struct Audit {
    Json json;
    std::string md;
    std::vector<std::string> defects;  // "<kind> <detail>"
};

std::vector<std::string> words(std::string_view s) {
    std::vector<std::string> out;
    std::istringstream in{std::string(s)};
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

bool isWord(const std::string& w, bool allowBar) {
    if (w.empty() || !(w[0] >= 'a' && w[0] <= 'z')) return false;
    for (char c : w)
        if (!((c >= 'a' && c <= 'z') || c == '-' || (allowBar && c == '|'))) return false;
    return w.back() != '|';
}

std::vector<std::string> splitBar(const std::string& w) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : w) {
        if (c == '|') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

std::string join(const std::vector<std::string>& w, std::size_t n) {
    std::string s;
    for (std::size_t i = 0; i < n && i < w.size(); ++i) s += (i ? " " : "") + w[i];
    return s;
}

// Commands of one program's usage lines: "  <program> <word> [<sub>|<sub>]"; `--x` lines and `studio` are skipped.
std::set<std::string> legacyCommands(const std::string& help, const std::string& program) {
    std::set<std::string> out;
    const std::string lead = "  " + program + " ";
    for (const auto& line : splitLines(help)) {
        if (line.rfind(lead, 0) != 0) continue;
        const auto w = words(std::string_view(line).substr(lead.size()));
        if (w.empty() || !isWord(w[0], false) || w[0] == "studio") continue;
        if (w.size() > 1 && isWord(w[1], true)) {
            for (const auto& s : splitBar(w[1])) out.insert(w[0] + " " + s);
        } else {
            out.insert(w[0]);
        }
    }
    return out;
}

struct Span {
    std::string entry, span, program, command;  // program: studio | midigenesis | midigenesis_ws | midigenesis_mcp
};

std::vector<Span> experimentSpans(const std::string& text) {
    std::vector<Span> out;
    std::set<std::pair<std::string, std::string>> seen;
    std::string entry;
    for (const auto& line : splitLines(text)) {
        if (line.rfind("## ", 0) == 0) {
            const std::string h = trim(std::string_view(line).substr(3));
            entry = (h.size() >= 2 && h[0] == 'E' && std::all_of(h.begin() + 1, h.end(), [](char c) { return c >= '0' && c <= '9'; })) ? h : "";
            continue;
        }
        if (entry.empty()) continue;
        std::size_t pos = 0;
        while (true) {
            const std::size_t a = line.find('`', pos);
            if (a == std::string::npos) break;
            const std::size_t b = line.find('`', a + 1);
            if (b == std::string::npos) break;
            pos = b + 1;
            const std::string span = line.substr(a + 1, b - a - 1);
            auto w = words(span);
            if (w.empty()) continue;
            std::string program;
            std::size_t first = 1;
            if (w[0] == "studio") {
                program = "studio";
            } else if (w[0] == "midigenesis_ws" && w.size() > 1 && w[1] == "studio") {
                program = "studio";
                first = 2;
            } else if (w[0] == "midigenesis" || w[0] == "midigenesis_ws" || w[0] == "midigenesis_mcp") {
                program = w[0];
            } else {
                continue;
            }
            std::vector<std::vector<std::string>> cmds = {{}};
            for (std::size_t i = first; i < w.size() && isWord(w[i], true); ++i) {
                std::vector<std::vector<std::string>> next;
                for (const auto& c : cmds)
                    for (const auto& alt : splitBar(w[i])) {
                        auto d = c;
                        d.push_back(alt);
                        next.push_back(std::move(d));
                    }
                cmds = std::move(next);
            }
            for (const auto& c : cmds) {
                if (c.empty() && program == "studio") continue;  // `studio` alone names no command
                const std::string cmd = join(c, c.size());
                if (!seen.insert({entry, program + " " + cmd}).second) continue;
                out.push_back({entry, span, program, cmd});
            }
        }
    }
    return out;
}

std::string mdCell(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '|') o += "\\|";
        else if (c == '\n') o += ' ';
        else o += c;
    }
    return o;
}

bool allDigits(const std::string& v, std::size_t from) {
    return std::all_of(v.begin() + static_cast<std::ptrdiff_t>(from), v.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// A planned value names the feature that adds the command: an older R6-NNN plan id, or an MG id (MG- and 3 or 4
// digits) that the ledger lists. Only the self-test checks an MG id by its form alone (Inputs::formOnlyMgIds); a real run
// without a readable ledger is a `ledger` defect.
bool isPlannedId(const std::string& v, const std::optional<std::set<std::string>>& ledgerIds) {
    if (v.size() == 6 && v.rfind("R6-", 0) == 0 && allDigits(v, 3)) return true;
    if ((v.size() == 6 || v.size() == 7) && v.rfind("MG-", 0) == 0 && allDigits(v, 3)) return !ledgerIds || ledgerIds->count(v) > 0;
    return false;
}

std::string violationLine(const Json& r) {
    return "| " + r["entry"].asString() + " | `" + mdCell(r["span"].asString()) + "` | " + mdCell(r["value"].asString()) + " |";
}

Audit generate(const Inputs& in) {
    Audit a;
    auto defect = [&](const std::string& kind, const std::string& detail) { a.defects.push_back(kind + " " + detail); };

    std::set<std::string> studio;
    const Json& cat = in.catalog.contains("result") ? in.catalog["result"] : in.catalog;
    for (const auto& c : cat["commands"].asArray())
        if (c["id"].isString()) studio.insert(c["id"].asString());
    const Json& m = in.map;
    if (m["schema"].asString() != kMapSchema) defect("map", std::string("coverage map schema is not ") + kMapSchema);
    if (!in.ledgerIds && !in.formOnlyMgIds)
        defect("ledger", std::string(kLedger) + " has no readable features array, so planned MG ids cannot be checked" +
                             (in.ledgerProblem.empty() ? "" : ": " + in.ledgerProblem));

    std::set<std::string> usedReasons;
    // Coverage "kind:value" -> {kind, value text}; records defects.
    auto resolve = [&](const std::string& where, const std::string& coverage, const std::set<std::string>& kinds) -> std::pair<std::string, std::string> {
        const auto colon = coverage.find(':');
        const std::string kind = coverage.substr(0, colon == std::string::npos ? coverage.size() : colon);
        const std::string value = colon == std::string::npos ? "" : coverage.substr(colon + 1);
        if (!kinds.count(kind)) {
            defect("bad_coverage", where + ": '" + coverage + "'");
            return {"unmapped", ""};
        }
        if (kind == "studio") {
            if (!studio.count(value)) defect("unknown_command", where + ": studio command '" + value + "' is not in the studio catalog");
            return {kind, value};
        }
        if (kind == "planned") {
            if (!isPlannedId(value, in.ledgerIds)) defect("bad_planned", where + ": '" + value + "' is not R6-NNN or an MG id of the ledger");
            else if (in.passedIds.count(value)) defect("planned_passed", where + ": '" + value + "' has passed; " + kPassedHint);
            return {kind, value};
        }
        if (!m["reasons"][value].isString()) {
            defect("unknown_reason", where + ": reason key '" + value + "'");
            return {kind, value};
        }
        usedReasons.insert(value);
        return {kind, m["reasons"][value].asString()};
    };

    std::map<std::string, std::map<std::string, std::int64_t>> counts;  // section -> coverage kind -> n
    // ---- IA ----
    Json ia = Json::array();
    std::set<std::string> iaIds;
    {
        std::vector<const Json*> items;
        for (const auto& it : in.ia["items"].asArray()) {
            const std::string kind = it["kind"].asString();
            if (kind != "action" && kind != "dialog") continue;
            if (!iaIds.insert(it["id"].asString()).second) {
                defect("duplicate", "IA id " + it["id"].asString());
                continue;
            }
            items.push_back(&it);
        }
        std::sort(items.begin(), items.end(), [](const Json* x, const Json* y) { return (*x)["id"].asString() < (*y)["id"].asString(); });
        for (const Json* it : items) {
            const std::string id = (*it)["id"].asString();
            Json r = Json::object();
            r["id"] = id;
            r["kind"] = (*it)["kind"].asString();
            r["name"] = (*it)["name"].asString();
            r["task"] = (*it)["task"].asString();
            std::pair<std::string, std::string> cov{"unmapped", ""};
            if (m["ia"][id].isString()) cov = resolve("ia " + id, m["ia"][id].asString(), {"studio", "planned", "none"});
            else defect("unmapped", "IA " + id);
            r["coverage"] = cov.first;
            r["value"] = cov.second;
            ++counts["ia"][cov.first];
            ia.push(r);
        }
        if (m["ia"].isObject())
            for (const auto& [k, v] : m["ia"].asObject())
                if (!iaIds.count(k)) defect("stale_map", "ia " + k + " is not an IA action or dialog");
    }
    // ---- legacy ----
    Json legacy = Json::array();
    std::set<std::string> legacyKeys;
    for (const auto& [program, help] : {std::pair<std::string, const std::string*>{"midigenesis", &in.mgHelp}, {"midigenesis_ws", &in.wsHelp}}) {
        const auto cmds = legacyCommands(*help, program);
        if (cmds.empty()) defect("input", program + " --help listed no command");
        for (const auto& c : cmds) {
            const std::string key = program + " " + c;
            legacyKeys.insert(key);
            Json r = Json::object();
            r["program"] = program;
            r["command"] = c;
            std::pair<std::string, std::string> cov{"unmapped", ""};
            if (m["legacy"][key].isString()) cov = resolve("legacy " + key, m["legacy"][key].asString(), {"studio", "planned", "legacy"});
            else defect("unmapped", "legacy " + key);
            r["coverage"] = cov.first;
            r["value"] = cov.second;
            ++counts["legacy"][cov.first];
            legacy.push(r);
        }
    }
    if (m["legacy"].isObject())
        for (const auto& [k, v] : m["legacy"].asObject())
            if (!legacyKeys.count(k)) defect("stale_map", "legacy " + k + " is not in the help output");
    // ---- MCP ----
    Json mcp = Json::array();
    {
        std::set<std::string> tools;
        for (const auto& line : splitLines(in.mcpList)) {
            const auto w = words(line);
            if (!w.empty()) tools.insert(w[0]);
        }
        std::set<std::string> usedKeys;
        for (const auto& t : tools) {
            std::string key;
            if (m["mcp"][t].isString()) {
                key = t;
            } else if (m["mcp"].isObject()) {
                for (const auto& [k, v] : m["mcp"].asObject())  // longest matching prefix "x.*"
                    if (k.size() > 2 && k.compare(k.size() - 2, 2, ".*") == 0 && t.rfind(k.substr(0, k.size() - 1), 0) == 0 && k.size() > key.size())
                        key = k;
            }
            Json r = Json::object();
            r["tool"] = t;
            std::pair<std::string, std::string> cov{"unmapped", ""};
            if (!key.empty()) {
                usedKeys.insert(key);
                cov = resolve("mcp " + t, m["mcp"][key].asString(), {"studio", "planned", "mcp"});
            } else {
                defect("unmapped", "mcp " + t);
            }
            r["matched"] = key;
            r["coverage"] = cov.first;
            r["value"] = cov.second;
            ++counts["mcp"][cov.first];
            mcp.push(r);
        }
        if (m["mcp"].isObject())
            for (const auto& [k, v] : m["mcp"].asObject())
                if (!usedKeys.count(k)) defect("stale_map", "mcp " + k + " matches no tool");
    }
    // ---- experiments ----
    Json exps = Json::array();
    std::int64_t violations = 0;
    for (const auto& s : experimentSpans(in.experiments)) {
        Json r = Json::object();
        r["entry"] = s.entry;
        r["span"] = s.span;
        r["program"] = s.program;
        r["command"] = s.command;
        std::string coverage, value;
        if (s.program != "studio") {
            coverage = "violation";
            value = s.program + (s.command.empty() ? "" : " " + s.command);
            ++violations;
        } else {
            const auto w = words(s.command);
            for (std::size_t n = w.size(); n > 0 && coverage.empty(); --n)
                if (studio.count(join(w, n))) {
                    coverage = "studio";
                    value = join(w, n);
                }
            for (std::size_t n = w.size(); n > 0 && coverage.empty(); --n)
                if (m["planned_commands"][join(w, n)].isString()) {
                    coverage = "planned";
                    value = m["planned_commands"][join(w, n)].asString();
                    if (!isPlannedId(value, in.ledgerIds)) defect("bad_planned", "planned_commands " + join(w, n) + ": '" + value + "'");
                }
            if (coverage.empty()) {
                coverage = "no_instrument";
                defect("no_instrument", s.entry + " `" + s.span + "`: no studio command and no planned feature");
            }
        }
        r["coverage"] = coverage;
        r["value"] = value;
        ++counts["experiments"][coverage];
        exps.push(r);
    }
    // MG-1860: every planned_commands entry, used by a row or not, must name an open feature.
    if (m["planned_commands"].isObject())
        for (const auto& [k, v] : m["planned_commands"].asObject())
            if (v.isString() && in.passedIds.count(v.asString()))
                defect("planned_passed", "planned_commands " + k + ": '" + v.asString() + "' has passed; " + kPassedHint);
    if (m["reasons"].isObject())
        for (const auto& [k, v] : m["reasons"].asObject())
            if (!usedReasons.count(k)) defect("stale_map", "reason " + k + " is used by no row");

    // ---- JSON ----
    Json summary = Json::object();
    summary["ia"] = Json(static_cast<std::int64_t>(ia.size()));
    summary["legacy"] = Json(static_cast<std::int64_t>(legacy.size()));
    summary["mcp"] = Json(static_cast<std::int64_t>(mcp.size()));
    summary["experiments"] = Json(static_cast<std::int64_t>(exps.size()));
    summary["violations"] = Json(violations);
    std::int64_t unmapped = 0;
    Json byKind = Json::object();
    for (const auto& [section, kinds] : counts) {
        Json k = Json::object();
        for (const auto& [kind, n] : kinds) k[kind] = Json(n);
        byKind[section] = k;
        if (auto it = kinds.find("unmapped"); it != kinds.end()) unmapped += it->second;
    }
    summary["unmapped"] = Json(unmapped);
    summary["coverage"] = byKind;
    a.json = Json::object();
    a.json["schema"] = std::string(kSchema);
    a.json["generated_by"] = std::string("mg_repo_check studio-action-audit --write (MG-694); do not edit");
    a.json["summary"] = summary;
    a.json["ia"] = ia;
    a.json["legacy"] = legacy;
    a.json["mcp"] = mcp;
    a.json["experiments"] = exps;

    // ---- Markdown ----
    std::ostringstream o;
    o << "# Studio action audit\n\n"
      << "Generated by `mg_repo_check studio-action-audit --write` through `tests/cli/studio/audit/studio_action_audit.cmake` "
         "(MG-694); do not edit by hand. The one hand-edited input is "
         "[coverage-map.json](../../../../cli/studio/audit/coverage-map.json); `governance.r6_studio_action_audit` fails "
         "when this page or [studio-action-audit.json](studio-action-audit.json) is stale, when a row is unmapped or when a "
         "violation is hidden. Sources: the IA catalogue (actions and dialogs), `midigenesis --help`, `midigenesis_ws --help`, "
         "the MCP tool fixture, the studio command catalog ([command-catalog.md](command-catalog.md)) and the frozen experiment "
         "entries (`docs/lab/round6/experiments-r6.md`).\n\n"
      << "Coverage: `studio` (a studio command does it headless), `planned` (the feature that adds the command), "
         "`none` (an IA item with no headless meaning, with the reason), `legacy` or `mcp` (a command of another surface, with "
         "the reason). An experiment row is `studio`, `planned` or a `violation` (an experiment that names a non-studio "
         "command).\n\n";
    o << "## Summary\n\n| Section | Rows | Coverage |\n|---|---|---|\n";
    for (const char* section : {"ia", "legacy", "mcp", "experiments"}) {
        std::string cov;
        for (const auto& [kind, n] : counts[section]) cov += (cov.empty() ? "" : ", ") + kind + " " + std::to_string(n);
        o << "| " << section << " | " << a.json[section].size() << " | " << cov << " |\n";
    }
    o << "\nViolations: " << violations << ". Unmapped: " << unmapped << ".\n\n";
    o << "## Violations\n\n";
    if (violations == 0) {
        o << "None.\n\n";
    } else {
        o << "| Entry | Span | Command |\n|---|---|---|\n";
        for (const auto& r : exps.asArray())
            if (r["coverage"].asString() == "violation") o << violationLine(r) << "\n";
        o << "\n";
    }
    o << "## IA actions and dialogs\n\n| Id | Kind | Name | Coverage | Command, feature or reason |\n|---|---|---|---|---|\n";
    for (const auto& r : ia.asArray())
        o << "| " << mdCell(r["id"].asString()) << " | " << r["kind"].asString() << " | " << mdCell(r["name"].asString()) << " | "
          << r["coverage"].asString() << " | " << mdCell(r["value"].asString()) << " |\n";
    o << "\n## Legacy commands\n\n| Program | Command | Coverage | Command, feature or reason |\n|---|---|---|---|\n";
    for (const auto& r : legacy.asArray())
        o << "| " << r["program"].asString() << " | " << mdCell(r["command"].asString()) << " | " << r["coverage"].asString() << " | "
          << mdCell(r["value"].asString()) << " |\n";
    o << "\n## MCP tools\n\n| Tool | Coverage | Command, feature or reason |\n|---|---|---|\n";
    for (const auto& r : mcp.asArray())
        o << "| " << r["tool"].asString() << " | " << r["coverage"].asString() << " | " << mdCell(r["value"].asString()) << " |\n";
    o << "\n## Experiment commands\n\n| Entry | Span | Command words | Coverage | Command or feature |\n|---|---|---|---|---|\n";
    for (const auto& r : exps.asArray())
        o << "| " << r["entry"].asString() << " | `" << mdCell(r["span"].asString()) << "` | " << mdCell(r["command"].asString()) << " | "
          << r["coverage"].asString() << " | " << mdCell(r["value"].asString()) << " |\n";
    a.md = o.str();
    return a;
}

std::string norm(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

// First differing line of two texts (1-based), 0 when equal.
std::size_t firstDiff(const std::string& x, const std::string& y) {
    const auto a = splitLines(norm(x)), b = splitLines(norm(y));
    for (std::size_t i = 0; i < std::max(a.size(), b.size()); ++i)
        if (i >= a.size() || i >= b.size() || a[i] != b[i]) return i + 1;
    return 0;
}

// Defects of the committed files against a fresh generation.
std::vector<std::string> compare(const Audit& fresh, const std::optional<std::string>& json, const std::optional<std::string>& md) {
    std::vector<std::string> d;
    const std::string wantJson = fresh.json.dump(2) + "\n";
    if (!json) d.push_back(std::string("stale ") + kOutJson + " is missing");
    else if (auto n = firstDiff(*json, wantJson)) d.push_back(std::string("stale ") + kOutJson + " differs at line " + std::to_string(n));
    if (!md) {
        d.push_back(std::string("stale ") + kOutMd + " is missing");
    } else {
        if (auto n = firstDiff(*md, fresh.md)) d.push_back(std::string("stale ") + kOutMd + " differs at line " + std::to_string(n));
        const std::string text = norm(*md);
        for (const auto& r : fresh.json["experiments"].asArray())
            if (r["coverage"].asString() == "violation" && text.find(violationLine(r)) == std::string::npos)
                d.push_back("hidden_violation " + r["entry"].asString() + " `" + r["span"].asString() + "` is not listed in " + kOutMd);
    }
    return d;
}

// Docs mode: the committed JSON has a row for every IA action and dialog and every legacy command, its counts agree,
// and every violation row is in the Markdown.
std::vector<std::string> rowsCheck(const Inputs& in, const Json& audit, const std::string& md) {
    std::vector<std::string> d;
    std::set<std::string> have;
    for (const auto& r : audit["ia"].asArray()) have.insert("ia " + r["id"].asString());
    for (const auto& r : audit["legacy"].asArray()) have.insert("legacy " + r["program"].asString() + " " + r["command"].asString());
    for (const auto& it : in.ia["items"].asArray()) {
        const std::string kind = it["kind"].asString();
        if ((kind == "action" || kind == "dialog") && !have.count("ia " + it["id"].asString())) d.push_back("rows IA " + it["id"].asString() + " has no row");
    }
    for (const auto& [program, help] : {std::pair<std::string, const std::string*>{"midigenesis", &in.mgHelp}, {"midigenesis_ws", &in.wsHelp}})
        for (const auto& c : legacyCommands(*help, program))
            if (!have.count("legacy " + program + " " + c)) d.push_back("rows legacy " + program + " " + c + " has no row");
    std::int64_t violations = 0, unmapped = 0;
    for (const char* section : {"ia", "legacy", "mcp", "experiments"}) {
        if (audit["summary"][section].asInt(-1) != static_cast<std::int64_t>(audit[section].size()))
            d.push_back(std::string("rows summary.") + section + " does not equal its row count");
        for (const auto& r : audit[section].asArray()) {
            if (r["coverage"].asString() == "unmapped") ++unmapped;
            if (r["coverage"].asString() == "violation") {
                ++violations;
                if (norm(md).find(violationLine(r)) == std::string::npos)
                    d.push_back("hidden_violation " + r["entry"].asString() + " `" + r["span"].asString() + "` is not listed in the Markdown");
            }
        }
    }
    if (audit["summary"]["violations"].asInt(-1) != violations) d.push_back("rows summary.violations does not equal the violation rows");
    if (audit["summary"]["unmapped"].asInt(-1) != unmapped) d.push_back("rows summary.unmapped does not equal the unmapped rows");
    if (unmapped) d.push_back("rows " + std::to_string(unmapped) + " unmapped row(s)");
    return d;
}

std::optional<Json> readJson(const fs::path& p, std::string& error) {
    const auto t = readText(p);
    if (!t) {
        error = "cannot read " + utf8(p);
        return std::nullopt;
    }
    auto j = Json::parse(*t);
    if (!j.ok()) {
        error = utf8(p) + " is not JSON: " + j.error().message;
        return std::nullopt;
    }
    return j.value();
}

int run(const Context& ctx) {
    std::optional<fs::path> inputs;
    bool write = false, rows = false;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        if (ctx.args[i] == "--inputs" && i + 1 < ctx.args.size()) inputs = pathFromUtf8(ctx.args[++i]);
        else if (ctx.args[i] == "--write") write = true;
        else if (ctx.args[i] == "--rows") rows = true;
        else {
            std::cout << "studio-action-audit: unknown argument " << ctx.args[i] << "\n";
            return kExitError;
        }
    }
    if (!inputs) {
        std::cout << "studio-action-audit: --inputs DIR is required (see tests/cli/studio/audit/studio_action_audit.cmake)\n";
        return kExitError;
    }
    Inputs in;
    std::string error;
    auto ia = readJson(ctx.root / pathFromUtf8(kIa), error);
    auto catalog = readJson(*inputs / "studio-catalog.json", error);
    auto map = readJson(ctx.root / pathFromUtf8(kMap), error);
    const auto mg = readText(*inputs / "midigenesis-help.txt");
    const auto ws = readText(*inputs / "midigenesis_ws-help.txt");
    const auto mcpList = readText(ctx.root / pathFromUtf8(kMcp));
    const auto exps = readText(ctx.root / pathFromUtf8(kExperiments));
    if (!ia || !catalog || !map || !mg || !ws || !mcpList || !exps) {
        std::cout << "studio-action-audit: missing input" << (error.empty() ? "" : ": " + error) << "\n";
        return kExitError;
    }
    in.ia = *ia;
    in.catalog = *catalog;
    in.map = *map;
    in.mgHelp = *mg;
    in.wsHelp = *ws;
    in.mcpList = *mcpList;
    in.experiments = *exps;
    std::string ledgerError;
    if (auto ledger = readJson(ctx.root / pathFromUtf8(kLedger), ledgerError); ledger && (*ledger)["features"].isArray()) {
        std::set<std::string> ids;
        for (const auto& f : (*ledger)["features"].asArray())
            if (f["id"].isString()) {
                ids.insert(f["id"].asString());
                if (f["state"].isString() && f["state"].asString() == "pass") in.passedIds.insert(f["id"].asString());
            }
        in.ledgerIds = std::move(ids);
    } else {
        in.ledgerProblem = ledger ? "no features array" : (ledgerError.empty() ? "not readable" : ledgerError);
    }

    const fs::path outJson = ctx.root / pathFromUtf8(kOutJson), outMd = ctx.root / pathFromUtf8(kOutMd);
    if (rows) {
        auto committed = readJson(outJson, error);
        const auto md = readText(outMd);
        if (!committed || !md) {
            std::cout << "AUDIT rows the committed audit is missing or unreadable" << (error.empty() ? "" : ": " + error) << "\n";
            return kExitDefects;
        }
        const auto d = rowsCheck(in, *committed, *md);
        for (const auto& x : d) std::cout << "AUDIT " << x << "\n";
        if (!d.empty()) {
            std::cout << "studio action audit rows: " << d.size() << " defect(s)\n";
            return kExitDefects;
        }
        std::cout << "studio action audit rows: OK (ia " << (*committed)["ia"].size() << ", legacy " << (*committed)["legacy"].size()
                  << ", mcp " << (*committed)["mcp"].size() << ", experiments " << (*committed)["experiments"].size() << ")\n";
        return kExitOk;
    }
    Audit a = generate(in);
    if (write && (!writeText(outJson, a.json.dump(2) + "\n") || !writeText(outMd, a.md))) {
        std::cout << "studio-action-audit: cannot write the audit files\n";
        return kExitError;
    }
    auto d = a.defects;
    for (auto& x : compare(a, readText(outJson), readText(outMd))) d.push_back(std::move(x));
    for (const auto& x : d) std::cout << "AUDIT " << x << "\n";
    const Json& s = a.json["summary"];
    const std::int64_t total = s["ia"].asInt() + s["legacy"].asInt() + s["mcp"].asInt() + s["experiments"].asInt();
    std::cout << "studio action audit: " << total << " rows (ia " << s["ia"].asInt() << ", legacy " << s["legacy"].asInt() << ", mcp "
              << s["mcp"].asInt() << ", experiments " << s["experiments"].asInt() << "), " << s["violations"].asInt() << " violations, "
              << s["unmapped"].asInt() << " unmapped, " << d.size() << " defects\n";
    return d.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases ----
Inputs planted() {
    Inputs in;
    in.ia = Json::parse(R"({"items":[{"id":"action:a","kind":"action","name":"A","task":"edit"},
        {"id":"dialog:d","kind":"dialog","name":"D","task":"song"},{"id":"tab:t","kind":"tab","name":"T"}]})").value();
    in.catalog = Json::parse(R"({"result":{"commands":[{"id":"plan apply"},{"id":"do"}]}})").value();
    in.map = Json::parse(R"({"schema":"mg.studio.action_audit.map/1","reasons":{"view":"visual only","old":"legacy path","agent":"agent tool"},
        "ia":{"action:a":"studio:plan apply","dialog:d":"none:view"},
        "legacy":{"midigenesis generate":"planned:R6-064","midigenesis mgl compile":"legacy:old","midigenesis mgl validate":"studio:plan apply","midigenesis_ws info":"legacy:old"},
        "mcp":{"harmony.*":"mcp:agent","plan.replay":"studio:do"},
        "planned_commands":{"song":"R6-064"}})").value();
    in.mgHelp = "usage:\n  midigenesis --version\n  midigenesis generate --out F\n  midigenesis mgl compile|validate ...\nexit codes: 0 ok\n";
    in.wsHelp = "usage:\n  midigenesis_ws info DIR\n  midigenesis_ws studio <command>\n";
    in.mcpList = "harmony.apply abc\nharmony.voicing def\nplan.replay 123\n";
    in.experiments = "## Conventions\n`midigenesis generate` is not an entry\n## E01\nRuns `studio do` and `studio song create --until plan`.\n";
    in.ledgerIds = std::set<std::string>{"MG-064", "MG-1064"};
    return in;
}

bool has(const std::vector<std::string>& d, const std::string& prefix) {
    return std::any_of(d.begin(), d.end(), [&](const std::string& x) { return x.rfind(prefix, 0) == 0; });
}

void selfTest(Cases& c, const Context&) {
    {
        const Audit a = generate(planted());
        c.expect("clean-planted-tree", a.defects.empty(), a.defects.empty() ? "" : a.defects.front());
        const Json& s = a.json["summary"];
        c.expect("rows-per-section", s["ia"].asInt() == 2 && s["legacy"].asInt() == 4 && s["mcp"].asInt() == 3 && s["experiments"].asInt() == 2,
                 "2 IA (the tab is not audited), 4 legacy (alternatives expanded, --version and studio skipped), 3 MCP, 2 experiment rows");
        c.expect("no-violation", s["violations"].asInt() == 0, "studio commands only");
        c.expect("stale-files", has(compare(a, a.json.dump(2) + "\n", a.md + "x\n"), "stale"), "an edited Markdown is stale");
        c.expect("fresh-files", compare(a, a.json.dump(2) + "\n", a.md).empty(), "fresh files compare equal");
    }
    {
        Inputs in = planted();
        in.ia = Json::parse(R"({"items":[{"id":"action:a","kind":"action","name":"A"},{"id":"dialog:d","kind":"dialog","name":"D"},
            {"id":"action:new","kind":"action","name":"New"},{"id":"action:a","kind":"action","name":"A again"}]})").value();
        const Audit a = generate(in);
        c.expect("unmapped-ia", has(a.defects, "unmapped IA action:new"), "an IA action without coverage is unmapped");
        c.expect("duplicate-ia", has(a.defects, "duplicate IA id action:a"), "a duplicate IA id is named");
        c.expect("unmapped-row-written", a.md.find("| action:new | action | New | unmapped |") != std::string::npos, "the unmapped row is still written");
    }
    {
        Inputs in = planted();
        in.map["ia"]["action:gone"] = "none:view";
        in.map["ia"]["dialog:d"] = "studio:no such";
        in.map["legacy"]["midigenesis_ws info"] = "legacy:nokey";
        in.map["legacy"]["midigenesis generate"] = "planned:R6-64";
        const Audit a = generate(in);
        c.expect("stale-map", has(a.defects, "stale_map ia action:gone"), "a map entry for a removed item is stale");
        c.expect("unknown-command", has(a.defects, "unknown_command ia dialog:d"), "a studio command not in the catalog");
        c.expect("unknown-reason", has(a.defects, "unknown_reason legacy midigenesis_ws info"), "an unknown reason key");
        c.expect("bad-planned", has(a.defects, "bad_planned legacy midigenesis generate"), "a planned id that is not R6-NNN");
    }
    {
        // Planned MG ids: one the ledger lists is accepted (3 and 4 digits); an unknown one and malformed values are refused.
        auto planned = [](const std::string& legacyValue, const std::string& commandValue, bool withLedger) {
            Inputs in = planted();
            in.map["legacy"]["midigenesis generate"] = "planned:" + legacyValue;
            in.map["planned_commands"]["song"] = commandValue;
            if (!withLedger) {
                in.ledgerIds.reset();
                in.formOnlyMgIds = true;
            }
            return generate(in);
        };
        const Audit known = planned("MG-064", "MG-1064", true);
        c.expect("planned-mg-known", known.defects.empty(), known.defects.empty() ? "" : known.defects.front());
        const Audit unknown = planned("MG-065", "MG-1065", true);
        c.expect("planned-mg-unknown", has(unknown.defects, "bad_planned legacy midigenesis generate") &&
                                           has(unknown.defects, "bad_planned planned_commands song"),
                 "an MG id the ledger does not list is refused (map and planned_commands)");
        for (const std::string bad : {"MG-64", "MG-12345", "MG-06x", "mg-064", "MG064", "MG-064 ", "R6-0640", "X6-064", ""}) {
            const Audit a = planned(bad, "R6-064", true);
            c.expect("planned-garbage " + bad, has(a.defects, "bad_planned legacy midigenesis generate"), "a malformed planned value is refused");
        }
        const Audit noLedger = planned("MG-065", "MG-1065", false);
        c.expect("planned-mg-no-ledger", noLedger.defects.empty(), "without a readable ledger an MG id is checked by form only");
        c.expect("planned-garbage-no-ledger", has(planned("MG-6", "R6-064", false).defects, "bad_planned legacy midigenesis generate"),
                 "without a ledger a malformed MG id is still refused");
        Inputs real = planted();
        real.ledgerIds.reset();
        real.ledgerProblem = "no features array";
        const Audit missing = generate(real);
        c.expect("ledger-missing-real-run", has(missing.defects, "ledger .autonomy/ledger.json has no readable features array"),
                 "a real run without a readable ledger is a defect");
    }
    {
        // MG-1860: a planned value naming a passed feature (row or planned_commands entry) is refused; a pending one is not.
        Inputs in = planted();
        in.passedIds = {"MG-1064"};
        in.map["legacy"]["midigenesis generate"] = "planned:MG-064";
        in.map["planned_commands"]["song"] = "MG-064";
        c.expect("planned-pending-accepted", generate(in).defects.empty(), "a pending planned feature is accepted");
        in.map["legacy"]["midigenesis generate"] = "planned:MG-1064";
        in.map["planned_commands"]["unused words"] = "MG-1064";
        const Audit a = generate(in);
        c.expect("planned-passed-row", has(a.defects, "planned_passed legacy midigenesis generate: 'MG-1064' has passed"),
                 "a planned row naming a passed feature");
        c.expect("planned-passed-command", has(a.defects, "planned_passed planned_commands unused words: 'MG-1064' has passed"),
                 "a planned_commands entry naming a passed feature, used by no row");
        Inputs relabel = planted();
        relabel.map["legacy"]["midigenesis generate"] = "studio:render";
        c.expect("relabel-without-command", has(generate(relabel).defects, "unknown_command legacy midigenesis generate"),
                 "a planned row relabelled studio with no such command");
    }
    {
        Inputs in = planted();
        in.experiments += "## E02\nUses `midigenesis mgl compile` and `studio lab arm`.\n";
        const Audit a = generate(in);
        c.expect("violation-counted", a.json["summary"]["violations"].asInt() == 1 && a.md.find("| E02 | `midigenesis mgl compile` |") != std::string::npos,
                 "a legacy command in an entry is a listed, counted violation");
        c.expect("no-instrument", has(a.defects, "no_instrument E02 `studio lab arm`"), "a studio command with neither command nor planned feature");
        std::string hidden = a.md;
        const std::string line = "| E02 | `midigenesis mgl compile` | midigenesis mgl compile |\n";
        if (auto p = hidden.find(line); p != std::string::npos) hidden.erase(p, line.size());
        c.expect("hidden-violation", has(compare(a, a.json.dump(2) + "\n", hidden), "hidden_violation E02"), "a violation removed from the Markdown");
        c.expect("rows-hidden-violation", has(rowsCheck(in, a.json, hidden), "hidden_violation E02"), "the docs check sees it too");
        Json cut = a.json;
        cut["ia"] = Json::array();
        c.expect("rows-missing-ia", has(rowsCheck(in, cut, a.md), "rows IA action:a has no row"), "a committed audit without an IA row");
        c.expect("rows-missing-legacy", [&] {
            Json l = a.json;
            l["legacy"] = Json::array();
            return has(rowsCheck(in, l, a.md), "rows legacy midigenesis generate has no row");
        }(), "a committed audit without a legacy row");
    }
}

}  // namespace
MG_REPO_CHECK(studio_action_audit, "studio-action-audit",
              "studio action audit: IA actions and dialogs, legacy and MCP commands and experiment commands against the studio "
              "catalog (MG-694)",
              run, selfTest);
}  // namespace mg::repo_check
