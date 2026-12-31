// ux-capability (CTest ux.capability_map, ux.capability_map_negative; MG-844): MG-309 capability map
// checker (no orphaned studio feature). Port of scripts/ux_capability_check.py with the same rules and output; the
// planted cases are those of the former tests/scripts/test_ux_capability_check.py.
//   mg_repo_check ux-capability [--root DIR] [--map FILE] [--ia FILE] [--self-test] [--plant DIR]
// Extracts every named action, dock and control from src/gui (ux-gui-inventory), parses
// tools/repo_check/data/ux/capability-map.md and fails on orphans (extracted but unmapped), stale rows
// (mapped but not in source), duplicates, invalid fields and Professional-only rows without an AI-first route. Also
// requires the information architecture document to define the five workspaces, both levels and every global header
// element, and cross-checks an MG-302 inventory JSON (tools/repo_check/data/ux/*inventory*.json) when one
// exists. Exit 0 ok, 1 defects (one 'ERROR <class> <object>: <reason>' line each), 2 unreadable input. No network.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>

#include "repo_check.h"
#include "ux_gui_inventory.h"
#include "ux_json.h"

namespace mg::repo_check::ux {
namespace {

const std::vector<std::string> kHeader = {"Object", "Kind", "Current location", "Workspace", "Level",
                                          "Discovery path", "Steps", "Notes"};
const std::set<std::string> kKinds = {"action", "dock", "control", "control-family", "window", "dialog", "menu"};
const std::set<std::string> kNamedKinds = {"action", "dock", "control", "control-family", "window"};
const std::vector<std::string> kWorkspaces = {"Compose", "Edit", "Arrange", "Analyze", "History"};
const std::set<std::string> kWorkspaceValues = {"Compose", "Edit", "Arrange", "Analyze", "History", "Global"};
const std::set<std::string> kLevels = {"AI-first", "Professional", "Both"};
const std::vector<std::string> kRoutes = {"view", "menu", "level switch", "command search", "ctrl+"};
// A route counts as whole words only: "Preview" is not the View menu (MG-309, FR-006).
bool namesRoute(const std::string& lowPath, const std::string& route) {
    const auto letter = [](char ch) { return ch >= 'a' && ch <= 'z'; };
    for (std::size_t at = lowPath.find(route); at != std::string::npos; at = lowPath.find(route, at + 1)) {
        const std::size_t end = at + route.size();
        if ((at == 0 || !letter(lowPath[at - 1])) && (!letter(route.back()) || end == lowPath.size() || !letter(lowPath[end])))
            return true;
    }
    return false;
}
const std::vector<std::string> kHeaderElements = {"Song and version", "Durable revision", "Save state",
                                                  "Draft or accepted", "Provider and task status", "Transport",
                                                  "Tempo, key and meter"};
const std::vector<std::string> kLevelNames = {"AI-first level", "Professional level"};
// FR-012: provider, credential and budget surfaces are reachable but never shown in the default AI-first view.
const std::vector<std::string> kSensitive = {"Models dock", "Provider studio", "Right dock 'Models'",
                                             "Right dock 'Provider studio'"};
const char* kUxRel = "tools/repo_check/data/ux";

std::vector<std::string> sortedList(const std::set<std::string>& s) { return {s.begin(), s.end()}; }

struct Row {
    std::string object, kind, current, workspace, level, path, steps, notes;
    int line = 0;
};

// s.strip("|").split("|"), each cell stripped.
std::vector<std::string> cellsOf(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && s[b] == '|') ++b;
    while (e > b && s[e - 1] == '|') --e;
    std::vector<std::string> cells;
    std::size_t start = b;
    for (std::size_t k = b; k <= e; ++k) {
        if (k == e || s[k] == '|') {
            cells.push_back(pyStrip(std::string_view(s).substr(start, k - start)));
            start = k + 1;
        }
    }
    return cells;
}

// ROW = ^\|\s*`([^`]+)`\s*\|
bool rowObject(const std::string& s, std::string* obj) {
    if (s.empty() || s[0] != '|') return false;
    std::size_t p = skipSpace(s, 1);
    if (p >= s.size() || s[p] != '`') return false;
    const auto close = s.find('`', p + 1);
    if (close == std::string::npos || close == p + 1) return false;
    const std::size_t q = skipSpace(s, close + 1);
    if (q >= s.size() || s[q] != '|') return false;
    *obj = s.substr(p + 1, close - p - 1);
    return true;
}

std::pair<std::vector<Row>, std::vector<std::string>> parseMap(const std::string& text) {
    std::vector<Row> rows;
    std::vector<std::string> errs;
    bool headerOk = false;
    int n = 0;
    for (const auto& line : splitLines(text)) {
        ++n;
        const std::string s = pyStrip(line);
        if (startsWith(s, "| Object |")) {
            headerOk = cellsOf(s) == kHeader;
            if (!headerOk)
                errs.push_back("ERROR field header: line " + std::to_string(n) + " must be '| " + join(kHeader, " | ") + " |'");
            continue;
        }
        std::string obj;
        if (!rowObject(s, &obj)) continue;
        const auto cells = cellsOf(s);
        if (cells.size() != kHeader.size()) {
            errs.push_back("ERROR field " + obj + ": line " + std::to_string(n) + " has " + std::to_string(cells.size()) +
                           " cells, expected " + std::to_string(kHeader.size()));
            continue;
        }
        rows.push_back(Row{obj, cells[1], cells[2], cells[3], cells[4], cells[5], cells[6], cells[7], n});
    }
    if (!headerOk) errs.push_back("ERROR field header: capability table header not found");
    return {rows, errs};
}

bool inventoryName(const std::string& name) {
    const std::string low = pyLower(name);
    return endsWith(low, ".json") && low.substr(0, low.size() - 5).find("inventory") != std::string::npos;
}

void inventoryNames(const PJ& v, std::set<std::string>& out) {
    if (v.isObj()) {
        for (const auto& [k, x] : v.o) {
            if (k == "objectName" && x.isStr() && !x.s.empty()) out.insert(x.s);
            else inventoryNames(x, out);
        }
    } else if (v.isArr()) {
        for (const auto& x : v.a) inventoryNames(x, out);
    }
}

std::vector<std::size_t> lineStarts(const std::string& t) {
    std::vector<std::size_t> out{0};
    for (std::size_t k = 0; k < t.size(); ++k)
        if (t[k] == '\n') out.push_back(k + 1);
    return out;
}

// ^###\s+<literal>\b (MULTILINE)
bool hasHeading(const std::string& t, const std::string& literal) {
    for (const auto ls : lineStarts(t)) {
        if (t.compare(ls, 3, "###") != 0) continue;
        const std::size_t p = skipSpace(t, ls + 3);
        if (p == ls + 3 || t.compare(p, literal.size(), literal) != 0) continue;
        const std::size_t e = p + literal.size();
        const bool lastWord = isWord(literal.back());
        const bool nextWord = e < t.size() && isWord(t[e]);
        if (lastWord != nextWord) return true;
    }
    return false;
}

// ^\|\s*<literal>\s*\| (MULTILINE)
bool hasHeaderRow(const std::string& t, const std::string& literal) {
    for (const auto ls : lineStarts(t)) {
        if (ls >= t.size() || t[ls] != '|') continue;
        const std::size_t p = skipSpace(t, ls + 1);
        if (t.compare(p, literal.size(), literal) != 0) continue;
        const std::size_t q = skipSpace(t, p + literal.size());
        if (q < t.size() && t[q] == '|') return true;
    }
    return false;
}

// \bS38\d\b|\bS39\d\b
bool citesRound3Source(const std::string& t) {
    for (std::size_t p = t.find('S'); p != std::string::npos; p = t.find('S', p + 1)) {
        if (p > 0 && isWord(t[p - 1])) continue;
        if (p + 3 >= t.size() || t[p + 1] != '3' || (t[p + 2] != '8' && t[p + 2] != '9') || !isDigit(t[p + 3])) continue;
        if (p + 4 < t.size() && isWord(t[p + 4])) continue;
        return true;
    }
    return false;
}

std::vector<std::string> checkIa(const std::string& text) {
    std::vector<std::string> errs;
    for (const auto& w : kWorkspaces)
        if (!hasHeading(text, w + " workspace")) errs.push_back("ERROR ia " + w + ": missing '### " + w + " workspace' section");
    for (const auto& lv : kLevelNames)
        if (!hasHeading(text, lv)) errs.push_back("ERROR ia " + lv + ": missing '### " + lv + "' section");
    for (const auto& h : kHeaderElements)
        if (!hasHeaderRow(text, h)) errs.push_back("ERROR ia header: global header element '" + h + "' not defined");
    if (!citesRound3Source(text)) errs.push_back("ERROR ia sources: no Round 3 source (S380..S399) cited");
    return errs;
}

bool unnamedId(const std::string& o) {  // ^(dialog|menu):[a-z][a-z0-9-]*$
    std::size_t p;
    if (startsWith(o, "dialog:")) p = 7;
    else if (startsWith(o, "menu:")) p = 5;
    else return false;
    if (p >= o.size() || !isLower(o[p])) return false;
    for (std::size_t k = p + 1; k < o.size(); ++k)
        if (!(isLower(o[k]) || isDigit(o[k]) || o[k] == '-')) return false;
    return true;
}

struct Result {
    std::vector<std::string> errs;
    std::size_t rows = 0, extracted = 0;
    std::string invNote;
};

Result check(const fs::path& root, const std::string& mapText, const std::string& iaText) {
    Result res;
    auto& errs = res.errs;
    const auto [items, extErrs] = guiInventory(root);
    for (const auto& e : extErrs) errs.push_back(startsWith(e, "ERROR ") ? "ERROR extractor " + e.substr(6) : e);
    std::map<std::string, const GuiItem*> extracted;
    for (const auto& it : items) extracted[it.objectName] = &it;
    const auto [rows, perrs] = parseMap(mapText);
    errs.insert(errs.end(), perrs.begin(), perrs.end());
    std::set<std::string> allObjects;
    for (const auto& r : rows) allObjects.insert(r.object);
    std::map<std::string, int> seen;
    std::vector<std::string> seenOrder;
    for (const auto& r : rows) {
        const std::string& o = r.object;
        if (seen.count(o)) {
            errs.push_back("ERROR duplicate " + o + ": rows at lines " + std::to_string(seen[o]) + " and " + std::to_string(r.line));
            continue;
        }
        seen[o] = r.line;
        seenOrder.push_back(o);
        if (!kKinds.count(r.kind))
            errs.push_back("ERROR field " + o + ": kind '" + r.kind + "' not in " + pyReprList(sortedList(kKinds)));
        else if (kNamedKinds.count(r.kind) && !extracted.count(o))
            errs.push_back("ERROR stale " + o + ": mapped but not found in src/gui");
        else if (!kNamedKinds.count(r.kind) && !unnamedId(o))
            errs.push_back("ERROR field " + o + ": " + r.kind + " rows must be named 'dialog:<id>' or 'menu:<id>'");
        else if (extracted.count(o) && extracted[o]->kind != r.kind)
            errs.push_back("ERROR field " + o + ": kind '" + r.kind + "' but source kind is '" + extracted[o]->kind + "'");
        if (!kWorkspaceValues.count(r.workspace))
            errs.push_back("ERROR field " + o + ": workspace '" + r.workspace + "' not in " +
                           pyReprList(sortedList(kWorkspaceValues)));
        if (!kLevels.count(r.level))
            errs.push_back("ERROR field " + o + ": level '" + r.level + "' not in " + pyReprList(sortedList(kLevels)));
        if (r.current.empty()) errs.push_back("ERROR field " + o + ": empty current location");
        if (r.path.empty()) errs.push_back("ERROR field " + o + ": empty discovery path");
        if (!(r.steps.size() == 1 && r.steps[0] >= '0' && r.steps[0] <= '3'))
            errs.push_back("ERROR field " + o + ": steps '" + r.steps + "' must be an integer 0..3");
        const std::string lowPath = pyLower(r.path);
        if (r.level == "Professional" &&
            std::none_of(kRoutes.begin(), kRoutes.end(), [&](const std::string& k) { return namesRoute(lowPath, k); }))
            errs.push_back("ERROR reach " + o + ": Professional-only row needs an AI-first route (" + join(kRoutes, ", ") +
                           ") in its path");
        if (r.steps == "0" &&
            std::any_of(kSensitive.begin(), kSensitive.end(), [&](const std::string& k) { return startsWith(r.current, k); }))
            errs.push_back("ERROR reach " + o +
                           ": provider/credential/budget surface must not be visible by default (steps >= 1, FR-012)");
        const auto a = r.notes.find("alias of `");
        if (a != std::string::npos) {
            // re.search(r"alias of `([^`]+)`"): the first occurrence that closes.
            for (std::size_t p = a; p != std::string::npos; p = r.notes.find("alias of `", p + 1)) {
                const std::size_t b = p + 10;
                const auto close = r.notes.find('`', b);
                if (close == std::string::npos || close == b) continue;
                const std::string target = r.notes.substr(b, close - b);
                if (!allObjects.count(target)) errs.push_back("ERROR field " + o + ": alias target " + target + " has no row");
                break;
            }
        }
    }
    for (const auto& [name, item] : extracted)
        if (!seen.count(name))
            errs.push_back("ERROR orphan " + name + ": " + item->kind + " in " + join(item->files, ",") + " has no capability row");
    res.invNote = "MG-302 cross-check: skipped (no inventory JSON under tools/repo_check/data/ux/)";
    std::error_code ec;
    const fs::path uxDir = root / pathFromUtf8(kUxRel);
    const auto inv = fs::is_directory(uxDir, ec) ? listDir(uxDir, &inventoryName) : std::vector<fs::path>{};
    if (!inv.empty()) {
        std::set<std::string> names;
        std::vector<std::string> invNames;
        for (const auto& p : inv) {
            const auto u8 = p.filename().u8string();
            const std::string pname(u8.begin(), u8.end());
            invNames.push_back(pname);
            const auto text = readUniversal(p);
            if (!text) {
                errs.push_back("ERROR inventory " + pname + ": unreadable (" + notFoundError(p) + ")");
                continue;
            }
            const auto parsed = parse(*text);
            if (!parsed.value) {
                errs.push_back("ERROR inventory " + pname + ": unreadable (" + parsed.error + ")");
                continue;
            }
            inventoryNames(*parsed.value, names);
        }
        for (const auto& n : names) {
            if (seen.count(n)) continue;
            const bool family = std::any_of(seenOrder.begin(), seenOrder.end(), [&](const std::string& f) {
                return endsWith(f, "*") && startsWith(n, f.substr(0, f.size() - 1));
            });
            if (!family)
                errs.push_back("ERROR inventory " + n + ": named in " + join(invNames, ", ") + " but has no capability row");
        }
        res.invNote = "MG-302 cross-check: " + std::to_string(names.size()) + " inventory names checked from " + join(invNames, ", ");
    }
    const auto iaErrs = checkIa(iaText);
    errs.insert(errs.end(), iaErrs.begin(), iaErrs.end());
    res.rows = rows.size();
    res.extracted = extracted.size();
    return res;
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_ux_capability_check.py) ----

struct Plant {
    std::string name;
    std::function<bool(const fs::path& root, std::string* why)> apply;  // false: fixture text not found
    int exit;
    std::string needle, needle2;
};

std::string readLf(const fs::path& p) { return readUniversal(p).value_or(std::string()); }

bool edit(const fs::path& file, const std::string& from, const std::string& to, std::string* why) {
    std::string text = readLf(file);
    const auto pos = text.find(from);
    if (pos == std::string::npos) {
        *why = "fixture text not found: " + from;
        return false;
    }
    text.replace(pos, from.size(), to);
    return writeLf(file, text);
}

fs::path mapOf(const fs::path& root) { return root / pathFromUtf8(kUxRel) / "capability-map.md"; }
fs::path iaOf(const fs::path& root) { return root / pathFromUtf8(kUxRel) / "information-architecture.md"; }

std::string rowLine(const fs::path& root, const std::string& obj) {
    for (const auto& line : splitLines(readLf(mapOf(root))))
        if (startsWith(line, "| `" + obj + "` |")) return line;
    return {};
}

// Splits on '|' keeping empty cells (Python str.split("|")).
std::vector<std::string> pySplitBar(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= s.size(); ++k)
        if (k == s.size() || s[k] == '|') {
            out.push_back(s.substr(start, k - start));
            start = k + 1;
        }
    return out;
}

std::function<bool(const fs::path&, std::string*)> setCells(std::string obj, std::vector<std::pair<std::size_t, std::string>> cells) {
    return [obj, cells](const fs::path& root, std::string* why) {
        const std::string r = rowLine(root, obj);
        if (r.empty()) {
            *why = "no row for " + obj;
            return false;
        }
        auto parts = pySplitBar(r);
        for (const auto& [k, v] : cells) parts[k] = v;
        return edit(mapOf(root), r, join(parts, "|"), why);
    };
}

std::function<bool(const fs::path&, std::string*)> rowEdit(std::string obj, std::function<std::string(const std::string&)> f) {
    return [obj, f](const fs::path& root, std::string* why) {
        const std::string r = rowLine(root, obj);
        if (r.empty()) {
            *why = "no row for " + obj;
            return false;
        }
        return edit(mapOf(root), r, f(r), why);
    };
}

std::function<bool(const fs::path&, std::string*)> writeInventory(std::string text) {
    return [text](const fs::path& root, std::string*) {
        return writeLf(root / pathFromUtf8(kUxRel) / "baseline-inventory.json", text);
    };
}

const std::vector<Plant>& plants() {
    static const std::vector<Plant> p = {
        {"baseline_passes", [](const fs::path&, std::string*) { return true; }, 0, "0 orphans, 0 stale, 0 defects",
         "MG-302 cross-check: skipped"},
        {"orphan_row_removed",
         [](const fs::path& root, std::string* why) { return edit(mapOf(root), rowLine(root, "actionSave") + std::string(1, '\n'), "", why); }, 1,
         "ERROR orphan actionSave", ""},
        {"orphan_new_control_in_source",
         [](const fs::path& root, std::string* why) {
             return edit(root / "src/gui/panels.cpp", "setObjectName(\"libraryOpen\")",
                         "setObjectName(\"libraryOpen\"); x->setObjectName(\"brandNewControl\")", why);
         },
         1, "ERROR orphan brandNewControl", ""},
        {"orphan_new_dock",
         [](const fs::path& root, std::string* why) {
             return edit(root / "src/gui/mainwindow.cpp", "\"dockTracks\", Qt::LeftDockWidgetArea);",
                         "\"dockTracks\", Qt::LeftDockWidgetArea);\n    dock(tracks_, tr(\"X\"), \"dockSurprise\", "
                         "Qt::LeftDockWidgetArea);",
                         why);
         },
         1, "ERROR orphan dockSurprise", ""},
        {"stale_row", rowEdit("actionSave", [](const std::string& r) { return r + "\n" + replaceAll(r, "actionSave", "actionGone"); }),
         1, "ERROR stale actionGone", ""},
        {"duplicate_row", rowEdit("actionUndo", [](const std::string& r) { return r + "\n" + r; }), 1,
         "ERROR duplicate actionUndo", ""},
        {"bad_workspace", setCells("actionUndo", {{4, " Mixer "}}), 1, "ERROR field actionUndo: workspace", ""},
        {"bad_level", rowEdit("actionUndo", [](const std::string& r) { return replaceAll(r, "| Both |", "| Expert |"); }),
         1, "ERROR field actionUndo: level", ""},
        {"steps_out_of_range", setCells("actionUndo", {{7, " 4 "}}), 1, "ERROR field actionUndo: steps", ""},
        {"empty_path", setCells("actionUndo", {{6, "  "}}), 1, "ERROR field actionUndo: empty discovery path", ""},
        {"professional_without_route",
         setCells("wbOps", {{5, " Professional "}, {6, " Composer panel, Operations tab "}}), 1, "ERROR reach wbOps", ""},
        {"preview_is_not_the_view_menu",
         setCells("wbOps", {{5, " Professional "}, {6, " Composer panel, Preview tab "}}), 1, "ERROR reach wbOps", ""},
        {"provider_surface_visible_by_default", setCells("studioMaxCost", {{7, " 0 "}}), 1, "ERROR reach studioMaxCost", ""},
        {"wrong_kind", rowEdit("dockTracks", [](const std::string& r) { return replaceAll(r, "| dock |", "| action |"); }), 1,
         "ERROR field dockTracks: kind", ""},
        {"bad_header",
         [](const fs::path& root, std::string* why) { return edit(mapOf(root), "| Object | Kind |", "| Object | Type |", why); },
         1, "ERROR field header", ""},
        {"unknown_naming_site",
         [](const fs::path& root, std::string* why) {
             return edit(root / "src/gui/panels.cpp", "setObjectName(\"libraryOpen\")",
                         "setObjectName(\"libraryOpen\"); y->setObjectName(someVariable)", why);
         },
         1, "ERROR extractor panels.cpp", ""},
        {"inventory_name_unmapped",
         writeInventory(R"({"docks": [{"objectName": "dockTracks"}], "items": [{"objectName": "mg302OnlyWidget"}]})"), 1,
         "ERROR inventory mg302OnlyWidget", ""},
        {"inventory_unreadable", writeInventory("{not json"), 1, "ERROR inventory baseline-inventory.json", ""},
        {"inventory_present_and_mapped",
         writeInventory(R"({"items": [{"objectName": "dockTracks"}, {"objectName": "generatorParam_density"}]})"), 0,
         "MG-302 cross-check: 2 inventory names checked", ""},
        {"ia_missing_workspace",
         [](const fs::path& root, std::string* why) { return edit(iaOf(root), "### History workspace", "### Past workspace", why); },
         1, "ERROR ia History", ""},
        {"ia_missing_header_element",
         [](const fs::path& root, std::string* why) { return edit(iaOf(root), "| Save state |", "| Disk |", why); }, 1,
         "ERROR ia header", ""},
    };
    return p;
}

// A planted root: the repository's src/gui plus the two UX documents (byte copies).
bool seed(const fs::path& repo, const fs::path& dest) {
    std::error_code ec;
    fs::create_directories(dest / "src", ec);
    fs::copy(repo / "src" / "gui", dest / "src" / "gui", fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    const fs::path ux = dest / pathFromUtf8(kUxRel);
    fs::create_directories(ux, ec);
    for (const char* name : {"capability-map.md", "information-architecture.md"}) {
        fs::copy_file(repo / pathFromUtf8(kUxRel) / name, ux / name, fs::copy_options::overwrite_existing, ec);
        if (ec) return false;
    }
    return true;
}

void restore(const fs::path& repo, const fs::path& dest) {
    std::error_code ec;
    for (const char* rel : {"src/gui/panels.cpp", "src/gui/mainwindow.cpp"})
        fs::copy_file(repo / pathFromUtf8(rel), dest / pathFromUtf8(rel), fs::copy_options::overwrite_existing, ec);
    const fs::path ux = dest / pathFromUtf8(kUxRel);
    for (fs::directory_iterator it(ux, ec), end; !ec && it != end; it.increment(ec)) fs::remove(it->path(), ec);
    for (const char* name : {"capability-map.md", "information-architecture.md"})
        fs::copy_file(repo / pathFromUtf8(kUxRel) / name, ux / name, fs::copy_options::overwrite_existing, ec);
}

int writePlants(const Context& ctx, const fs::path& dir) {
    for (const auto& p : plants()) {
        const fs::path dest = dir / p.name;
        std::error_code ec;
        fs::remove_all(dest, ec);
        std::string why;
        if (!seed(ctx.root, dest) || !p.apply(dest, &why)) {
            std::cout << "ux-capability: cannot plant " << p.name << " " << why << "\n";
            return kExitError;
        }
        writeLf(dest / "expect.txt", std::to_string(p.exit) + "\n" + p.needle + "\n");
    }
    std::cout << "ux-capability: " << plants().size() << " planted cases written to " << utf8(dir) << "\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    TempTree t("capability");
    if (!seed(ctx.root, t.root())) {
        c.expect("seed", false, "cannot copy src/gui and the UX documents from " + utf8(ctx.root));
        return;
    }
    for (const auto& p : plants()) {
        std::string why;
        const bool planted = p.apply(t.root(), &why);
        Context planted_ctx;
        planted_ctx.root = t.root();
        const auto o = runCaptured(&run, planted_ctx);
        const bool ok = planted && o.exit == p.exit && o.contains(p.needle) && (p.needle2.empty() || o.contains(p.needle2));
        c.expect(p.name, ok, planted ? "exit " + std::to_string(o.exit) + ", expected " + std::to_string(p.exit) + " with: " + p.needle : why);
        restore(ctx.root, t.root());
    }
    {
        Context missing;
        missing.root = t.root();
        missing.args = {"--map", utf8(t.root() / "none.md")};
        const auto o = runCaptured(&run, missing);
        c.expect("unreadable_map_exits_2", o.exit == 2 && o.contains("ERROR cannot read input: [Errno 2] No such file or directory"));
    }
}

int run(const Context& ctx) {
    std::optional<fs::path> mapArg, iaArg, plantDir;
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k) {
        if (ctx.args[k] == "--map") mapArg = pathFromUtf8(ctx.args[++k]);
        else if (ctx.args[k] == "--ia") iaArg = pathFromUtf8(ctx.args[++k]);
        else if (ctx.args[k] == "--plant") plantDir = pathFromUtf8(ctx.args[++k]);
    }
    if (plantDir) return writePlants(ctx, *plantDir);
    const fs::path mp = mapArg ? *mapArg : mapOf(ctx.root);
    const fs::path ia = iaArg ? *iaArg : iaOf(ctx.root);
    const auto mapText = readUniversal(mp);
    if (!mapText) {
        std::cout << "ERROR cannot read input: " << notFoundError(mp) << "\n";
        return kExitError;
    }
    const auto iaText = readUniversal(ia);
    if (!iaText) {
        std::cout << "ERROR cannot read input: " << notFoundError(ia) << "\n";
        return kExitError;
    }
    const Result r = check(ctx.root, *mapText, *iaText);
    for (const auto& e : r.errs) std::cout << e << "\n";
    std::cout << r.invNote << "\n";
    const auto count = [&](const char* prefix) {
        return std::count_if(r.errs.begin(), r.errs.end(), [&](const std::string& e) { return startsWith(e, prefix); });
    };
    std::cout << "capability map: " << r.rows << " mapped, " << r.extracted << " extracted, " << count("ERROR orphan")
              << " orphans, " << count("ERROR stale") << " stale, " << r.errs.size() << " defects\n";
    return r.errs.empty() ? kExitOk : kExitDefects;
}

}  // namespace

MG_REPO_CHECK(ux_capability, "ux-capability", "MG-309 capability map: no orphaned studio feature", run, selfTest);

}  // namespace mg::repo_check::ux
