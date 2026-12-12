// ia-catalogue (CTest governance.ia_catalogue, governance.ia_catalogue_negative; batch R6-268, MG-844): MG-584 check
// of the Round 4 information-architecture catalogue against the UX inventories, and its rendering. Port of
// scripts/ia_catalogue_check.py with the same rules and output; the planted cases are those of the former
// tests/scripts/test_ia_catalogue_check.py.
//   mg_repo_check ia-catalogue [--root DIR] [--gui-inventory FILE] [--docs-view] [--write-md] [--self-test]
//                              [--plant DIR]
// The catalogue resources/ux/ia-catalogue.json is the single source (hand-edited). The
// inventory it must cover is the union of: menus, actions, docks and dialogs of
// docs/lab/engineering/rounds/round3/ux/inventory.json (MG-302 enumeration); actions and docks of the static scan
// (ux-gui-inventory; --gui-inventory gives a JSON file instead); and the Studio 2.0 dock tabs read from the source
// tables. Inventory controls and local shortcuts must belong to a covered owner. Rules (contract:
// specs/584-mg-584-information-architecture/contracts/ia-catalogue-format.md): orphan, owner, duplicate, missing, home,
// group, view_only, help, feature, stale_md, input, reachable (MG-596). Prints one line per problem and then
// "ia catalogue: N items, M inventory ids covered, K orphans, D defects, R reachable today"; exit 1 when K + D > 0.
// MG-1021 (R8F03-AC02, assertion map specs/1021-mg-1021-doc-dependent-critical-checks-move/contracts/assertion-map.md):
// the critical check reads typed data only. The `feature` rule takes the Round 4 feature ids from the ledger
// (.autonomy/ledger.json, read only: ids MG-n of `features` with round4.baseline_count < n <= round5.baseline_count),
// no longer from the round4-plan.md headings; the `stale_md` rule (the docs view
// tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md equals the rendering) runs only with --docs-view (CTest
// docs.ia_catalogue_view); --write-md re-renders the view before that check. Reads files only, except --write-md.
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

const char* kCatalogue = "resources/ux/ia-catalogue.json";
const char* kRendered = "tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md";
const char* kInventory = "docs/lab/engineering/rounds/round3/ux/inventory.json";
const char* kLedger = ".autonomy/ledger.json";
// Editorial documents the critical check must not read (MG-1021); the planted editorial cases write them.
const char* kPlan = "docs/lab/engineering/rounds/round4/round4-plan.md";
const std::vector<std::pair<std::string, std::string>> kTabSources = {
    {"consolidation", "src/shell/consolidation.cpp"},
    {"composer", "src/shell/composer_access.cpp"},
    {"compare", "src/gui/compare_dock.cpp"},
    {"roles", "src/gui/role_views_host.cpp"},
};

const std::set<std::string> kKinds = {"dock", "tab", "page", "area", "dialog", "menu", "action", "panel"};
const std::set<std::string> kPanelKinds = {"dock", "tab", "panel"};
const std::set<std::string> kShells = {"studio2", "classic"};
const std::set<std::string> kUsers = {"new_user", "composer", "producer", "reviewer", "developer"};
const std::set<std::string> kFrequencies = {"every_session", "sometimes", "rare"};
const std::set<std::string> kTasks = {"create", "edit", "arrange", "review", "song", "ai_setup", "status", "navigate",
                                      "settings", "help"};
const std::set<std::string> kHomeTypes = {"studio", "contextual", "settings", "panels", "palette", "retire"};
const std::set<std::string> kContextAnchors = {"header", "start"};
constexpr std::size_t kHelpMax = 200;
const std::vector<std::string> kRequiredText = {"name", "purpose", "current", "keys", "moved_by"};

std::string sortedRepr(const std::set<std::string>& s) { return pyReprList({s.begin(), s.end()}); }

// it.get(key, default) rendered with str().
std::string getStr(const PJ& o, std::string_view key, const std::string& def = {}) {
    const PJ* v = o.get(key);
    return v ? pyStr(*v) : def;
}

bool inSet(const PJ* v, const std::set<std::string>& s) { return v && v->isStr() && s.count(v->s); }

// not v or not set(v) <= allowed
bool badSubset(const PJ* v, const std::set<std::string>& allowed) {
    if (!v || !v->truthy()) return true;
    if (v->isArr()) {
        for (const auto& x : v->a)
            if (!x.isStr() || !allowed.count(x.s)) return true;
        return false;
    }
    if (v->isStr()) {
        for (const char ch : v->s)
            if (!allowed.count(std::string(1, ch))) return true;
        return false;
    }
    if (v->isObj()) {
        for (const auto& kv : v->o)
            if (!allowed.count(kv.first)) return true;
        return false;
    }
    return true;
}

struct Io {
    fs::path root;
    std::vector<std::string> problems;

    std::optional<PJ> readJson(const fs::path& path, const std::string& what) {
        std::error_code ec;
        if (!fs::exists(path, ec)) {
            problems.push_back("DEFECT input " + what + ": " + utf8(path) + " is missing");
            return std::nullopt;
        }
        const auto text = readUniversal(path);
        if (!text) {
            problems.push_back("DEFECT input " + what + ": " + utf8(path) + " cannot be read (" + notFoundError(path) + ")");
            return std::nullopt;
        }
        auto parsed = parse(*text);
        if (!parsed.value) {
            problems.push_back("DEFECT input " + what + ": " + utf8(path) + " cannot be read (" + parsed.error + ")");
            return std::nullopt;
        }
        return std::move(*parsed.value);
    }

    std::optional<std::string> readText(const fs::path& path, const std::string& what) {
        auto text = readUniversal(path);
        if (!text) problems.push_back("DEFECT input " + what + ": " + utf8(path) + " cannot be read (" + notFoundError(path) + ")");
        return text;
    }
};

// "<\w+>" at p (p at the opening quote): end after the closing quote.
std::size_t quotedWord(const std::string& t, std::size_t p, std::string* w) {
    if (p >= t.size() || t[p] != '"') return std::string::npos;
    const std::size_t e = wordEnd(t, p + 1);
    if (e == p + 1 || e >= t.size() || t[e] != '"') return std::string::npos;
    if (w) *w = t.substr(p + 1, e - p - 1);
    return e + 1;
}

// "[^"]*" (or [^"]+ when nonEmpty) at p: end after the closing quote.
std::size_t quotedAny(const std::string& t, std::size_t p, bool nonEmpty) {
    if (p >= t.size() || t[p] != '"') return std::string::npos;
    const auto close = t.find('"', p + 1);
    if (close == std::string::npos || (nonEmpty && close == p + 1)) return std::string::npos;
    return close + 1;
}

std::size_t lit(const std::string& t, std::size_t p, std::string_view s) {
    return p != std::string::npos && t.compare(p, s.size(), s) == 0 ? p + s.size() : std::string::npos;
}

// {"(\w+)",\s*"[^"]*"}
std::size_t tabEntry(const std::string& t, std::size_t p, std::string* id) {
    p = lit(t, p, "{");
    if (p == std::string::npos) return p;
    p = quotedWord(t, p, id);
    p = lit(t, p, ",");
    if (p == std::string::npos) return p;
    p = quotedAny(t, skipSpace(t, p), false);
    return lit(t, p, "}");
}

std::vector<std::string> tabIds(const fs::path& root, Io& io) {
    std::vector<std::string> ids;
    std::map<std::string, std::optional<std::string>> texts;
    for (const auto& [k, rel] : kTabSources) texts[k] = io.readText(root / pathFromUtf8(rel), "tabs:" + k);
    if (const auto& t = texts["consolidation"]) {
        int found = 0;
        // \{"(dock\w+)",\s*"[^"]*",\s*\{((?:\{"\w+",\s*"[^"]*"\},?\s*)+)\}\}
        for (std::size_t s = t->find("{\"dock"); s != std::string::npos;) {
            std::string dock;
            std::size_t p = quotedWord(*t, s + 1, &dock);
            bool ok = p != std::string::npos && dock.size() > 4;
            std::vector<std::string> tabs;
            if (ok) {
                p = lit(*t, p, ",");
                p = p == std::string::npos ? p : quotedAny(*t, skipSpace(*t, p), false);
                p = lit(*t, p, ",");
                p = p == std::string::npos ? p : lit(*t, skipSpace(*t, p), "{");
                ok = p != std::string::npos;
            }
            if (ok) {
                int reps = 0;
                for (;;) {
                    std::string tab;
                    const std::size_t e = tabEntry(*t, p, &tab);
                    if (e == std::string::npos) break;
                    std::size_t q = e;
                    if (q < t->size() && (*t)[q] == ',') ++q;
                    p = skipSpace(*t, q);
                    tabs.push_back(tab);
                    ++reps;
                }
                ok = reps > 0 && lit(*t, p, "}}") != std::string::npos;
            }
            if (ok) {
                for (const auto& tab : tabs) ids.push_back("tab:" + dock + "/" + tab);
                found += static_cast<int>(tabs.size());
                s = t->find("{\"dock", p + 2);
            } else {
                s = t->find("{\"dock", s + 1);
            }
        }
        if (!found) io.problems.push_back("DEFECT input tabs:consolidation: no merged panel tabs found");
    }
    if (const auto& t = texts["composer"]) {
        // ^\s*\{"(\w+)",\s*"[^"]+",\s*(?:true|false),\s*(?:true|false)\}  (MULTILINE)
        std::vector<std::string> found;
        std::size_t consumed = 0;
        for (std::size_t ls = 0; ls <= t->size();) {
            if (ls >= consumed) {
                std::string id;
                std::size_t p = lit(*t, skipSpace(*t, ls), "{");
                p = p == std::string::npos ? p : quotedWord(*t, p, &id);
                p = lit(*t, p, ",");
                p = p == std::string::npos ? p : quotedAny(*t, skipSpace(*t, p), true);
                for (int k = 0; k < 2 && p != std::string::npos; ++k) {
                    p = lit(*t, p, ",");
                    if (p == std::string::npos) break;
                    p = skipSpace(*t, p);
                    if (lit(*t, p, "true") != std::string::npos) p += 4;
                    else if (lit(*t, p, "false") != std::string::npos) p += 5;
                    else p = std::string::npos;
                }
                p = lit(*t, p, "}");
                if (p != std::string::npos) {
                    found.push_back(id);
                    consumed = p;
                }
            }
            const auto nl = t->find('\n', ls);
            if (nl == std::string::npos) break;
            ls = nl + 1;
        }
        if (found.empty()) io.problems.push_back("DEFECT input tabs:composer: no AI composer tabs found");
        for (const auto& x : found) ids.push_back("tab:dockComposer/" + x);
    }
    if (const auto& t = texts["compare"]) {
        std::vector<std::string> found;
        for (std::size_t s = t->find("addHost("); s != std::string::npos;) {
            std::string id;
            const std::size_t e = quotedWord(*t, skipSpace(*t, s + 8), &id);
            if (e != std::string::npos) found.push_back(id);
            s = t->find("addHost(", e != std::string::npos ? e : s + 1);
        }
        const std::string key = "setProperty(\"mgTab\",";
        for (std::size_t s = t->find(key); s != std::string::npos;) {
            std::string id;
            std::size_t p = lit(*t, skipSpace(*t, s + key.size()), "QStringLiteral(");
            p = p == std::string::npos ? p : quotedWord(*t, p, &id);
            p = lit(*t, p, "))");
            if (p != std::string::npos) found.push_back(id);
            s = t->find(key, p != std::string::npos ? p : s + 1);
        }
        if (found.empty()) io.problems.push_back("DEFECT input tabs:compare: no Compare tabs found");
        for (const auto& x : found) ids.push_back("tab:dockCompare/" + x);
    }
    if (const auto& t = texts["roles"]) {
        // \badd\([^\n]*?,\s*"(\w+)",\s*tr\(
        std::vector<std::string> found;
        for (std::size_t s = t->find("add("); s != std::string::npos;) {
            std::size_t end = std::string::npos;
            if (s == 0 || !isWord((*t)[s - 1])) {
                for (std::size_t q = s + 4; q < t->size(); ++q) {
                    std::string id;
                    std::size_t p = lit(*t, q, ",");
                    p = p == std::string::npos ? p : quotedWord(*t, skipSpace(*t, p), &id);
                    p = lit(*t, p, ",");
                    p = p == std::string::npos ? p : lit(*t, skipSpace(*t, p), "tr(");
                    if (p != std::string::npos) {
                        found.push_back(id);
                        end = p;
                        break;
                    }
                    if ((*t)[q] == '\n') break;
                }
            }
            s = t->find("add(", end != std::string::npos ? end : s + 1);
        }
        if (found.empty()) io.problems.push_back("DEFECT input tabs:roles: no Roles views found");
        for (const auto& x : found) ids.push_back("tab:dockRoles/" + x);
    }
    return ids;
}

std::vector<std::string> guiIds(const fs::path& root, const std::optional<fs::path>& guiInventory, Io& io) {
    std::vector<std::string> out;
    if (guiInventory) {
        const auto data = io.readJson(*guiInventory, "gui inventory");
        if (data && data->get("items"))
            for (const auto& it : data->get("items")->list()) {
                const std::string kind = it.str("kind");
                if (kind == "action" || kind == "dock") out.push_back(kind + ":" + getStr(it, "objectName"));
            }
    } else {
        const auto [items, errors] = ux::guiInventory(root);
        for (const auto& e : errors) io.problems.push_back("DEFECT input gui inventory: " + e);
        for (const auto& it : items)
            if (it.kind == "action" || it.kind == "dock") out.push_back(it.kind + ":" + it.objectName);
    }
    return out;
}

// Round 4 feature ids from the typed ledger (MG-1021): MG-n in `features` with round4 < n <= round5 baseline counts.
std::set<std::string> round4Features(const fs::path& root, Io& io) {
    std::set<std::string> out;
    const auto ledger = io.readJson(root / pathFromUtf8(kLedger), "ledger");
    if (!ledger) return out;
    const auto count = [&](const char* round) -> std::optional<std::int64_t> {
        const PJ* r = ledger->get(round);
        const PJ* c = r ? r->get("baseline_count") : nullptr;
        if (!c || c->t != PJ::T::Int) return std::nullopt;
        return c->i;
    };
    const auto lo = count("round4"), hi = count("round5");
    const PJ* features = ledger->get("features");
    if (!features || !features->isArr() || !lo || !hi) {
        io.problems.push_back(std::string("DEFECT input ledger: ") + kLedger +
                              " has no features list or no round4/round5 baseline_count");
        return out;
    }
    for (const auto& f : features->list()) {
        const std::string id = f.str("id");
        if (id.size() < 4 || id.compare(0, 3, "MG-") != 0 ||
            !std::all_of(id.begin() + 3, id.end(), [](char c) { return isDigit(c); }))
            continue;
        const std::int64_t n = std::stoll(id.substr(3));
        if (n > *lo && n <= *hi) out.insert(id);
    }
    return out;
}

// HELP_ID_RE = \b(?:dock|action|dialog|menu|tab|control|page|panel|area):|\b[a-z]+[A-Z][A-Za-z0-9]*\b (first match)
std::optional<std::string> helpId(const std::string& s) {
    static const std::vector<std::string> prefixes = {"dock", "action", "dialog", "menu", "tab", "control", "page", "panel", "area"};
    for (std::size_t p = 0; p < s.size(); ++p) {
        if (p > 0 && isWord(s[p - 1])) continue;
        for (const auto& k : prefixes)
            if (s.compare(p, k.size(), k) == 0 && p + k.size() < s.size() && s[p + k.size()] == ':') return k + ":";
        if (!isLower(s[p])) continue;
        std::size_t q = p;
        while (q < s.size() && isLower(s[q])) ++q;
        if (q >= s.size() || !isUpper(s[q])) continue;
        std::size_t r = q + 1;
        while (r < s.size() && isAlnum(s[r])) ++r;
        if (r == s.size() || !isWord(s[r])) return s.substr(p, r - p);
    }
    return std::nullopt;
}

std::set<std::string> idSet(const PJ& cat, const char* key) {
    std::set<std::string> out;
    if (const PJ* v = cat.get(key))
        for (const auto& x : v->list()) out.insert(getStr(x, "id"));
    return out;
}

void checkItem(const PJ& it, const PJ& cat, const std::set<std::string>& features, std::vector<std::string>& defects) {
    const std::string iid = getStr(it, "id", "?");
    const auto pages = idSet(cat, "studio_pages");
    const auto groups = idSet(cat, "panels_groups");
    const auto sections = idSet(cat, "settings_sections");
    for (const auto& f : kRequiredText)
        if (pyStrip(getStr(it, f, "")).empty()) defects.push_back("DEFECT missing " + iid + ": no " + f);
    if (!inSet(it.get("kind"), kKinds))
        defects.push_back("DEFECT missing " + iid + ": kind '" + getStr(it, "kind", "None") + "' is not one of " + sortedRepr(kKinds));
    if (badSubset(it.get("shells"), kShells))
        defects.push_back("DEFECT missing " + iid + ": shells must be a non-empty subset of " + sortedRepr(kShells));
    if (badSubset(it.get("users"), kUsers))
        defects.push_back("DEFECT missing " + iid + ": users must be a non-empty subset of " + sortedRepr(kUsers));
    if (!inSet(it.get("frequency"), kFrequencies))
        defects.push_back("DEFECT missing " + iid + ": frequency '" + getStr(it, "frequency", "None") + "' invalid");
    if (!inSet(it.get("task"), kTasks))
        defects.push_back("DEFECT missing " + iid + ": task '" + getStr(it, "task", "None") + "' invalid");
    if (!(it.get("primary") && it.get("primary")->isBool()))
        defects.push_back("DEFECT missing " + iid + ": primary must be true or false");
    const PJ* homeV = it.get("home");
    const PJ home = homeV && homeV->truthy() ? *homeV : PJ::obj();
    const PJ* htypeV = home.get("type");
    const std::string htype = htypeV ? pyStr(*htypeV) : "None";
    const bool htypeTruthy = htypeV && htypeV->truthy();
    const std::string target = pyStrip(getStr(home, "target", ""));
    const auto isType = [&](const char* t) { return htypeV && htypeV->isStr() && htypeV->s == t; };
    if (!home.truthy() || !htypeTruthy || target.empty()) {
        defects.push_back("DEFECT missing " + iid + ": no home (type and target)");
    } else if (!inSet(htypeV, kHomeTypes)) {
        defects.push_back("DEFECT home " + iid + ": home type '" + htype + "' unknown");
    } else if (isType("studio") && !pages.count(target)) {
        defects.push_back("DEFECT home " + iid + ": Studio page '" + target + "' unknown");
    } else if (isType("contextual") && (!(pages.count(target.substr(0, target.find('/'))) ||
                                          kContextAnchors.count(target.substr(0, target.find('/')))) ||
                                        target.find('/') == std::string::npos)) {
        defects.push_back("DEFECT home " + iid + ": contextual target '" + target + "' must be <page|header|start>/<region>");
    } else if (isType("settings") && !sections.count(target)) {
        defects.push_back("DEFECT home " + iid + ": settings section '" + target + "' unknown");
    } else if (isType("panels") && !groups.count(target)) {
        defects.push_back("DEFECT home " + iid + ": Panels group '" + target + "' unknown");
    } else if (isType("retire") && pyStrip(getStr(home, "reason", "")).empty()) {
        defects.push_back("DEFECT home " + iid + ": a retired item needs a reason");
    }
    if (inSet(it.get("kind"), kPanelKinds) && !inSet(it.get("panels_group"), groups))
        defects.push_back("DEFECT group " + iid + ": panel needs a Panels group (got '" + getStr(it, "panels_group", "None") + "')");
    const PJ* primary = it.get("primary");
    if (primary && primary->isBool() && primary->b &&
        (isType("panels") || isType("palette") || isType("retire") || startsWith(target, "View >")))
        defects.push_back("DEFECT view_only " + iid + ": primary item homed only in '" + htype + ": " + target + "'");
    const std::string help = pyStrip(getStr(it, "help", ""));
    if (!isType("retire")) {
        if (help.empty()) {
            defects.push_back("DEFECT help " + iid + ": no help text");
        } else if (codePoints(help) > kHelpMax) {
            defects.push_back("DEFECT help " + iid + ": help text has " + std::to_string(codePoints(help)) +
                              " characters (max " + std::to_string(kHelpMax) + ")");
        } else if (const auto m = helpId(help)) {
            defects.push_back("DEFECT help " + iid + ": help text names an object id ('" + *m + "')");
        }
    }
    const PJ* moved = it.get("moved_by");
    if (moved && moved->truthy() && !(moved->isStr() && features.count(moved->s)))
        defects.push_back("DEFECT feature " + iid + ": moved_by '" + pyStr(*moved) +
                          "' is not a Round 4 feature recorded in " + kLedger);
}

const std::vector<PJ>& listOf(const PJ& o, const char* key) {
    static const std::vector<PJ> empty;
    const PJ* v = o.get(key);
    return v ? v->list() : empty;
}

std::string mdCell(const std::string& s) { return replaceAll(replaceAll(s, "|", "\\|"), "\n", " "); }

std::string capitalize(const std::string& s) {
    std::string out = pyLower(s);
    if (!out.empty() && isLower(out[0])) out[0] = static_cast<char>(out[0] - 'a' + 'A');
    return out;
}

std::string render(const PJ& cat) {
    std::map<std::string, std::string> pages, groups, sections;
    for (const auto& p : listOf(cat, "studio_pages")) pages[getStr(p, "id")] = getStr(p, "name");
    for (const auto& g : listOf(cat, "panels_groups")) groups[getStr(g, "id")] = getStr(g, "name");
    for (const auto& s : listOf(cat, "settings_sections")) sections[getStr(s, "id")] = getStr(s, "name");
    const auto lookup = [](const std::map<std::string, std::string>& m, const std::string& k, const std::string& def) {
        const auto it = m.find(k);
        return it == m.end() ? def : it->second;
    };
    const auto homeText = [&](const std::string& t, const std::string& x, const std::string& reason) -> std::string {
        if (t == "studio") return "Studio > " + lookup(pages, x, x);
        if (t == "contextual") {
            const auto slash = x.find('/');
            const std::string a = x.substr(0, slash);
            const std::string r = slash == std::string::npos ? "" : x.substr(slash + 1);
            return "In " + lookup(pages, a, capitalize(a)) + ": " + r;
        }
        if (t == "settings") return "Settings > " + lookup(sections, x, x);
        if (t == "panels") return "Panels > " + lookup(groups, x, x);
        if (t == "palette") return "Command palette only";
        return "Retire (" + reason + "); use " + x;
    };
    std::vector<std::string> out = {
        "# Round 4 IA catalogue (MG-584)", "",
        "Generated from [ia-catalogue.json](ia-catalogue.json) by `mg_repo_check ia-catalogue --write-md`;",
        "do not edit by hand. Design data, not built UI: homes are where Round 4 features MG-585..MG-602 move each item.",
        "Design document: [information-architecture.md](../../../../../../../docs/lab/engineering/rounds/round4/ux/information-architecture.md). Checked by CTest `governance.ia_catalogue`.",
        "", "## Studio pages", "", "| Page | Key | Purpose |", "|---|---|---|"};
    for (const auto& p : listOf(cat, "studio_pages"))
        out.push_back("| " + mdCell(getStr(p, "name")) + " | " + mdCell(getStr(p, "key")) + " | " + mdCell(getStr(p, "purpose")) + " |");
    out.insert(out.end(), {"", "## Panels tab groups", "", "| Group | Purpose | Panels |", "|---|---|---|"});
    const auto& items = listOf(cat, "items");
    for (const auto& g : listOf(cat, "panels_groups")) {
        std::vector<std::string> members;
        for (const auto& i : items)
            if (i.get("panels_group") && g.get("id") && pyEqual(*i.get("panels_group"), *g.get("id"))) members.push_back(getStr(i, "name"));
        out.push_back("| " + mdCell(getStr(g, "name")) + " | " + mdCell(getStr(g, "purpose")) + " | " + mdCell(join(members, ", ")) + " |");
    }
    out.insert(out.end(), {"", "## Counts by home", "", "| Home | Items |", "|---|---|"});
    std::map<std::string, int> counts;
    for (const auto& i : items) {
        const PJ h = i.get("home") ? *i.get("home") : PJ::obj();
        const std::string t = getStr(h, "type");
        std::string target = getStr(h, "target");
        if (t == "contextual") target = target.substr(0, target.find('/'));
        std::string key = homeText(t, target, getStr(h, "reason", ""));
        if (t == "retire") key = "Retire";
        ++counts[key];
    }
    for (const auto& [k, v] : counts) out.push_back("| " + mdCell(k) + " | " + std::to_string(v) + " |");
    const std::vector<std::pair<std::string, std::string>> order = {
        {"page", "Studio 2.0 pages today"}, {"area", "Window areas"}, {"dock", "Docks"}, {"tab", "Dock tabs"},
        {"panel", "Built panels not hosted today"}, {"menu", "Menus"}, {"action", "Menu commands"}, {"dialog", "Dialogs"}};
    for (const auto& [kind, title] : order) {
        std::vector<const PJ*> rows;
        for (const auto& i : items)
            if (getStr(i, "kind") == kind) rows.push_back(&i);
        if (rows.empty()) continue;
        out.insert(out.end(), {"", "## " + title + " (" + std::to_string(rows.size()) + ")", "",
                               "| Name | Purpose | Users | Frequency | Task | Primary | Today | Round 4 home | Panels group | Keys | Moved by | Help |",
                               "|---|---|---|---|---|---|---|---|---|---|---|---|"});
        for (const PJ* i : rows) {
            std::vector<std::string> users;
            for (const auto& u : listOf(*i, "users")) users.push_back(pyStr(u));
            const PJ h = i->get("home") ? *i->get("home") : PJ::obj();
            const PJ* pg = i->get("panels_group");
            const std::string groupKey = pg && pg->truthy() ? pyStr(*pg) : "";
            const std::vector<std::string> cells = {
                getStr(*i, "name") + " (`" + getStr(*i, "id") + "`)", getStr(*i, "purpose"), join(users, ", "),
                replaceAll(getStr(*i, "frequency"), "_", " "), getStr(*i, "task"),
                i->get("primary") && i->get("primary")->truthy() ? "yes" : "no", getStr(*i, "current"),
                homeText(getStr(h, "type"), getStr(h, "target", ""), getStr(h, "reason", "")), lookup(groups, groupKey, "-"),
                getStr(*i, "keys"), getStr(*i, "moved_by"), getStr(*i, "help", "")};
            std::string line = "| ";
            for (std::size_t k = 0; k < cells.size(); ++k) line += (k ? " | " : "") + mdCell(cells[k]);
            out.push_back(line + " |");
        }
    }
    return join(out, "\n") + "\n";
}

int check(const fs::path& root, const std::optional<fs::path>& guiInventory, bool docsView, bool writeMd) {
    Io io;
    io.root = root;
    const auto cat = io.readJson(root / pathFromUtf8(kCatalogue), "catalogue");
    // load_inventory
    const PJ inv = io.readJson(root / pathFromUtf8(kInventory), "inventory").value_or(PJ::obj());
    std::vector<std::string> requiredRaw;
    for (const char* key : {"menus", "actions", "docks", "dialogs"})
        if (const PJ* v = inv.get(key))
            for (const auto& x : v->list()) requiredRaw.push_back(getStr(x, "id"));
    std::vector<std::pair<std::string, std::string>> owners;
    for (const char* key : {"controls", "local_shortcuts"})
        if (const PJ* v = inv.get(key))
            for (const auto& x : v->list()) owners.emplace_back(getStr(x, "id"), getStr(x, "owner"));
    for (auto& x : guiIds(root, guiInventory, io)) requiredRaw.push_back(std::move(x));
    for (auto& x : tabIds(root, io)) requiredRaw.push_back(std::move(x));
    std::vector<std::string> required;
    std::set<std::string> seenReq;
    for (const auto& x : requiredRaw)
        if (seenReq.insert(x).second) required.push_back(x);
    const auto features = round4Features(root, io);
    if (!cat) {
        for (const auto& p : io.problems) std::cout << p << "\n";
        std::cout << "ia catalogue: 0 items, 0 inventory ids covered, " << required.size() << " orphans, "
                  << io.problems.size() << " defects\n";
        return kExitDefects;
    }
    const auto& items = listOf(*cat, "items");
    std::vector<std::string> defects = io.problems;
    std::map<std::string, std::string> covered;
    for (const auto& it : items) {
        std::vector<std::string> ids = {getStr(it, "id", "None")};
        if (const PJ* cv = it.get("covers"))
            for (const auto& x : cv->list()) ids.push_back(pyStr(x));
        for (const auto& x : ids) {
            if (covered.count(x)) defects.push_back("DEFECT duplicate " + x + ": listed by " + covered[x] + " and " + getStr(it, "id", "None"));
            else covered[x] = getStr(it, "id", "None");
        }
        checkItem(it, *cat, features, defects);
    }
    std::vector<std::string> orphans;
    for (const auto& x : required)
        if (!covered.count(x)) orphans.push_back(x);
    std::set<std::string> built;
    if (const PJ* b = cat->get("built_features"))
        for (const auto& x : b->list()) built.insert(pyStr(x));
    for (const auto& it : items) {
        const PJ* moved = it.get("moved_by");
        const PJ* home = it.get("home");
        const bool retired = home && home->truthy() && home->str("type") == "retire";
        if (moved && moved->isStr() && built.count(moved->s) && !retired) {
            const PJ* reach = it.get("reachable_today");
            if (!(reach && reach->isBool() && reach->b) || startsWith(getStr(it, "current", ""), "Not built"))
                defects.push_back("DEFECT reachable " + getStr(it, "id", "None") + ": moved by built feature " + moved->s +
                                  " but not reachable");
        }
    }
    for (const auto& [oid, owner] : owners)
        if (owner != "central" && owner != "window" && !covered.count(owner))
            defects.push_back("DEFECT owner " + oid + ": owner '" + owner + "' is not catalogued");
    const bool hasTables = cat->has("studio_pages") && cat->has("panels_groups") && cat->has("settings_sections");
    const bool blocked = std::any_of(defects.begin(), defects.end(), [](const std::string& d) {
        return startsWith(d, "DEFECT missing") || startsWith(d, "DEFECT home");
    });
    if ((docsView || writeMd) && hasTables && !blocked) {
        const std::string text = render(*cat);
        const fs::path md = root / pathFromUtf8(kRendered);
        if (writeMd) writeLf(md, text);
        const auto current = docsView ? readUniversal(md) : std::optional<std::string>(text);
        // stale_md is the docs-view class (MG-1021): only --docs-view reads the view; never part of the critical check
        if (!current || *current != text)
            defects.push_back(std::string("DEFECT stale_md ") + kRendered +
                              ": differs from the rendering (run with --docs-view --write-md)");
    }
    for (const auto& o : orphans) std::cout << "ORPHAN " << o << "\n";
    for (const auto& d : defects) std::cout << d << "\n";
    std::size_t coveredReq = 0, reachable = 0;
    for (const auto& x : required)
        if (covered.count(x)) ++coveredReq;
    for (const auto& it : items) {
        const PJ* r = it.get("reachable_today");
        if (r && r->isBool() && r->b) ++reachable;
    }
    std::cout << "ia catalogue: " << items.size() << " items, " << coveredReq << " inventory ids covered, " << orphans.size()
              << " orphans, " << defects.size() << " defects, " << reachable << " reachable today\n";
    return orphans.empty() && defects.empty() ? kExitOk : kExitDefects;
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_ia_catalogue_check.py) ----

PJ parseOrDie(const char* text) { return *parse(text).value; }

PJ inventoryFixture() {
    return parseOrDie(R"({"menus": [{"id": "menu:File"}], "actions": [{"id": "action:actionNew"}, {"id": "action:actionShowTracks"}],
 "docks": [{"id": "dock:dockTracks"}], "dialogs": [{"id": "dialog:About"}],
 "controls": [{"id": "control:dockTracks/list", "owner": "dock:dockTracks"}, {"id": "control:central/roll", "owner": "central"}],
 "local_shortcuts": [{"id": "shortcut:dock:dockTracks/Alt+T", "owner": "dock:dockTracks"}]})");
}

const char* kGuiFixture = R"({"items": [{"objectName": "actionNew", "kind": "action"}, {"objectName": "dockRoles", "kind": "dock"},
                 {"objectName": "someControl", "kind": "control"}]})";
const std::vector<std::pair<std::string, std::string>> kSources = {
    {"src/shell/consolidation.cpp", "{\"dockProviders\", \"AI providers\", {{\"setup\", \"Setup\"}}},\n"},
    {"src/shell/composer_access.cpp", "        {\"brief\", \"Brief\", false, false},  // x\n"},
    {"src/gui/compare_dock.cpp", "    addHost(\"browser\", tr(\"Candidates\"), tr(\"x\"), f);\n"},
    {"src/gui/role_views_host.cpp", "    add(new RoleCatalogPanel(doc_, tabs_), \"catalog\", tr(\"Catalog\"));\n"},
};
const char* kPlanFixture = "# plan\n#### MG-596 - Main window layout redesign\n#### MG-597 - Panels tab\n";
// Typed ledger fixture (data-model.md): Round 4 ids are {MG-596, MG-597}; MG-406 is recorded but not Round 4.
const char* kLedgerFixture = R"({"round4": {"baseline_count": 595}, "round5": {"baseline_count": 600},
 "features": [{"id": "MG-406"}, {"id": "MG-596"}, {"id": "MG-597"}]})";

PJ item(const std::string& iid, const std::string& kind, const std::vector<std::pair<std::string, PJ>>& kw = {}) {
    const auto colon = iid.rfind(':');
    PJ base = parseOrDie(R"({"id": "", "kind": "", "shells": ["studio2"], "name": "", "purpose": "Does a thing.",
            "users": ["composer"], "frequency": "sometimes", "task": "edit", "primary": false, "current": "Today here",
            "home": {"type": "studio", "target": "edit"}, "panels_group": null, "routes": [], "keys": "Ctrl+1",
            "help": "Shows the thing you need.", "moved_by": "MG-596", "covers": [], "reachable_today": true})");
    base.set("id", PJ::string(iid));
    base.set("kind", PJ::string(kind));
    base.set("name", PJ::string(colon == std::string::npos ? iid : iid.substr(colon + 1)));
    for (const auto& [k, v] : kw) base.set(k, v);
    return base;
}

PJ home(const char* type, const char* target) {
    PJ h = PJ::obj();
    h.set("type", PJ::string(type));
    h.set("target", PJ::string(target));
    return h;
}

PJ catalogueFixture() {
    PJ cat = parseOrDie(R"({"schema_version": 1,
    "studio_pages": [{"id": "create", "name": "Create", "key": "Ctrl+1", "purpose": "p"},
                     {"id": "edit", "name": "Edit", "key": "Ctrl+2", "purpose": "p"}],
    "panels_groups": [{"id": "edit", "name": "Edit", "purpose": "p"}, {"id": "ai_setup", "name": "AI setup", "purpose": "p"}],
    "settings_sections": [{"id": "ai", "name": "AI"}], "items": []})");
    PJ& items = *cat.get("items");
    items.push(item("menu:File", "menu"));
    items.push(item("action:actionNew", "action", {{"primary", PJ::boolean(true)}, {"home", home("studio", "create")}}));
    items.push(item("dock:dockTracks", "dock", {{"panels_group", PJ::string("edit")}, {"covers", PJ::strList({"action:actionShowTracks"})}}));
    items.push(item("dialog:About", "dialog", {{"home", home("palette", "-")}}));
    items.push(item("dock:dockRoles", "dock", {{"panels_group", PJ::string("edit")}, {"home", home("panels", "edit")}}));
    items.push(item("tab:dockProviders/setup", "tab", {{"panels_group", PJ::string("ai_setup")}, {"home", home("settings", "ai")}}));
    items.push(item("tab:dockComposer/brief", "tab", {{"panels_group", PJ::string("edit")}, {"home", home("contextual", "create/right")}}));
    items.push(item("tab:dockCompare/browser", "tab", {{"panels_group", PJ::string("edit")}}));
    items.push(item("tab:dockRoles/catalog", "tab", {{"panels_group", PJ::string("edit")}}));
    return cat;
}

PJ& itemOf(PJ& cat, const std::string& id) {
    for (auto& it : cat.get("items")->a)
        if (it.str("id") == id) return it;
    static PJ none;
    return none;
}

void removeItem(PJ& cat, const std::string& id) {
    auto& a = cat.get("items")->a;
    a.erase(std::remove_if(a.begin(), a.end(), [&](const PJ& it) { return it.str("id") == id; }), a.end());
}

struct Plant {
    std::string name;
    std::function<void(PJ& cat)> mutate;  // on a copy of the catalogue fixture
    std::string expect;
    // variants: "case" (rendered md of the unmutated catalogue present, no --write-md), "valid" (--write-md),
    // "stale" (md "old\n", --docs-view), "no-inventory", "bad-catalogue", "no-roles" (--write-md), "no-ledger",
    // MG-1021 editorial changes that must pass: "plan-reworded", "plan-absent", "view-renamed"
    std::string variant = "case";
};

std::function<void(PJ&)> setField(std::string id, std::string key, PJ v) {
    return [id, key, v](PJ& cat) { itemOf(cat, id).set(key, v); };
}

const std::vector<Plant>& plants() {
    static const std::vector<Plant> p = {
        {"orphan", [](PJ& c) { removeItem(c, "dialog:About"); }, "ORPHAN dialog:About"},
        {"orphan_tab", [](PJ& c) { removeItem(c, "tab:dockRoles/catalog"); }, "ORPHAN tab:dockRoles/catalog"},
        {"orphan_covered_action", setField("dock:dockTracks", "covers", PJ::arr()), "ORPHAN action:actionShowTracks"},
        {"owner", setField("dock:dockTracks", "id", PJ::string("dock:other")), "DEFECT owner control:dockTracks/list"},
        {"duplicate", setField("dock:dockRoles", "covers", PJ::strList({"action:actionNew"})), "DEFECT duplicate action:actionNew"},
        {"missing_purpose", setField("menu:File", "purpose", PJ::string("")), "DEFECT missing menu:File: no purpose"},
        {"missing_home", setField("menu:File", "home", PJ::obj()), "DEFECT missing menu:File: no home"},
        {"missing_users", setField("menu:File", "users", PJ::arr()), "DEFECT missing menu:File: users"},
        {"missing_keys", setField("menu:File", "keys", PJ::string("")), "DEFECT missing menu:File: no keys"},
        {"bad_frequency", setField("menu:File", "frequency", PJ::string("daily")), "DEFECT missing menu:File: frequency"},
        {"unknown_page", setField("menu:File", "home", home("studio", "mix")), "DEFECT home menu:File: Studio page"},
        {"unknown_group_home", setField("dock:dockRoles", "home", home("panels", "x")), "DEFECT home dock:dockRoles: Panels group"},
        {"unknown_section", setField("tab:dockProviders/setup", "home", home("settings", "x")),
         "DEFECT home tab:dockProviders/setup: settings"},
        {"bad_contextual", setField("tab:dockComposer/brief", "home", home("contextual", "create")),
         "DEFECT home tab:dockComposer/brief: contextual"},
        {"unknown_home_type", setField("menu:File", "home", home("menu", "x")), "DEFECT home menu:File: home type"},
        {"retire_no_reason", setField("menu:File", "home", home("retire", "File")), "DEFECT home menu:File: a retired item"},
        {"group", setField("dock:dockTracks", "panels_group", PJ()), "DEFECT group dock:dockTracks"},
        {"view_only_panels", setField("action:actionNew", "home", home("panels", "edit")), "DEFECT view_only action:actionNew"},
        {"view_only_palette", setField("action:actionNew", "home", home("palette", "-")), "DEFECT view_only action:actionNew"},
        {"view_only_view_menu", setField("action:actionNew", "home", home("contextual", "View > Panels")),
         "DEFECT view_only action:actionNew"},
        {"help_empty", setField("menu:File", "help", PJ::string("")), "DEFECT help menu:File: no help"},
        {"help_long", [](PJ& c) {
             std::string s;
             for (int k = 0; k < 120; ++k) s += "x ";
             itemOf(c, "menu:File").set("help", PJ::string(s));
         },
         "DEFECT help menu:File: help text has"},
        {"help_id", setField("menu:File", "help", PJ::string("Opens dockTracks for you.")), "DEFECT help menu:File: help text names"},
        {"help_prefix", setField("menu:File", "help", PJ::string("See action:actionNew.")), "DEFECT help menu:File: help text names"},
        {"feature", setField("menu:File", "moved_by", PJ::string("MG-999")),
         "DEFECT feature menu:File: moved_by 'MG-999' is not a Round 4 feature recorded in .autonomy/ledger.json"},
        {"feature_round3", setField("menu:File", "moved_by", PJ::string("MG-406")), "DEFECT feature menu:File"},
        // MG-596: an item moved by a built feature must be reachable today
        {"reachable", [](PJ& c) {
             c.set("built_features", PJ::strList({"MG-596"}));
             itemOf(c, "menu:File").set("reachable_today", PJ::boolean(false));
         },
         "DEFECT reachable menu:File"},
        {"reachable_not_built", [](PJ& c) {
             c.set("built_features", PJ::strList({"MG-596"}));
             itemOf(c, "menu:File").set("current", PJ::string("Not built (MG-596)"));
         },
         "DEFECT reachable menu:File"},
        {"stale_markdown", [](PJ&) {}, "DEFECT stale_md", "stale"},
        {"missing_inventory", [](PJ&) {}, "DEFECT input inventory", "no-inventory"},
        {"malformed_catalogue", [](PJ&) {}, "DEFECT input catalogue", "bad-catalogue"},
        {"missing_roles_source", [](PJ&) {}, "DEFECT input tabs:roles", "no-roles"},
        {"ledger_missing", [](PJ&) {}, "DEFECT input ledger", "no-ledger"},
        {"editorial_plan_reworded", [](PJ&) {}, "0 orphans, 0 defects", "plan-reworded"},
        {"editorial_plan_absent", [](PJ&) {}, "0 orphans, 0 defects", "plan-absent"},
        {"editorial_view_renamed", [](PJ&) {}, "0 orphans, 0 defects", "view-renamed"},
        {"valid_catalogue_passes", [](PJ&) {}, "0 orphans, 0 defects", "valid"},
    };
    return p;
}

bool passes(const Plant& p) {
    return p.variant == "valid" || p.variant == "plan-reworded" || p.variant == "plan-absent" || p.variant == "view-renamed";
}

// Writes the planted repository; returns the arguments of the run (beside --root).
std::vector<std::string> plant(const Plant& p, const fs::path& root) {
    PJ cat = catalogueFixture();
    p.mutate(cat);
    writeLf(root / pathFromUtf8(kInventory), dumps(inventoryFixture(), -1));
    if (p.variant == "no-inventory") {
        std::error_code ec;
        fs::remove(root / pathFromUtf8(kInventory), ec);
    }
    if (p.variant != "no-ledger") writeLf(root / pathFromUtf8(kLedger), kLedgerFixture);
    if (p.variant == "plan-reworded") writeLf(root / pathFromUtf8(kPlan), "# plan\n## Layout redesign\n## Panels tab\n");
    else if (p.variant != "plan-absent") writeLf(root / pathFromUtf8(kPlan), kPlanFixture);
    for (const auto& [rel, text] : kSources)
        if (!(p.variant == "no-roles" && rel == "src/gui/role_views_host.cpp")) writeLf(root / pathFromUtf8(rel), text);
    writeLf(root / "gui.json", kGuiFixture);
    writeLf(root / pathFromUtf8(kCatalogue), p.variant == "bad-catalogue" ? std::string("{not json") : dumps(cat, -1));
    std::vector<std::string> args = {"--gui-inventory", utf8(root / "gui.json")};
    if (p.variant == "case" || p.variant == "plan-reworded" || p.variant == "plan-absent")
        writeLf(root / pathFromUtf8(kRendered), render(catalogueFixture()));
    if (p.variant == "view-renamed")
        writeLf((root / pathFromUtf8(kRendered)).parent_path() / "information-architecture.md", render(catalogueFixture()));
    if (p.variant == "stale") {
        writeLf(root / pathFromUtf8(kRendered), "old\n");
        args.push_back("--docs-view");
    }
    if (p.variant == "valid" || p.variant == "no-inventory" || p.variant == "no-roles") args.push_back("--write-md");
    if (p.variant == "valid") args.push_back("--docs-view");  // a freshly written view passes the docs-view check
    return args;
}

int writePlants(const fs::path& dir) {
    for (const auto& p : plants()) {
        const fs::path dest = dir / p.name;
        std::error_code ec;
        fs::remove_all(dest, ec);
        const auto args = plant(p, dest);
        writeLf(dest / "args.txt", join(args, "\n") + "\n");
        writeLf(dest / "expect.txt", std::string(passes(p) ? "0" : "1") + "\n" + p.expect + "\n");
    }
    std::cout << "ia-catalogue: " << plants().size() << " planted cases written to " << utf8(dir) << "\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context&) {
    int detected = 0;
    for (const auto& p : plants()) {
        TempTree t("ia");
        Context planted;
        planted.root = t.root();
        planted.args = plant(p, t.root());
        const auto o = runCaptured(&run, planted);
        const int want = passes(p) ? 0 : 1;
        const bool ok = o.exit == want && o.contains(p.expect);
        c.expect(p.name, ok, "exit " + std::to_string(o.exit) + ", expected " + std::to_string(want) + " with: " + p.expect);
        if (ok && want == 1) ++detected;
    }
    if (c.failed() == 0) std::cout << "ia catalogue selftest: all " << detected << " defects detected\n";
}

int run(const Context& ctx) {
    std::optional<fs::path> gui, plantDir;
    bool writeMd = false, docsView = false;
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        if (ctx.args[k] == "--gui-inventory" && k + 1 < ctx.args.size()) gui = pathFromUtf8(ctx.args[++k]);
        else if (ctx.args[k] == "--plant" && k + 1 < ctx.args.size()) plantDir = pathFromUtf8(ctx.args[++k]);
        else if (ctx.args[k] == "--write-md") writeMd = true;
        else if (ctx.args[k] == "--docs-view") docsView = true;
    }
    if (plantDir) return writePlants(*plantDir);
    return check(ctx.root, gui, docsView, writeMd);
}

}  // namespace

MG_REPO_CHECK(ia_catalogue, "ia-catalogue", "MG-584 Round 4 IA catalogue covers the UX inventories", run, selfTest);

}  // namespace mg::repo_check::ux
