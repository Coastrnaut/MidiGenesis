// ux-baseline (CTest ux.usability_baseline, ux.usability_baseline_negative): MG-314 usability baseline writer, renderer
// and checker, ported from scripts/ux_baseline.py with the same rules, order and messages (MG-845, R6-269); the negative
// harness tests/scripts/test_ux_baseline.py is folded into --self-test and the MG-303 plan-table reader of
// scripts/task_analysis_check.py it borrowed is ported here.
//   mg_repo_check ux-baseline verify [--json J] [--md M] [--tasks T] [--inventory I]
//   mg_repo_check ux-baseline check  --raw FILE --tool-exit RC [--tool-stderr FILE] [--elapsed-s S] [--runs N] [verify options]
//   mg_repo_check ux-baseline render [--json J]
//   mg_repo_check ux-baseline write  --raw FILE --tool-exit RC [--tool-stderr FILE] --revision R --date D [--json J] [--md M]
// The studio replay tool (tests/tools/ux_baseline.cpp) is started by the CTest driver
// tests/repo_check/drivers/r6-269-tool-check.cmake, never by this program; the driver hands over its stdout (--raw), exit
// code, stderr and elapsed time. `write` adds environment provenance, timing statistics and a keystroke-level-model
// prediction and writes the committed JSON plus its Markdown rendering. `check` compares every count, outcome,
// discoverability flag, assist and probe of the rerun with the committed baseline, then applies `verify` (label,
// Markdown freshness, MG-302 inventory references, agreement with the MG-303 plan tables, derived values, timing
// ceilings, path leaks). Every defect prints one 'DEFECT ...' line; exit 0 ok, 1 defects, 2 usage or unreadable input.
// This is automated measurement, not user research.
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <set>

#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::ErrorKind;
using py::Value;
using ll = long long;

constexpr const char* kUxRel = "docs/lab/engineering/rounds/round3/ux";
// MG-1112: the generated page lives under tests/resources/generated; its inputs stay in kUxRel.
constexpr const char* kUxMdRel = "tests/resources/generated/engineering/rounds/round3/ux/usability-baseline.md";
const std::string kLabel = "automated measurement - not user research";
constexpr ll kPlanRunCeilingMs = 30000;
constexpr ll kCheckTotalCeilingS = 120;
const std::vector<std::string> kLevels = {"novice", "experienced"};
const std::vector<std::pair<std::string, std::string>> kJourneys = {{"J1", "First song"},       {"J2", "Edit"},
                                                                    {"J3", "Revise"},           {"J4", "Pause and resume"},
                                                                    {"J5", "Recover"},          {"J6", "Export"}};
const std::vector<std::string> kProbes = {"J1-F5", "J3-F1", "J4-F2", "J5-F1", "J6-F3"};
const std::vector<std::string> kEnvFields = {"qt_version", "platform",        "compiler", "build_type", "cpu",
                                             "logical_cores", "os", "source_revision", "date"};
const std::vector<std::string> kCountFields = {"steps",        "primary",   "clicks",   "points", "button_presses",
                                               "command_keys", "text_keys", "klm_keys", "dialogs"};
// Keystroke-level model operators in seconds: Kieras (1993), S431, refining Card, Moran and Newell (1980), S430.
const std::vector<std::pair<std::string, double>> kKlm = {{"K", 0.28}, {"P", 1.10}, {"B", 0.10}, {"H", 0.40}, {"M", 1.20}};
const std::map<std::string, std::string> kKlmSources = {
    {"K", "S431 (average non-secretarial typist, 40 wpm; modifier keys count as keystrokes)"},
    {"P", "S431 (average pointing with a mouse)"},
    {"B", "S431 (press or release; a click is BB = 0.20 s)"},
    {"H", "S430, S431 (home hands between mouse and keyboard)"},
    {"M", "S431 (routine mental preparation; S430 used 1.35 s), placed before each primary step"}};
struct Target {
    std::string name, key;
    std::vector<std::string> steps;  // empty: the whole plan
    ll limit;
};
const std::vector<Target> kTargets = {
    {"First song in at most 3 primary actions after setup (compose only)", "J1/experienced", {"E1", "E2", "E3"}, 3},
    {"Active track switch in at most 1 action", "J2/experienced", {"E1"}, 1},
    {"Audition in at most 1 action", "J2/experienced", {"E3"}, 1},
    {"Resume in at most 2 actions", "J4/experienced", {}, 2},
    {"Restore in at most 3 actions", "J5/experienced", {}, 3},
};
// Generator and reproduce commands named in the rendered Markdown. `write` runs through the tool-then-check driver,
// which starts the studio replay, saves its output and passes it to `mg_repo_check ux-baseline write` with the git
// revision and the date (no shell redirection, so the saved output stays UTF-8).
constexpr const char* kGeneratedBy = "mg_repo_check ux-baseline write";
constexpr const char* kReproduce =
    "$env:QT_QPA_PLATFORM = \"offscreen\"\n"
    "cmake -DMG_RC_EXE=<build>/Release/mg_repo_check.exe -DMG_RC_CHECK=ux-baseline -DMG_RC_ROOT=. "
    "-DMG_RC_TOOL=<build>/Release/mg_studio_tests.exe -DMG_RC_TOOL_ARGC=5 -DMG_RC_TOOL_ARG0=ux_baseline "
    "-DMG_RC_TOOL_ARG1=--plan -DMG_RC_TOOL_ARG2=tests/fixtures/mgl/workbench/plan.mgl -DMG_RC_TOOL_ARG3=--runs "
    "-DMG_RC_TOOL_ARG4=10 -DMG_RC_ARGC=1 -DMG_RC_ARG0=write -DMG_RC_ADD_REVISION=ON -DMG_RC_GIT=git -DMG_RC_ADD_DATE=ON "
    "-P tests/repo_check/drivers/r6-269-tool-check.cmake";

Value I(ll v) { return Value::integer(v); }
Value Sv(std::string s) { return Value::string(std::move(s)); }

// ---------------------------------------------------------------------------------------------- MG-303 tables
// Port of task_analysis_check.parse (journeys with their novice and experienced plan tables).
std::vector<std::string> cells(const std::string& line) {
    std::string s = py::strip(line);
    while (!s.empty() && s.front() == '|') s.erase(0, 1);
    while (!s.empty() && s.back() == '|') s.pop_back();
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto bar = s.find('|', start);
        out.push_back(py::strip(s.substr(start, bar == std::string::npos ? std::string::npos : bar - start)));
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    return out;
}

using Table = std::vector<std::vector<std::string>>;

Table tableAfter(const std::vector<std::string>& lines, std::size_t start) {
    std::size_t i = start;
    while (i < lines.size() && !py::startsWith(lines[i], "|")) {
        if (py::startsWith(lines[i], "#") && i > start) return {};
        ++i;
    }
    Table rows;
    while (i < lines.size() && py::startsWith(lines[i], "|")) rows.push_back(cells(lines[i++]));
    if (rows.size() < 2) return {};
    return Table(rows.begin() + 2, rows.end());
}

struct Journey {
    Table novice, experienced;
    const Table& level(const std::string& l) const { return l == "novice" ? novice : experienced; }
};

// {journey number: tables} in document order of first appearance (later duplicate sections overwrite).
std::vector<std::pair<ll, Journey>> parseJourneys(const std::string& textIn) {
    const std::string text = py::replaceAll(textIn, "\r\n", "\n");
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (;;) {
        const auto nl = text.find('\n', start);
        lines.push_back(text.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    // heads: ^## (.+?)\s*$
    std::vector<std::pair<std::size_t, std::string>> heads;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!py::startsWith(lines[i], "## ")) continue;
        const std::string rest = lines[i].substr(3);
        if (rest.empty()) continue;
        const auto cps = py::codepoints(rest);
        std::size_t e = cps.size();
        while (e > 1 && py::isSpace(cps[e - 1])) --e;
        std::string title;
        for (std::size_t k = 0; k < e; ++k) py::appendUtf8(title, cps[k]);
        heads.emplace_back(i, title);
    }
    std::vector<std::pair<std::string, std::pair<std::size_t, std::size_t>>> sections;
    for (std::size_t k = 0; k < heads.size(); ++k) {
        const std::size_t end = k + 1 < heads.size() ? heads[k + 1].first : lines.size();
        auto it = std::find_if(sections.begin(), sections.end(), [&](const auto& s) { return s.first == heads[k].second; });
        if (it != sections.end()) it->second = {heads[k].first, end};
        else sections.push_back({heads[k].second, {heads[k].first, end}});
    }
    std::vector<std::pair<ll, Journey>> out;
    for (const auto& [title, range] : sections) {
        // ^J(\d) (.+)$
        if (title.size() < 4 || title[0] != 'J' || !std::isdigit(static_cast<unsigned char>(title[1])) || title[2] != ' ') continue;
        const ll n = title[1] - '0';
        const std::vector<std::string> body(lines.begin() + static_cast<std::ptrdiff_t>(range.first),
                                            lines.begin() + static_cast<std::ptrdiff_t>(range.second));
        Journey j;
        for (std::size_t idx = 0; idx < body.size(); ++idx) {
            if (py::startsWith(body[idx], "### Novice plan")) j.novice = tableAfter(body, idx);
            else if (py::startsWith(body[idx], "### Experienced plan")) j.experienced = tableAfter(body, idx);
        }
        auto it = std::find_if(out.begin(), out.end(), [&](const auto& p) { return p.first == n; });
        if (it != out.end()) it->second = j;
        else out.emplace_back(n, j);
    }
    return out;
}

// REF_RE.findall: `((?:menu|action|dock|control|dialog|shortcut):[^`\n]+)`
std::vector<std::string> findRefs(const std::string& s) {
    static const std::vector<std::string> kinds = {"menu:", "action:", "dock:", "control:", "dialog:", "shortcut:"};
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] != '`') {
            ++i;
            continue;
        }
        bool matched = false;
        for (const auto& k : kinds) {
            if (s.compare(i + 1, k.size(), k) != 0) continue;
            std::size_t j = i + 1 + k.size();
            const std::size_t bodyStart = j;
            while (j < s.size() && s[j] != '`' && s[j] != '\n') ++j;
            if (j > bodyStart && j < s.size() && s[j] == '`') {
                out.push_back(s.substr(i + 1, j - i - 1));
                i = j + 1;
                matched = true;
            }
            break;
        }
        if (!matched) ++i;
    }
    return out;
}

struct ExpStep {
    std::string id;
    std::vector<std::string> refs;
    bool primary;
};

std::map<std::string, std::vector<ExpStep>> mg303Plans(const std::string& text) {
    std::map<std::string, std::vector<ExpStep>> out;
    for (const auto& [n, j] : parseJourneys(text))
        for (const auto& level : kLevels) {
            std::vector<ExpStep> steps;
            for (const auto& r : j.level(level))
                if (r.size() == 5) steps.push_back({r[0], findRefs(r[2]), r[4] == "yes"});
            out["J" + std::to_string(n) + "/" + level] = steps;
        }
    return out;
}

std::set<std::string> inventoryIds(const Value& inv) {
    std::set<std::string> ids;
    for (const char* sec : {"menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"}) {
        const Value list = inv.get(sec, Value::array());
        for (const auto& x : list.items()) {
            const Value& id = x["id"];
            if (id.isStr()) ids.insert(id.str());
        }
    }
    return ids;
}

// ---------------------------------------------------------------------------------------------- derived values
std::string planKey(const Value& p) { return py::str(p["journey"]) + "/" + py::str(p["level"]); }

// sum() of numbers starting from 0 (int unless a float is involved).
Value pySum(const std::vector<Value>& vals) {
    bool isFloat = false;
    ll si = 0;
    double sd = 0;
    for (const auto& v : vals) {
        if (!v.isNumber()) py::raise(ErrorKind::Type, "unsupported operand type(s) for +: 'int' and '" + v.typeName() + "'");
        if (!isFloat && v.isFloat()) {
            isFloat = true;
            sd = static_cast<double>(si);
        }
        if (isFloat) sd += v.real();
        else si += v.integer();
    }
    return isFloat ? Value::real(sd) : Value::integer(si);
}

// Iterating gestures: a string yields its characters, a list its items.
std::vector<Value> gestureItems(const Value& g) {
    std::vector<Value> out;
    if (g.isStr()) {
        for (char32_t c : py::codepoints(g.str())) {
            std::string s;
            py::appendUtf8(s, c);
            out.push_back(Value::string(s));
        }
    } else {
        out = g.items();
    }
    return out;
}

Value klmOf(const Value& plan) {
    std::vector<std::pair<std::string, ll>> ops;
    for (const auto& [k, v] : kKlm) ops.emplace_back(k, 0);
    const auto bump = [&](const Value& key) {
        for (auto& o : ops)
            if (key.isStr() && o.first == key.str()) {
                ++o.second;
                return;
            }
        py::raise(ErrorKind::Key, py::repr(key));
    };
    std::string hand = "mouse";
    for (const auto& s : plan["steps"].items()) {
        if (s["primary"].truthy()) bump(Sv("M"));
        for (const auto& g : gestureItems(s["gestures"])) {
            const std::string dev = g.isStr() && g.str() == "K" ? "keyboard" : "mouse";
            if (dev != hand) {
                bump(Sv("H"));
                hand = dev;
            }
            bump(g);
        }
    }
    // round(sum(KLM[k] * v for k, v in ops.items()), 2): 0 (int) plus floats in operator order.
    double secs = 0;
    for (std::size_t i = 0; i < ops.size(); ++i) secs += kKlm[i].second * static_cast<double>(ops[i].second);
    Value operators = Value::object();
    for (const auto& [k, v] : ops) operators.set(k, I(v));
    Value out = Value::object();
    out.set("seconds", Value::real(py::round(secs, 2)));
    out.set("operators", operators);
    return out;
}

Value roundValue(const Value& v, int n) { return v.isFloat() ? Value::real(py::round(v.real(), n)) : v; }

Value stats(const Value& samplesV) {
    const auto& samples = samplesV.items();
    Value out = Value::object();
    if (samples.empty()) {
        for (const char* k : {"samples", "min", "median", "max", "stdev"}) out.set(k, I(0));
        return out;
    }
    for (const auto& s : samples)
        if (!s.isNumber()) py::raise(ErrorKind::Type, "can't convert type '" + s.typeName() + "' to numerator/denominator");
    const Value* mn = &samples[0];
    const Value* mx = &samples[0];
    for (const auto& s : samples) {
        if (py::less(s, *mn)) mn = &s;
        if (py::less(*mx, s)) mx = &s;
    }
    std::vector<Value> sorted = samples;
    std::stable_sort(sorted.begin(), sorted.end(), [](const Value& a, const Value& b) { return py::less(a, b); });
    const std::size_t n = sorted.size();
    Value median = n % 2 == 1 ? sorted[n / 2] : Value::real((sorted[n / 2 - 1].real() + sorted[n / 2].real()) / 2);
    double mean = 0;
    for (const auto& s : samples) mean += s.real();
    mean /= static_cast<double>(n);
    double ss = 0, comp = 0;
    for (const auto& s : samples) comp += s.real() - mean;
    for (const auto& s : samples) {
        const double d = s.real() - mean;
        ss += d * d;
    }
    ss -= comp * comp / static_cast<double>(n);
    const double stdev = std::sqrt(std::max(0.0, ss / static_cast<double>(n)));
    out.set("samples", I(static_cast<ll>(n)));
    out.set("min", roundValue(*mn, 1));
    out.set("median", roundValue(median, 1));
    out.set("max", roundValue(*mx, 1));
    out.set("stdev", Value::real(py::round(stdev, 1)));
    return out;
}

Value targetsOf(const std::vector<Value>& plans) {
    std::vector<std::pair<std::string, const Value*>> by;
    for (const auto& p : plans) {
        const std::string k = planKey(p);
        auto it = std::find_if(by.begin(), by.end(), [&](const auto& b) { return b.first == k; });
        if (it != by.end()) it->second = &p;
        else by.emplace_back(k, &p);
    }
    Value rows = Value::array();
    for (const auto& t : kTargets) {
        auto it = std::find_if(by.begin(), by.end(), [&](const auto& b) { return b.first == t.key; });
        if (it == by.end()) continue;
        const Value& p = *it->second;
        Value measured;
        if (t.steps.empty()) {
            measured = p["totals"]["primary"];
        } else {
            std::vector<Value> vals;
            for (const auto& s : p["steps"].items())
                if (s["id"].isStr() && std::find(t.steps.begin(), t.steps.end(), s["id"].str()) != t.steps.end())
                    vals.push_back(s["counts"]["primary"]);
            measured = pySum(vals);
        }
        std::string verdict;
        if (p["outcome"].isStr() && p["outcome"].str() == "not_possible") verdict = "not possible today";
        else verdict = !py::less(I(t.limit), measured) ? "met" : "not met";
        Value row = Value::object();
        row.set("target", Sv(t.name));
        row.set("plan", Sv(t.key));
        if (t.steps.empty()) {
            row.set("steps", Sv("all"));
        } else {
            Value st = Value::array();
            for (const auto& s : t.steps) st.push(Sv(s));
            row.set("steps", st);
        }
        row.set("limit", I(t.limit));
        row.set("measured_primary", measured);
        row.set("verdict", Sv(verdict));
        rows.push(row);
    }
    return rows;
}

Value buildBaseline(const Value& raw, const std::string& revision, const std::string& date) {
    Value base = Value::object();
    base.set("feature", Sv("MG-314"));
    base.set("label", Sv(kLabel));
    base.set("schema", I(1));
    base.set("method", Sv("Scripted replay of the MG-303 journeys on the real studio window (offscreen) with synthetic "
                          "QTest input; counts are the input events the script delivered and the dialogs that opened; "
                          "times are software wall-clock times without human think time."));
    base.set("runs", raw["runs"]);
    Value env = raw["environment"];
    if (!env.isObj()) py::raise(ErrorKind::Type, "environment is not a dict");
    base.set("environment", env);
    Value ceilings = Value::object();
    ceilings.set("plan_run_ms", I(kPlanRunCeilingMs));
    ceilings.set("check_total_s", I(kCheckTotalCeilingS));
    base.set("ceilings", ceilings);
    Value klm = Value::object();
    for (const auto& [k, v] : kKlm) {
        Value e = Value::object();
        e.set("seconds", Value::real(v));
        e.set("source", Sv(kKlmSources.at(k)));
        klm.set(k, e);
    }
    base.set("klm_constants", klm);
    base["environment"].set("source_revision", Sv(revision));
    base["environment"].set("date", Sv(date));
    Value plans = Value::array();
    for (const auto& p : raw["plans"].items()) {
        Value q = p;
        q.set("timing", stats(p["elapsed_ms"]));
        q.set("setup_timing", stats(p["setup_ms"]));
        q.set("klm", klmOf(p));
        plans.push(q);
    }
    base.set("plans", plans);
    base.set("probes", raw["probes"]);
    base.set("targets", targetsOf(base["plans"].items()));
    return base;
}

// ---------------------------------------------------------------------------------------------- rendering
std::string yn(const Value& b) { return b.truthy() ? "yes" : "no"; }
std::string cell(const Value& v) { return py::replaceAll(py::replaceAll(py::str(v), "|", "\\|"), "\n", " "); }
std::string journeyName(const Value& j) {
    if (j.isStr())
        for (const auto& [k, n] : kJourneys)
            if (k == j.str()) return n;
    return "";
}

std::string render(const Value& base) {
    const Value& env = base["environment"];
    std::vector<std::string> L;
    const auto add = [&](const std::string& s) { L.push_back(s); };
    add("# MG-314 Usability baseline");
    add("");
    add("**" + std::string(1, static_cast<char>(std::toupper(kLabel[0]))) + kLabel.substr(1) +
        ".** No person took part. The studio was driven by a script with synthetic mouse and keyboard events, so these "
        "numbers describe the software under a fixed script, not how people use it.");
    add("");
    add(std::string("Generated by `") + kGeneratedBy + "` from `" + py::str(base["feature"]) +
        "` measurements; do not edit by hand. Journeys and step ids come from the [MG-303 task analysis](../../../../../../../docs/lab/engineering/rounds/round3/ux/task-analysis.md); "
        "control ids come from the [MG-302 inventory](inventory.md). Research note: "
        "[mg-314-usability-baseline.md](../../../../../../../docs/lab/engineering/rounds/round3/research/mg-314-usability-baseline.md).");
    add("");
    add("## Method");
    add("");
    add(py::str(base["method"]));
    add("");
    add("- Each plan runs in a fresh studio window with temporary settings, journal, library and output folders, an empty "
        "in-memory credential store, no audio device and no network. Preconditions (for example an existing song or a "
        "written recovery journal) are prepared before timing starts and are not counted.");
    add("- *Primary* steps follow the MG-303 tables. *Clicks* count mouse button presses (a double-click is 2). *Command "
        "keys* count key chords such as Ctrl+G or Enter; *text keys* count typed characters. *Dialogs* count dialog windows "
        "that opened. An *assist* is a hidden panel the harness had to raise so a step could run; a person would have to "
        "find it first.");
    add("- Discoverability is read when a step starts: *visible* (the control is on screen, or the command is in a top-level "
        "menu), *via menu*, *hidden* (in a closed panel or an unraised tab), *accessible name* and *shortcut*.");
    add("- Time runs from the first input event to the moment the step's end condition holds, including waits for background "
        "jobs. Window construction is timed separately. Ceiling: " +
        py::str(base["ceilings"]["plan_run_ms"]) + " ms per plan run; below it times are reported, never asserted.");
    add("- *KLM* is a keystroke-level-model **prediction** of expert, error-free human time (S430, S431), not a measurement. "
        "It adds operator times for the recorded gestures and one mental operator before each primary step; system waits "
        "are not included. S430 reports about 21% prediction error for single tasks.");
    add("- Harness adjustments (not counted as user input): the offscreen platform does not hand activation back to the "
        "studio window when a modal dialog closes, so the harness reactivates it before a shortcut, as a desktop window "
        "manager would. In J2 N4 a synthetic double-click selected the chord cell but did not open its editor, so the "
        "measured path is click the cell and type the new symbol (the first key opens the editor), which the table also "
        "supports for people. File dialogs open in the run's output folder.");
    add("");
    add("## Environment");
    add("");
    add("| Field | Value |");
    add("|---|---|");
    for (const char* k : {"cpu", "logical_cores", "os", "build_type", "compiler", "qt_version", "platform", "source_revision", "date"})
        add(std::string("| ") + k + " | " + cell(env.get(k, Sv(""))) + " |");
    add("| runs per plan | " + py::str(base["runs"]) + " |");
    add("");
    add("## Summary");
    add("");
    add("| Journey | Level | Outcome | Steps | Primary | Clicks | Command keys | Text keys | Dialogs | Assists | Median ms | Min ms "
        "| Max ms | Stdev ms | KLM s (model) |");
    add("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|");
    for (const auto& p : base["plans"].items()) {
        const Value &t = p["timing"], &c = p["totals"];
        add("| " + py::str(p["journey"]) + " " + journeyName(p["journey"]) + " | " + py::str(p["level"]) + " | " +
            py::str(p["outcome"]) + " | " + py::str(c["steps"]) + " | " + py::str(c["primary"]) + " | " + py::str(c["clicks"]) +
            " | " + py::str(c["command_keys"]) + " | " + py::str(c["text_keys"]) + " | " + py::str(c["dialogs"]) + " | " +
            py::str(p["assists"]) + " | " + py::str(t["median"]) + " | " + py::str(t["min"]) + " | " + py::str(t["max"]) + " | " +
            py::str(t["stdev"]) + " | " + py::str(p["klm"]["seconds"]) + " |");
    }
    add("");
    add("## Round 3 targets");
    add("");
    add("Targets from AutoCreator section 7, compared with the measured primary actions.");
    add("");
    add("| Target | Plan | Steps | Limit | Measured primary | Verdict |");
    add("|---|---|---|---|---|---|");
    for (const auto& r : base["targets"].items()) {
        std::string steps;
        if (r["steps"].isStr()) {
            steps = r["steps"].str();
        } else {
            const auto& sv = r["steps"].items();
            for (std::size_t i = 0; i < sv.size(); ++i) steps += (i ? " " : "") + sv[i].str();
        }
        add("| " + cell(r["target"]) + " | " + py::str(r["plan"]) + " | " + steps + " | " + py::str(r["limit"]) + " | " +
            py::str(r["measured_primary"]) + " | " + py::str(r["verdict"]) + " |");
    }
    add("");
    add("## Failure probes");
    add("");
    add("MG-303 failure points replayed by the script. *Reproduced* means the scripted action showed the effect MG-303 "
        "describes.");
    add("");
    add("| Probe | Action | Observed | Reproduced |");
    add("|---|---|---|---|");
    for (const auto& pr : base["probes"].items())
        add("| " + py::str(pr["id"]) + " | " + cell(pr["action"]) + " | " + cell(pr["observed"]) + " | " + yn(pr["reproduced"]) + " |");
    add("");
    add("## Steps");
    for (const auto& p : base["plans"].items()) {
        add("");
        add("### " + py::str(p["journey"]) + " " + journeyName(p["journey"]) + ", " + py::str(p["level"]));
        add("");
        std::string ops;
        const Value& opv = p["klm"]["operators"];
        for (std::size_t i = 0; i < opv.keys().size(); ++i) ops += (i ? ", " : "") + opv.keys()[i] + " " + py::str(opv.values()[i]);
        add("Outcome: **" + py::str(p["outcome"]) + "**. Evidence: " + cell(p["evidence"]) + ". Setup median " +
            py::str(p["setup_timing"]["median"]) + " ms. KLM operators: " + ops + ".");
        add("");
        add("| Step | Method | Primary | Clicks | Command keys | Text keys | Dialogs | Visible | Via menu | Hidden | Accessible name "
            "| Shortcut | Assist | References |");
        add("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|");
        for (const auto& s : p["steps"].items()) {
            const Value &c = s["counts"], &d = s["discoverability"];
            std::string refs;
            const auto& rv = s["refs"].items();
            for (std::size_t i = 0; i < rv.size(); ++i) refs += (i ? " " : "") + std::string("`") + py::str(rv[i]) + "`";
            const std::string assist = cell(s["assist"]);
            add("| " + py::str(s["id"]) + " | " + py::str(s["method"]) + " | " + yn(s["primary"]) + " | " + py::str(c["clicks"]) +
                " | " + py::str(c["command_keys"]) + " | " + py::str(c["text_keys"]) + " | " + py::str(c["dialogs"]) + " | " +
                yn(d["visible"]) + " | " + yn(d["via_menu"]) + " | " + yn(d["hidden"]) + " | " + yn(d["accessible_name"]) + " | " +
                yn(d["shortcut"]) + " | " + (assist.empty() ? std::string("-") : assist) + " | " + refs + " |");
        }
    }
    add("");
    add("## KLM operator values");
    add("");
    add("| Operator | Seconds | Source |");
    add("|---|---|---|");
    const Value& kc = base["klm_constants"];
    for (std::size_t i = 0; i < kc.keys().size(); ++i)
        add("| " + kc.keys()[i] + " | " + py::str(kc.values()[i]["seconds"]) + " | " + cell(kc.values()[i]["source"]) + " |");
    add("");
    add("## What this measurement cannot show");
    add("");
    add("- Whether people can find, learn or understand these paths: the script already knows every step (S434).");
    add("- Human task time: there is no reading, searching, thinking or hesitation; the KLM column is a model.");
    add("- Errors people make: the script makes none, so error counts here are script errors (0) and replayed failure "
        "points, not observed mistakes.");
    add("- Satisfaction, trust or musical quality, and whether playback sounded right (no audio device was used).");
    add("- Behaviour on other hosts, screen sizes, DPI settings or with assistive technology.");
    add("");
    add("## Reproduce");
    add("");
    add("```powershell");
    add("cmake --build --preset windows-msvc-release --target mg_studio_tests mg_repo_check -j 16");
    add(kReproduce);
    add("ctest --preset windows-msvc-release -R \"^ux\\.usability_baseline\"");
    add("```");
    add("");
    std::string out;
    for (std::size_t i = 0; i < L.size(); ++i) out += (i ? "\n" : "") + L[i];
    return out;
}

// ---------------------------------------------------------------------------------------------- checking
bool isLeakAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isLocal(char c) {
    return isLeakAlpha(c) || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '%' || c == '+' || c == '-';
}
bool isDomain(char c) { return isLeakAlpha(c) || (c >= '0' && c <= '9') || c == '.' || c == '-'; }
bool isSlash(char c) { return c == '\\' || c == '/'; }
bool ieq(std::string_view s, std::size_t at, std::string_view word) {
    if (at + word.size() > s.size()) return false;
    for (std::size_t k = 0; k < word.size(); ++k)
        if (std::tolower(static_cast<unsigned char>(s[at + k])) != word[k]) return false;
    return true;
}

// LEAK_RE.search: (?i)([a-z]:[\\/]+users[\\/]|/home/|appdata|[\\/]temp[\\/]|[a-z0-9._%+-]+@[a-z0-9.-]+\.[a-z]{2,})
std::optional<std::string> leakSearch(std::string_view s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (isLeakAlpha(s[i]) && i + 1 < s.size() && s[i + 1] == ':') {
            std::size_t j = i + 2;
            while (j < s.size() && isSlash(s[j])) ++j;
            if (j > i + 2 && ieq(s, j, "users") && j + 5 < s.size() && isSlash(s[j + 5])) return std::string(s.substr(i, j + 6 - i));
        }
        if (s.compare(i, 6, "/home/") == 0) return std::string(s.substr(i, 6));
        if (ieq(s, i, "appdata")) return std::string(s.substr(i, 7));
        if (isSlash(s[i]) && ieq(s, i + 1, "temp") && i + 5 < s.size() && isSlash(s[i + 5])) return std::string(s.substr(i, 6));
        if (isLocal(s[i])) {
            std::size_t j = i;
            while (j < s.size() && isLocal(s[j])) ++j;
            if (j < s.size() && s[j] == '@') {
                const std::size_t d = j + 1;
                std::size_t r = d;
                while (r < s.size() && isDomain(s[r])) ++r;
                for (std::size_t k = r; k-- > d + 1;) {
                    if (s[k] != '.') continue;
                    std::size_t m = k + 1;
                    while (m < s.size() && isLeakAlpha(s[m])) ++m;
                    if (m - (k + 1) >= 2) return std::string(s.substr(i, m - i));
                }
            }
        }
    }
    return std::nullopt;
}

std::string reprStrList(const std::vector<std::string>& v) { return py::reprList(v); }

std::vector<std::string> verify(const Value& base, const std::string& md, const std::string& tasksText, const Value& inventory) {
    std::vector<std::string> errs;
    if (!(base.get("label").isStr() && base.get("label").str() == kLabel))
        errs.push_back("DEFECT label: JSON label must be '" + kLabel + "'");
    if (py::replaceAll(md, "Automated measurement", "automated measurement").find(kLabel) == std::string::npos)
        errs.push_back("DEFECT label: Markdown does not carry the label");
    const Value env = base.get("environment", Value::object());
    for (const auto& f : kEnvFields) {
        const Value* v = env.find(f);
        if (!v || py::eq(*v, Sv("")) || v->isNull()) errs.push_back("DEFECT environment: field '" + f + "' missing");
    }
    const auto ids = inventoryIds(inventory);
    const auto expected = mg303Plans(tasksText);
    const Value plansV = base.get("plans", Value::array());
    std::vector<std::pair<std::string, const Value*>> plans;
    for (const auto& p : plansV.items()) {
        const std::string k = planKey(p);
        auto it = std::find_if(plans.begin(), plans.end(), [&](const auto& b) { return b.first == k; });
        if (it != plans.end()) it->second = &p;
        else plans.emplace_back(k, &p);
    }
    const Value runs = base.get("runs", I(0));
    for (const auto& [j, jname] : kJourneys) {
        (void)jname;
        for (const auto& level : kLevels) {
            const std::string key = j + "/" + level;
            auto pit = std::find_if(plans.begin(), plans.end(), [&](const auto& b) { return b.first == key; });
            if (pit == plans.end()) {
                errs.push_back("DEFECT " + key + ": plan missing");
                continue;
            }
            const Value& p = *pit->second;
            const Value outcome = p.get("outcome");
            if (!(outcome.isStr() && (outcome.str() == "completed" || outcome.str() == "not_possible")))
                errs.push_back("DEFECT " + key + ": outcome '" + py::str(outcome) + "' (script error or unknown)");
            const auto eit = expected.find(key);
            const std::vector<ExpStep> exp = eit == expected.end() ? std::vector<ExpStep>{} : eit->second;
            const auto& steps = p["steps"].items();
            std::vector<Value> got;
            for (const auto& s : steps) got.push_back(s["id"]);
            std::vector<std::string> expIds;
            Value expIdsV = Value::array();
            for (const auto& e : exp) {
                expIds.push_back(e.id);
                expIdsV.push(Sv(e.id));
            }
            if (!py::eq(Value::array(got), expIdsV))
                errs.push_back("DEFECT " + key + ": step ids " + py::str(Value::array(got)) + " differ from MG-303 " + reprStrList(expIds));
            for (std::size_t i = 0; i < steps.size() && i < exp.size(); ++i) {
                const Value& s = steps[i];
                const ExpStep& e = exp[i];
                if (!py::eq(s["id"], Sv(e.id))) continue;
                std::vector<Value> sr = s["refs"].items();
                std::stable_sort(sr.begin(), sr.end(), [](const Value& a, const Value& b) { return py::less(a, b); });
                std::vector<std::string> er = e.refs;
                std::sort(er.begin(), er.end());
                Value erV = Value::array();
                for (const auto& r : er) erV.push(Sv(r));
                if (!py::eq(Value::array(sr), erV)) errs.push_back("DEFECT " + key + " " + e.id + ": references differ from MG-303");
                if (!py::eq(s["primary"], Value::boolean(e.primary)))
                    errs.push_back("DEFECT " + key + " " + e.id + ": primary flag differs from MG-303");
                const Value& sp = s["primary"];
                if (!sp.isNumber()) py::raise(ErrorKind::Type, "int() argument must be a string or a number");
                const ll asInt = sp.isFloat() ? static_cast<ll>(std::trunc(sp.real())) : sp.integer();
                if (!py::eq(s["counts"]["primary"], I(asInt)))
                    errs.push_back("DEFECT " + key + " " + e.id + ": executed primary count does not match the flag");
            }
            for (const auto& s : steps)
                for (const auto& r : s["refs"].items())
                    if (!(r.isStr() && ids.count(r.str())))
                        errs.push_back("DEFECT " + key + " " + py::str(s["id"]) + ": unknown inventory reference " + py::str(r));
            ll expPrimary = 0;
            for (const auto& e : exp) expPrimary += e.primary ? 1 : 0;
            if (!py::eq(p["totals"]["primary"], I(expPrimary)))
                errs.push_back("DEFECT " + key + ": primary total " + py::str(p["totals"]["primary"]) + " differs from MG-303 summary " +
                               std::to_string(expPrimary));
            for (const auto& f : kCountFields) {
                std::vector<Value> vals;
                for (const auto& s : steps) vals.push_back(s["counts"].get(f, I(0)));
                if (!py::eq(p["totals"].get(f), pySum(vals))) errs.push_back("DEFECT " + key + ": totals." + f + " is not the sum of its steps");
            }
            ll assists = 0;
            for (const auto& s : steps) assists += s.get("assist").truthy() ? 1 : 0;
            if (!py::eq(p.get("assists"), I(assists))) errs.push_back("DEFECT " + key + ": assists do not match the steps");
            const Value elapsed = p.get("elapsed_ms", Value::array());
            if (!py::eq(I(static_cast<ll>(elapsed.size())), runs))
                errs.push_back("DEFECT " + key + ": " + std::to_string(elapsed.size()) + " timing samples, expected " + py::str(runs));
            for (const auto& ms : elapsed.items())
                if (py::less(I(kPlanRunCeilingMs), ms))
                    errs.push_back("DEFECT " + key + ": run took " + py::str(ms) + " ms, ceiling " + std::to_string(kPlanRunCeilingMs) + " ms");
            if (!py::eq(p.get("timing"), stats(elapsed))) errs.push_back("DEFECT " + key + ": timing summary does not match the samples");
            if (!py::eq(p.get("klm"), klmOf(p))) errs.push_back("DEFECT " + key + ": KLM prediction does not match the gestures");
        }
    }
    std::vector<Value> gotProbes;
    const Value probesV = base.get("probes", Value::array());
    for (const auto& pr : probesV.items()) gotProbes.push_back(pr.get("id"));
    for (const auto& pid : kProbes) {
        bool found = false;
        for (const auto& g : gotProbes) found = found || py::eq(g, Sv(pid));
        if (!found) errs.push_back("DEFECT probe " + pid + ": missing");
    }
    if (base.get("plans").truthy() && !py::eq(base.get("targets"), targetsOf(base["plans"].items())))
        errs.push_back("DEFECT targets: target table does not match the measured plans");
    const std::string blob = py::dumps(base, -1, false) + md;
    if (const auto m = leakSearch(blob)) errs.push_back("DEFECT leak: output contains a path or address fragment '" + *m + "'");
    if (md != render(base)) errs.push_back("DEFECT markdown: usability-baseline.md is stale (re-run write)");
    return errs;
}

// Counts, outcomes, discoverability, assists and probes of a fresh tool run against the committed baseline.
std::vector<std::string> compare(const Value& base, const Value& raw) {
    std::vector<std::string> errs;
    if (py::less(raw.get("runs", I(0)), I(1))) errs.push_back("DEFECT rerun: no runs");
    const Value rawPlans = raw.get("plans", Value::array());
    std::vector<std::pair<std::string, const Value*>> now;
    for (const auto& p : rawPlans.items()) {
        const std::string k = planKey(p);
        auto it = std::find_if(now.begin(), now.end(), [&](const auto& b) { return b.first == k; });
        if (it != now.end()) it->second = &p;
        else now.emplace_back(k, &p);
    }
    const Value basePlans = base.get("plans", Value::array());
    for (const auto& p : basePlans.items()) {
        const std::string key = planKey(p);
        auto it = std::find_if(now.begin(), now.end(), [&](const auto& b) { return b.first == key; });
        if (it == now.end()) {
            errs.push_back("DEFECT " + key + ": missing from the rerun");
            continue;
        }
        const Value& q = *it->second;
        if (!py::eq(q["outcome"], p["outcome"]))
            errs.push_back("DEFECT " + key + ": outcome " + py::str(q["outcome"]) + " differs from baseline " + py::str(p["outcome"]));
        if (!py::eq(q["totals"], p["totals"]))
            for (const auto& f : kCountFields)
                if (!py::eq(q["totals"].get(f), p["totals"].get(f)))
                    errs.push_back("DEFECT " + key + ": " + f + " " + py::str(q["totals"].get(f)) + " differs from baseline " +
                                   py::str(p["totals"].get(f)));
        if (!py::eq(q.get("assists"), p.get("assists")))
            errs.push_back("DEFECT " + key + ": assists " + py::str(q.get("assists")) + " differ from baseline " + py::str(p.get("assists")));
        const auto& ps = p["steps"].items();
        const auto& qs = q["steps"].items();
        for (std::size_t i = 0; i < ps.size() && i < qs.size(); ++i) {
            const Value &s = ps[i], &t = qs[i];
            if (!py::eq(s["counts"], t["counts"]) || !py::eq(s["gestures"], t["gestures"]))
                errs.push_back("DEFECT " + key + " " + py::str(s["id"]) + ": step counts differ from baseline");
            if (!py::eq(s["discoverability"], t["discoverability"]))
                errs.push_back("DEFECT " + key + " " + py::str(s["id"]) + ": discoverability differs from baseline");
            if (!py::eq(s.get("assist"), t.get("assist")))
                errs.push_back("DEFECT " + key + " " + py::str(s["id"]) + ": assist differs from baseline");
        }
        if (ps.size() != qs.size()) errs.push_back("DEFECT " + key + ": step count differs from baseline");
        const Value qe = q.get("elapsed_ms", Value::array());
        for (const auto& ms : qe.items())
            if (py::less(I(kPlanRunCeilingMs), ms))
                errs.push_back("DEFECT " + key + ": rerun took " + py::str(ms) + " ms, ceiling " + std::to_string(kPlanRunCeilingMs) + " ms");
    }
    const Value rawProbes = raw.get("probes", Value::array());
    std::vector<std::pair<Value, const Value*>> probes;
    for (const auto& pr : rawProbes.items()) {
        const Value& id = pr["id"];
        auto it = std::find_if(probes.begin(), probes.end(), [&](const auto& b) { return py::eq(b.first, id); });
        if (it != probes.end()) it->second = &pr;
        else probes.emplace_back(id, &pr);
    }
    const Value baseProbes = base.get("probes", Value::array());
    for (const auto& pr : baseProbes.items()) {
        const Value& id = pr["id"];
        auto it = std::find_if(probes.begin(), probes.end(), [&](const auto& b) { return py::eq(b.first, id); });
        if (it == probes.end()) {
            errs.push_back("DEFECT probe " + py::str(id) + ": missing from the rerun");
        } else {
            const Value& q = *it->second;
            if (!py::eq(q["reproduced"], pr["reproduced"]) || !py::eq(q["observed"], pr["observed"]))
                errs.push_back("DEFECT probe " + py::str(id) + ": observation differs from baseline");
        }
    }
    return errs;
}

// ---------------------------------------------------------------------------------------------- entry
struct Options {
    std::string op, json, md, tasks, inventory, raw, toolExit, toolStderr, revision, date, runs;
    std::optional<double> elapsed;
};

std::optional<Options> parse(const Context& ctx) {
    Options o;
    const fs::path ux = ctx.root / pathFromUtf8(kUxRel);
    o.json = utf8(ux / "usability-baseline.json");
    o.md = utf8(ctx.root / pathFromUtf8(kUxMdRel));
    o.tasks = utf8(ux / "task-analysis.md");
    o.inventory = utf8(ux / "inventory.json");
    if (ctx.args.empty()) return std::nullopt;
    o.op = ctx.args[0];
    if (o.op != "write" && o.op != "check" && o.op != "verify" && o.op != "render") return std::nullopt;
    for (std::size_t i = 1; i < ctx.args.size(); ++i) {
        const std::string& k = ctx.args[i];
        if (i + 1 >= ctx.args.size()) return std::nullopt;
        const std::string& v = ctx.args[++i];
        if (k == "--json") o.json = v;
        else if (k == "--md") o.md = v;
        else if (k == "--tasks") o.tasks = v;
        else if (k == "--inventory") o.inventory = v;
        else if (k == "--raw") o.raw = v;
        else if (k == "--tool-exit") o.toolExit = v;
        else if (k == "--tool-stderr") o.toolStderr = v;
        else if (k == "--revision") o.revision = v;
        else if (k == "--date") o.date = v;
        else if (k == "--runs") {
            if (!py::parseInt(v)) return std::nullopt;
            o.runs = std::to_string(*py::parseInt(v));
        } else if (k == "--elapsed-s") {
            o.elapsed = py::parseFloat(v);
            if (!o.elapsed) return std::nullopt;
        } else if (k == "--tool" || k == "--program" || k == "--plan") {
            // accepted for the old command line; the driver runs the tool
        } else {
            return std::nullopt;
        }
    }
    return o;
}

// The tool run handed over by the driver: nullopt plus the old script's failure text when it failed.
std::optional<Value> toolRaw(const Options& o, std::string* failure) {
    if (!o.toolStderr.empty() && o.toolExit != "0") std::cout << py::readText(pathFromUtf8(o.toolStderr)).value_or("");
    if (o.toolExit != "0") {
        *failure = "tool exit " + o.toolExit;
        return std::nullopt;
    }
    const auto text = py::readText(pathFromUtf8(o.raw));
    if (!text) {
        *failure = "[Errno 2] No such file or directory: " + py::reprString(o.raw);
        return std::nullopt;
    }
    std::string err;
    auto v = py::loads(*text, &err);
    if (!v) {
        *failure = err;
        return std::nullopt;
    }
    return v;
}

int run(const Context& ctx) {
    const auto opt = parse(ctx);
    if (!opt) {
        std::cout << "usage: mg_repo_check ux-baseline {write,check,verify,render} [--json J] [--md M] [--tasks T] [--inventory I] "
                     "[--raw FILE --tool-exit RC --tool-stderr FILE --elapsed-s S --runs N --revision R --date D]\n";
        return kExitError;
    }
    const Options& o = *opt;
    if ((o.op == "write" || o.op == "check") && (o.raw.empty() || o.toolExit.empty())) {
        std::cout << "usage: --raw and --tool-exit (from the tool driver) are required for write and check\n";
        return kExitError;
    }
    const auto tasksText = py::readText(pathFromUtf8(o.tasks));
    const auto invText = py::readText(pathFromUtf8(o.inventory));
    if (!tasksText || !invText) {
        std::cout << "ERROR cannot read inputs: [Errno 2] No such file or directory: "
                  << py::reprString(!tasksText ? o.tasks : o.inventory) << "\n";
        return kExitError;
    }
    std::string jerr;
    const auto inventory = py::loads(*invText, &jerr);
    if (!inventory) {
        std::cout << "ERROR cannot read inputs: " << jerr << "\n";
        return kExitError;
    }
    try {
        if (o.op == "write") {
            std::string failure;
            const auto raw = toolRaw(o, &failure);
            if (!raw) {
                std::cout << "ERROR tool failed: " << failure << "\n";
                return kExitDefects;
            }
            const Value base = buildBaseline(*raw, o.revision.empty() ? "unknown" : o.revision, o.date);
            py::writeText(pathFromUtf8(o.json), py::dumps(base, 1, false) + "\n");
            const std::string md = render(base);
            py::writeText(pathFromUtf8(o.md), md);
            const auto errs = verify(base, md, *tasksText, *inventory);
            for (const auto& e : errs) std::cout << e << "\n";
            std::cout << "wrote " << utf8(pathFromUtf8(o.json).filename()) << " and " << utf8(pathFromUtf8(o.md).filename()) << ": "
                      << base["plans"].size() << " plans, " << base["probes"].size() << " probes, " << py::str(base["runs"]) << " runs, "
                      << errs.size() << " defects\n";
            return errs.empty() ? kExitOk : kExitDefects;
        }
        const auto baseText = py::readText(pathFromUtf8(o.json));
        std::optional<Value> base;
        if (baseText) base = py::loads(*baseText, &jerr);
        else jerr = "[Errno 2] No such file or directory: " + py::reprString(o.json);
        if (!base) {
            std::cout << "ERROR cannot read baseline: " << jerr << "\n";
            return kExitError;
        }
        if (o.op == "render") {
            std::cout << render(*base);
            return kExitOk;
        }
        const auto md = py::readText(pathFromUtf8(o.md));
        if (!md) {
            std::cout << "ERROR cannot read Markdown: [Errno 2] No such file or directory: " << py::reprString(o.md) << "\n";
            return kExitError;
        }
        auto errs = verify(*base, *md, *tasksText, *inventory);
        std::string runs = py::str(base->get("runs", I(0)));
        if (o.op == "check") {
            runs = o.runs.empty() || o.runs == "0" ? "3" : o.runs;
            std::string failure;
            const auto raw = toolRaw(o, &failure);
            if (!raw) {
                std::cout << "DEFECT tool: " << failure << "\n";
                return kExitDefects;
            }
            for (auto& e : compare(*base, *raw)) errs.push_back(e);
            if (o.elapsed && *o.elapsed > kCheckTotalCeilingS)
                errs.push_back("DEFECT time: rerun took " + py::fixed(*o.elapsed, 1) + " s, ceiling " + std::to_string(kCheckTotalCeilingS) + " s");
        }
        for (const auto& e : errs) std::cout << e << "\n";
        std::cout << "usability baseline: " << base->get("plans", Value::array()).size() << " plans, "
                  << base->get("probes", Value::array()).size() << " probes, " << runs << " runs, " << errs.size() << " defects\n";
        return errs.empty() ? kExitOk : kExitDefects;
    } catch (const py::Error& e) {
        std::cerr << "Traceback (most recent call last): " << e.what() << "\n";
        return kExitDefects;
    }
}

// ---------------------------------------------------------------------------------------------- planted cases
// The cases of tests/scripts/test_ux_baseline.py: a synthetic baseline built from the MG-303 plan tables verifies
// cleanly; each case mutates one aspect and expects a named DEFECT; rerun drift is caught; the committed baseline verifies.

Value syntheticRaw(const std::string& tasksText, ll runs = 3) {
    static const std::map<std::string, std::string> gesture = {{"menu", "PBB"},   {"button", "PBB"},  {"selection", "PBB"},
                                                               {"dialog", "PBB"}, {"shortcut", "KK"}, {"typing", "KKKK"},
                                                               {"view", ""}};
    const auto mg = mg303Plans(tasksText);
    auto journeys = parseJourneys(py::replaceAll(tasksText, "\r\n", "\n"));
    std::sort(journeys.begin(), journeys.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const auto count = [](const std::string& s, char c) { return static_cast<ll>(std::count(s.begin(), s.end(), c)); };
    Value plans = Value::array();
    for (const auto& [n, j] : journeys)
        for (const auto& level : kLevels) {
            Value steps = Value::array();
            const auto& rows = j.level(level);
            const auto& exp = mg.at("J" + std::to_string(n) + "/" + level);
            for (std::size_t i = 0; i < rows.size() && i < exp.size(); ++i) {
                const auto& row = rows[i];
                const auto& e = exp[i];
                const std::string g = gesture.at(row.at(3));
                Value counts = Value::object();
                counts.set("steps", I(1));
                counts.set("primary", I(e.primary ? 1 : 0));
                counts.set("clicks", I(count(g, 'P')));
                counts.set("points", I(count(g, 'P')));
                counts.set("button_presses", I(count(g, 'B')));
                counts.set("command_keys", I(row[3] == "shortcut" ? 1 : 0));
                counts.set("text_keys", I(row[3] == "typing" ? static_cast<ll>(g.size()) : 0));
                counts.set("klm_keys", I(count(g, 'K')));
                counts.set("dialogs", I(0));
                Value refs = Value::array();
                for (const auto& r : e.refs) refs.push(Sv(r));
                Value disc = Value::object();
                disc.set("visible", Value::boolean(true));
                disc.set("via_menu", Value::boolean(row[3] == "menu"));
                disc.set("hidden", Value::boolean(false));
                disc.set("accessible_name", Value::boolean(true));
                disc.set("shortcut", Value::boolean(false));
                Value s = Value::object();
                s.set("id", Sv(e.id));
                s.set("refs", refs);
                s.set("method", Sv(row[3]));
                s.set("primary", Value::boolean(e.primary));
                s.set("counts", counts);
                s.set("gestures", Sv(g));
                s.set("discoverability", disc);
                s.set("assist", Sv(""));
                steps.push(s);
            }
            Value totals = Value::object();
            for (const auto& f : kCountFields) {
                std::vector<Value> vals;
                for (const auto& s : steps.items()) vals.push_back(s["counts"][f]);
                totals.set(f, pySum(vals));
            }
            Value elapsed = Value::array(), setup = Value::array();
            for (ll k = 0; k < runs; ++k) {
                elapsed.push(Value::real(100.0 + static_cast<double>(k)));
                setup.push(Value::real(50.0));
            }
            Value p = Value::object();
            p.set("journey", Sv("J" + std::to_string(n)));
            p.set("level", Sv(level));
            p.set("outcome", Sv(n == 4 ? "not_possible" : "completed"));
            p.set("evidence", Sv("synthetic"));
            p.set("steps", steps);
            p.set("totals", totals);
            p.set("assists", I(0));
            p.set("errors", Value::array());
            p.set("elapsed_ms", elapsed);
            p.set("setup_ms", setup);
            plans.push(p);
        }
    Value probes = Value::array();
    for (const auto& id : kProbes) {
        Value pr = Value::object();
        pr.set("id", Sv(id));
        pr.set("action", Sv("synthetic"));
        pr.set("observed", Sv("synthetic"));
        pr.set("reproduced", Value::boolean(true));
        probes.push(pr);
    }
    Value env = Value::object();
    env.set("qt_version", Sv("6.x"));
    env.set("platform", Sv("offscreen"));
    env.set("compiler", Sv("MSVC"));
    env.set("build_type", Sv("Release"));
    env.set("cpu", Sv("test cpu"));
    env.set("logical_cores", I(8));
    env.set("os", Sv("Windows"));
    Value raw = Value::object();
    raw.set("tool", Sv("ux_baseline"));
    raw.set("schema", I(1));
    raw.set("runs", I(runs));
    raw.set("environment", env);
    raw.set("plans", plans);
    raw.set("probes", probes);
    return raw;
}

Value& planOf(Value& base, const std::string& key) {
    for (auto& p : base["plans"].items())
        if (planKey(p) == key) return p;
    throw std::runtime_error("no plan " + key);
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path ux = ctx.root / pathFromUtf8(kUxRel);
    const auto tasksText = py::readText(ux / "task-analysis.md");
    const auto invText = py::readText(ux / "inventory.json");
    const auto inventory = invText ? py::loads(*invText) : std::nullopt;
    if (!tasksText || !inventory) {
        c.expect("mg303-inputs-present", false, "task-analysis.md or inventory.json missing below --root");
        return;
    }
    Value raw, base;
    std::string md;
    try {
        raw = syntheticRaw(*tasksText);
        base = buildBaseline(raw, "abc1234", "2026-11-30");
        md = render(base);
    } catch (const std::exception& e) {
        c.expect("synthetic-baseline-builds", false, e.what());
        return;
    }
    const auto verifyOf = [&](const Value& b, const std::string& m) { return verify(b, m, *tasksText, *inventory); };
    const auto has = [](const std::vector<std::string>& errs, const std::string& needle) {
        return std::any_of(errs.begin(), errs.end(), [&](const std::string& e) { return e.find(needle) != std::string::npos; });
    };
    const auto defect = [&](const char* name, const std::function<std::vector<std::string>()>& fn, const std::string& needle) {
        try {
            const auto errs = fn();
            c.expect(name, !errs.empty() && has(errs, needle), "mutation not detected: " + needle);
        } catch (const std::exception& e) {
            c.expect(name, false, e.what());
        }
    };
    // Mutates a copy of the synthetic baseline and verifies it with its own rendering.
    const auto mutated = [&](const std::function<void(Value&)>& fn) {
        Value b = base;
        fn(b);
        return verifyOf(b, render(b));
    };
    {
        const auto errs = verifyOf(base, md);
        c.expect("synthetic_baseline_is_clean", errs.empty(), errs.empty() ? "" : errs[0]);
    }
    defect("missing_label_in_json", [&] { return mutated([](Value& b) { b.set("label", Sv("measurement")); }); }, "DEFECT label");
    defect("missing_label_in_markdown",
           [&] { return verifyOf(base, py::replaceAll(md, "utomated measurement - not user research", "utomated run")); }, "DEFECT label");
    defect("stale_markdown",
           [&] { return verifyOf(base, py::replaceAll(md, "| J1 First song | novice |", "| J1 First song | novice  |")); },
           "DEFECT markdown");
    defect("unknown_inventory_reference",
           [&] {
               return mutated([](Value& b) { planOf(b, "J2/novice")["steps"].at(0).set("refs", Value::array({Sv("dock:dockDoesNotExist")})); });
           },
           "unknown inventory reference");
    defect("step_ids_differ_from_mg303", [&] { return mutated([](Value& b) { planOf(b, "J6/novice")["steps"].items().pop_back(); }); },
           "differ from MG-303");
    defect("primary_flag_differs_from_mg303",
           [&] {
               return mutated([](Value& b) {
                   Value& s = planOf(b, "J1/novice")["steps"].at(0);
                   s.set("primary", Value::boolean(!s["primary"].truthy()));
               });
           },
           "primary flag differs from MG-303");
    defect("primary_total_differs_from_summary",
           [&] {
               return mutated([](Value& b) {
                   Value& t = planOf(b, "J3/novice")["totals"];
                   t.set("primary", I(t["primary"].integer() + 1));
               });
           },
           "differs from MG-303 summary");
    defect("totals_not_sum_of_steps",
           [&] {
               return mutated([](Value& b) {
                   Value& t = planOf(b, "J5/experienced")["totals"];
                   t.set("clicks", I(t["clicks"].integer() + 2));
               });
           },
           "totals.clicks");
    defect("timing_over_ceiling",
           [&] {
               return mutated([](Value& b) {
                   Value& p = planOf(b, "J1/novice");
                   p["elapsed_ms"].at(0) = I(kPlanRunCeilingMs + 1);
                   p.set("timing", stats(p["elapsed_ms"]));
               });
           },
           "ceiling");
    defect("timing_summary_mismatch", [&] { return mutated([](Value& b) { planOf(b, "J2/novice")["timing"].set("median", Value::real(1.0)); }); },
           "timing summary");
    defect("klm_mismatch", [&] { return mutated([](Value& b) { planOf(b, "J2/novice")["klm"].set("seconds", Value::real(0.1)); }); }, "KLM");
    defect("script_error_outcome", [&] { return mutated([](Value& b) { planOf(b, "J6/experienced").set("outcome", Sv("script_error")); }); },
           "outcome 'script_error'");
    defect("missing_environment_field", [&] { return mutated([](Value& b) { b["environment"].erase("cpu"); }); }, "field 'cpu'");
    defect("missing_probe",
           [&] {
               return mutated([](Value& b) {
                   auto& pr = b["probes"].items();
                   pr.erase(pr.begin());
               });
           },
           "DEFECT probe");
    defect("user_path_leak",
           [&] { return mutated([](Value& b) { b["probes"].at(0).set("observed", Sv("wrote C:\\Users\\someone\\song.mgproj")); }); },
           "DEFECT leak");
    defect("targets_table_mismatch", [&] { return mutated([](Value& b) { b["targets"].at(0).set("measured_primary", I(99)); }); },
           "DEFECT targets");
    defect("rerun_count_drift_detected",
           [&] {
               Value r = raw;
               Value& t = planOf(r, "J4/novice")["totals"];
               t.set("clicks", I(t["clicks"].integer() + 1));
               return compare(base, r);
           },
           "clicks");
    try {
        Value r = raw;
        Value& p = planOf(r, "J3/experienced");
        p.set("outcome", Sv("not_possible"));
        p["steps"].at(0)["discoverability"].set("hidden", Value::boolean(true));
        const auto errs = compare(base, r);
        c.expect("rerun_outcome_and_discoverability_drift_detected", has(errs, "outcome") && has(errs, "discoverability"),
                 "outcome or discoverability drift not detected");
    } catch (const std::exception& e) {
        c.expect("rerun_outcome_and_discoverability_drift_detected", false, e.what());
    }
    defect("rerun_probe_drift_detected",
           [&] {
               Value r = raw;
               r["probes"].at(2).set("reproduced", Value::boolean(false));
               return compare(base, r);
           },
           "DEFECT probe");
    try {
        Value r = raw;
        for (auto& p : r["plans"].items())
            for (auto& ms : p["elapsed_ms"].items()) ms = Value::real(ms.real() * 5);
        const auto errs = compare(base, r);
        c.expect("rerun_timing_below_ceiling_is_not_a_defect", errs.empty(), errs.empty() ? "" : errs[0]);
    } catch (const std::exception& e) {
        c.expect("rerun_timing_below_ceiling_is_not_a_defect", false, e.what());
    }
    {
        TempTree t("ux_baseline");
        Value b = base;
        Value& tot = planOf(b, "J1/experienced")["totals"];
        tot.set("dialogs", I(tot["dialogs"].integer() + 1));
        const fs::path j = t.root() / "b.json", m = t.root() / "b.md";
        py::writeText(j, py::dumps(b));
        py::writeText(m, render(b));
        Context vc;
        vc.root = ctx.root;
        vc.args = {"verify", "--json", utf8(j), "--md", utf8(m)};
        const auto o = runCaptured(&run, vc);
        c.expect("cli_verify_reports_defect", o.exit == 1 && o.contains("DEFECT"), "verify on a defective baseline did not exit 1");
    }
    {
        const auto committed = py::readText(ux / "usability-baseline.json");
        const auto committedMd = py::readText(ctx.root / pathFromUtf8(kUxMdRel));
        const auto cb = committed ? py::loads(*committed) : std::nullopt;
        bool ok = cb && committedMd;
        std::string why = ok ? "" : "docs/lab/engineering/rounds/round3/ux/usability-baseline.json is not committed yet";
        if (ok) {
            try {
                const auto errs = verifyOf(*cb, *committedMd);
                ok = errs.empty() && (*cb)["label"].isStr() && (*cb)["label"].str() == kLabel;
                if (!errs.empty()) why = errs[0];
            } catch (const std::exception& e) {
                ok = false;
                why = e.what();
            }
        }
        c.expect("committed_baseline_verifies", ok, why);
    }
    // Rerun through the driver interface: a failed tool and a slow rerun are defects.
    {
        TempTree t("ux_baseline_tool");
        const fs::path rf = t.root() / "raw.json", ef = t.root() / "stderr.txt";
        py::writeText(rf, py::dumps(raw));
        py::writeText(ef, "tool said no\n");
        const fs::path j = t.root() / "b.json", m = t.root() / "b.md";
        py::writeText(j, py::dumps(base));
        py::writeText(m, md);
        const auto runCheck = [&](const std::string& exitCode, const std::string& elapsed) {
            Context cc;
            cc.root = ctx.root;
            cc.args = {"check", "--json", utf8(j), "--md", utf8(m), "--raw", utf8(rf), "--tool-exit", exitCode,
                       "--tool-stderr", utf8(ef), "--elapsed-s", elapsed, "--runs", "3"};
            return runCaptured(&run, cc);
        };
        const auto ok = runCheck("0", "1.5");
        c.expect("check_clean_rerun_passes", ok.exit == 0 && ok.contains("usability baseline: 12 plans, 5 probes, 3 runs, 0 defects"),
                 "clean synthetic rerun did not pass");
        const auto failed = runCheck("3", "1.5");
        c.expect("check_tool_failure_is_a_defect", failed.exit == 1 && failed.contains("DEFECT tool: tool exit 3") &&
                                                       failed.contains("tool said no"),
                 "tool failure not reported");
        const auto slow = runCheck("0", "130.25");
        c.expect("check_slow_rerun_is_a_defect", slow.exit == 1 && slow.contains("DEFECT time: rerun took 130.2 s, ceiling 120 s"),
                 "slow rerun not reported");
    }
}

}  // namespace

MG_REPO_CHECK(ux_baseline, "ux-baseline", "MG-314 usability baseline: write, render, verify and rerun check", run, selfTest);

}  // namespace mg::repo_check
