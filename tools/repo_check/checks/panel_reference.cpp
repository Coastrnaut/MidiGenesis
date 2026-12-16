// panel-reference (CTest docs.panel_reference, docs.panel_reference_negative): MG-605 generate and check the panel
// reference from the IA catalogue. Port of scripts/panel_reference.py (MG-855) with the same rendering
// (byte for byte, LF), defect lines and exit codes; the cases of the former tests/scripts/test_panel_reference.py are
// the planted cases below.
//   mg_repo_check panel-reference [--root DIR] [--write] [--self-test] [--plant DIR]
// The MG-584 catalogue resources/ux/ia-catalogue.json is the single source. Every item of kind
// page, area, dock, tab, panel or dialog gets exactly one entry in tests/resources/generated/engineering/rounds/round4/panel-reference.md
// with an explicit anchor "ref-" + the id lower-cased with every run of characters outside a-z and 0-9 replaced by "-".
// Default: check the committed reference (compared byte for byte with a fresh render). --write renders it first
// (refused while the catalogue has input defects). Defect classes: undocumented, extra, duplicate_anchor, field, stale,
// input. Prints one line per problem and then "panel reference: N entries, G groups, D defects"; exit 1 when D > 0.
#include <iostream>
#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <regex>

#include "checks/gov_text.h"
#include "checks/pystyle.h"

namespace mg::repo_check {
namespace {

using py::Value;

constexpr const char* kCatalogue = "resources/ux/ia-catalogue.json";
constexpr const char* kReference = "tests/resources/generated/engineering/rounds/round4/panel-reference.md";

const std::vector<std::string> kKinds = {"page", "area", "dock", "tab", "panel", "dialog"};
const std::map<std::string, std::string> kKindWords = {{"page", "page"},
                                                       {"area", "window area"},
                                                       {"dock", "panel (dock)"},
                                                       {"tab", "panel (tab inside a dock)"},
                                                       {"panel", "panel"},
                                                       {"dialog", "window or dialog"}};
const std::map<std::string, std::string> kFrequencyWords = {
    {"every_session", "Every session"}, {"sometimes", "Sometimes"}, {"rare", "Rarely"}};
const std::set<std::string> kHomeTypes = {"studio", "contextual", "settings", "panels", "palette", "retire"};
const std::map<std::string, std::string> kContextPlaces = {{"start", "Start"}, {"header", "Header"}};
const char* const kTextFields[] = {"id", "name", "purpose", "task", "current", "keys", "help", "moved_by"};
const std::vector<std::string> kLabels = {"Id",       "What it does", "When you need it", "On the Studio tab",
                                          "In the Panels tab", "Keys", "Help line", "Today", "Moved by"};
constexpr const char* kNotAnchored = "Not anchored in the Panels tab";

std::string anchor(const std::string& itemId) {
    std::string out;
    bool pendingDash = false;
    for (char ch : py::lowerAscii(itemId)) {
        const bool keep = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9');
        if (keep) {
            if (pendingDash && !out.empty()) out += '-';
            pendingDash = false;
            out += ch;
        } else {
            pendingDash = true;
        }
    }
    return "ref-" + out;
}

std::string esc(const Value& v) { return pyt::replaceAll(pyt::join(py::split(py::str(v)), " "), "|", "\\|"); }
std::string esc(const std::string& t) { return esc(Value::string(t)); }

// Python TypeError text of value["key"] on a non-dict value.
std::string subscriptError(const Value& v) {
    switch (v.type()) {
        case Value::Type::Arr: return "list indices must be integers or slices, not str";
        case Value::Type::Str: return "string indices must be integers, not 'str'";
        default: return "'" + v.typeName() + "' object is not subscriptable";
    }
}
struct InputError {
    std::string text;
};
// data[key] with the KeyError / TypeError text Python would print as `{e}`.
const Value& sub(const Value& d, const std::string& key) {
    if (!d.isObj()) throw InputError{subscriptError(d)};
    const Value* v = d.find(key);
    if (!v) throw InputError{"'" + key + "'"};
    return *v;
}
// The elements a Python for-loop sees (a dict yields its keys, a str its characters).
std::vector<Value> iterate(const Value& v) {
    if (v.isArr()) return v.items();
    if (v.isObj()) {
        std::vector<Value> out;
        for (const auto& k : v.keys()) out.push_back(Value::string(k));
        return out;
    }
    if (v.isStr()) {
        std::vector<Value> out;
        for (char32_t c : py::codepoints(v.str())) {
            std::string ch;
            py::appendUtf8(ch, c);
            out.push_back(Value::string(ch));
        }
        return out;
    }
    throw InputError{"'" + v.typeName() + "' object is not iterable"};
}

struct Catalogue {
    std::vector<Value> pages, groups, sections, items;
    // {p["id"]: p}: the last element with an equal id wins
    static const Value* byId(const std::vector<Value>& v, const Value& key) {
        const Value* found = nullptr;
        for (const auto& p : v)
            if (py::eq(p["id"], key)) found = &p;
        return found;
    }
    const Value* page(const Value& k) const { return byId(pages, k); }
    const Value* group(const Value& k) const { return byId(groups, k); }
    const Value* section(const Value& k) const { return byId(sections, k); }
};

bool isKind(const Value& v) {
    return v.isStr() && std::find(kKinds.begin(), kKinds.end(), v.str()) != kKinds.end();
}
bool nonEmptyText(const Value* v) { return v && v->isStr() && !py::strip(v->str()).empty(); }

void validate(const Catalogue& cat, const Value& it, std::vector<std::string>& problems) {
    const Value* idv = it.find("id");
    const std::string iid = idv && idv->isStr() && !idv->str().empty() ? idv->str() : "<no id>";
    const auto bad = [&](const std::string& msg) { problems.push_back("DEFECT input " + iid + ": " + msg); };
    for (const char* f : kTextFields)
        if (!nonEmptyText(it.find(f))) bad(std::string("field '") + f + "' must be non-empty text");
    const Value* users = it.find("users");
    bool usersOk = users && users->isArr() && !users->items().empty();
    if (usersOk)
        for (const auto& u : users->items())
            if (!u.isStr() || u.str().empty()) usersOk = false;
    if (!usersOk) bad("field 'users' must be a non-empty list of names");
    const Value freq = it.get("frequency");
    if (!(freq.isStr() && kFrequencyWords.count(freq.str()))) bad("unknown frequency " + py::repr(freq));
    const Value* primary = it.find("primary");
    if (!(primary && primary->isBool())) bad("field 'primary' must be true or false");
    const Value group = it.get("panels_group");
    if (!group.isNull() && !cat.group(group)) bad("unknown panels group " + py::repr(group));
    const Value* home = it.find("home");
    if (!home || !home->isObj() || !(home->get("type").isStr() && kHomeTypes.count(home->get("type").str())) ||
        !home->get("target").isStr()) {
        bad("home must have a known type and a target");
        return;
    }
    const std::string t = (*home)["type"].str();
    const std::string target = (*home)["target"].str();
    if (t == "studio" && !cat.page(Value::string(target))) {
        bad("unknown studio page " + py::repr(Value::string(target)));
    } else if (t == "contextual") {
        const std::string place = target.substr(0, target.find('/'));
        if (!cat.page(Value::string(place)) && !kContextPlaces.count(place))
            bad("unknown contextual place " + py::repr(Value::string(place)));
    } else if (t == "settings" && !cat.section(Value::string(target))) {
        bad("unknown settings section " + py::repr(Value::string(target)));
    } else if (t == "panels" && !cat.group(Value::string(target))) {
        bad("unknown panels group " + py::repr(Value::string(target)));
    } else if (t == "retire" && py::strip(py::str(home->get("reason", Value::string("")))).empty()) {
        bad("a retired item needs a reason");
    }
}

std::optional<Catalogue> load(const fs::path& root, std::vector<std::string>& problems) {
    const fs::path path = root / pathFromUtf8(kCatalogue);
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        problems.push_back(std::string("DEFECT input catalogue: ") + kCatalogue + " is missing");
        return std::nullopt;
    }
    const auto text = py::readText(path);
    std::string err;
    const auto data = text ? py::loads(*text, &err) : std::nullopt;
    if (!data) {
        problems.push_back(std::string("DEFECT input catalogue: ") + kCatalogue + " cannot be read (" +
                           (text ? err : std::string("unreadable")) + ")");
        return std::nullopt;
    }
    Catalogue cat;
    try {
        const Value& pages = sub(*data, "studio_pages");
        const Value& groups = sub(*data, "panels_groups");
        const Value& sections = sub(*data, "settings_sections");
        cat.pages = iterate(pages);
        cat.groups = iterate(groups);
        cat.sections = iterate(sections);
        for (const auto* list : {&cat.pages, &cat.groups, &cat.sections})
            for (const auto& p : *list) sub(p, "id");
        for (const auto& i : iterate(sub(*data, "items")))
            if (i.isObj() && isKind(i.get("kind"))) cat.items.push_back(i);
    } catch (const InputError& e) {
        problems.push_back("DEFECT input catalogue: missing list " + e.text);
        return std::nullopt;
    }
    for (const auto& it : cat.items) validate(cat, it, problems);
    return cat;
}

std::string sectionOf(const Catalogue& cat, const Value& it) {
    const std::string t = it["home"]["type"].str();
    const std::string target = it["home"]["target"].str();
    if (t == "studio") return py::str((*cat.page(Value::string(target)))["name"]);
    if (t == "contextual") {
        const std::string place = target.substr(0, target.find('/'));
        const auto cp = kContextPlaces.find(place);
        if (cp != kContextPlaces.end()) return cp->second;
        return py::str((*cat.page(Value::string(place)))["name"]);
    }
    if (t == "panels") return "Panels tab only";
    if (t == "settings") return "Settings window";
    if (t == "palette") return "Command palette only";
    return "Retired";
}

std::vector<std::string> sectionOrder(const Catalogue& cat) {
    std::vector<std::string> out = {"Start"};
    for (const auto& p : cat.pages) out.push_back(py::str(p["name"]));
    for (const char* s : {"Header", "Panels tab only", "Settings window", "Command palette only", "Retired"}) out.push_back(s);
    return out;
}

std::string studioWords(const Catalogue& cat, const Value& it) {
    const Value& home = it["home"];
    const std::string t = home["type"].str();
    const std::string target = home["target"].str();
    const auto pageWords = [&](const std::string& id) {
        const Value& p = *cat.page(Value::string(id));
        return "The " + py::str(p["name"]) + " page (" + py::str(p["key"]) + ")";
    };
    if (t == "studio") return pageWords(target);
    if (t == "contextual") {
        const auto slash = target.find('/');
        const std::string place = target.substr(0, slash);
        const std::string region = slash == std::string::npos ? std::string() : target.substr(slash + 1);
        std::string where;
        if (place == "start") where = "The start screen";
        else if (place == "header") where = "The studio header, on every page";
        else where = pageWords(place);
        return region.empty() ? where : where + "; region: " + region;
    }
    if (t == "settings")
        return "Not on a Studio page: the Settings window, section " + py::str((*cat.section(Value::string(target)))["name"]);
    if (t == "panels")
        return "Not on a Studio page: open it from the Panels tab, group " + py::str((*cat.group(Value::string(target)))["name"]);
    if (t == "palette") return "Not on a Studio page: find it with the command palette or its menu";
    return "Retired (" + py::str(home["reason"]) + "); use instead: " + target;
}

std::string panelsWords(const Catalogue& cat, const Value& it) {
    Value group = it.get("panels_group");
    if (group.isNull() && it["home"]["type"].str() == "panels") group = it["home"]["target"];
    if (group.isNull()) return kNotAnchored;
    return "Group " + py::str((*cat.group(group))["name"]);
}

std::string whenWords(const Value& it) {
    std::vector<std::string> users;
    for (const auto& u : it["users"].items()) users.push_back(pyt::replaceAll(u.str(), "_", " "));
    std::string text = kFrequencyWords.at(it["frequency"].str()) + "; task: " + py::str(it["task"]) + "; for " +
                       pyt::join(users, ", ");
    return it["primary"].boolean() ? text + "; a primary task" : text;
}

std::vector<std::string> entry(const Catalogue& cat, const Value& it) {
    const std::string id = py::str(it["id"]);
    std::vector<std::string> lines = {"<a id=\"" + anchor(id) + "\"></a>", "### " + esc(it["name"]), ""};
    const std::vector<std::string> values = {"`" + esc(it["id"]) + "` (" + kKindWords.at(it["kind"].str()) + ")",
                                             esc(it["purpose"]),
                                             esc(whenWords(it)),
                                             esc(studioWords(cat, it)),
                                             esc(panelsWords(cat, it)),
                                             esc(it["keys"]),
                                             esc(it["help"]),
                                             esc(it["current"]),
                                             esc(it["moved_by"])};
    for (std::size_t k = 0; k < kLabels.size(); ++k) lines.push_back("- **" + kLabels[k] + ":** " + values[k]);
    return lines;
}

std::string render(const Catalogue& cat) {
    std::vector<std::string> out = {
        "# Panel reference (MG-605)", "",
        "Generated from [ia-catalogue.json](../../../../../../resources/ux/ia-catalogue.json) by `mg_repo_check panel-reference --write`;",
        "do not edit by hand. CTest `docs.panel_reference` fails when an entry is missing, extra or out of date.",
        "One entry for every page, window area, panel (dock or dock tab) and window of the studio: what it does, when",
        "you need it, where it lives on the Studio tab pages and in the Panels tab, and its keys. \"Today\" is the state",
        "the catalogue records; \"Moved by\" names the Round 4 feature that places it. Design:",
        "[information-architecture.md](../../../../../../docs/lab/engineering/rounds/round4/ux/information-architecture.md).", "", "## Studio pages", "",
        "| Page | Key | Purpose |", "|---|---|---|"};
    for (const auto& p : cat.pages) out.push_back("| " + esc(p["name"]) + " | " + esc(p["key"]) + " | " + esc(p["purpose"]) + " |");
    for (const char* l : {"", "## Panels tab", "", "Every panel has one anchor group in the Panels tab.", "",
                          "| Group | Purpose | Panels |", "|---|---|---|"})
        out.push_back(l);
    for (const auto& g : cat.groups) {
        std::vector<std::string> links;
        for (const auto& it : cat.items)
            if (py::eq(it.get("panels_group"), g["id"]))
                links.push_back("[" + esc(it["name"]) + "](#" + anchor(py::str(it["id"])) + ")");
        out.push_back("| " + esc(g["name"]) + " | " + esc(g["purpose"]) + " | " +
                      (links.empty() ? std::string("None") : pyt::join(links, ", ")) + " |");
    }
    std::map<std::string, std::vector<const Value*>> bySection;
    for (const auto& it : cat.items) bySection[sectionOf(cat, it)].push_back(&it);
    for (const auto& name : sectionOrder(cat)) {
        out.insert(out.end(), {"", "## " + name, ""});
        const auto f = bySection.find(name);
        if (f == bySection.end() || f->second.empty()) {
            out.push_back("None.");
            continue;
        }
        for (std::size_t n = 0; n < f->second.size(); ++n) {
            if (n) out.push_back("");
            const auto e = entry(cat, *f->second[n]);
            out.insert(out.end(), e.begin(), e.end());
        }
    }
    return pyt::join(out, "\n") + "\n";
}

void check(const Catalogue& cat, const fs::path& root, std::vector<std::string>& problems) {
    const std::string expected = render(cat);
    std::vector<std::pair<std::string, std::string>> produced;  // anchor -> first id, insertion order
    const auto producedFind = [&](const std::string& a) -> const std::string* {
        for (const auto& [k, v] : produced)
            if (k == a) return &v;
        return nullptr;
    };
    for (const auto& it : cat.items) {
        const std::string id = py::str(it["id"]);
        const std::string a = anchor(id);
        if (const std::string* first = producedFind(a)) problems.push_back("DEFECT duplicate_anchor " + a + ": " + *first + " and " + id);
        else produced.emplace_back(a, id);
    }
    const fs::path path = root / pathFromUtf8(kReference);
    std::error_code ec;
    std::optional<std::string> raw;
    if (fs::exists(path, ec)) raw = readText(path);
    if (!raw) problems.push_back(std::string("DEFECT stale ") + kReference + ": missing; run with --write");
    const std::string text = raw.value_or(std::string());
    const std::vector<std::string> lines = pyt::split(pyt::replaceAll(text, "\r\n", "\n"), '\n');
    static const std::regex anchorLine(R"rx(<a id="(ref-[a-z0-9-]+)"></a>)rx");
    std::vector<std::string> seenOrder;
    std::map<std::string, int> seen;
    std::map<std::string, std::vector<std::string>> blocks;
    std::optional<std::string> current;
    for (const auto& line : lines) {
        std::smatch m;
        if (std::regex_match(line, m, anchorLine)) {
            current = m[1].str();
            if (!seen.count(*current)) seenOrder.push_back(*current);
            ++seen[*current];
            blocks[*current];
            continue;
        }
        if (pyt::startsWith(line, "## ")) current.reset();
        else if (current) blocks[*current].push_back(line);
    }
    for (const auto& a : seenOrder)
        if (seen[a] > 1)
            problems.push_back("DEFECT duplicate_anchor " + a + ": appears " + std::to_string(seen[a]) + " times in " + kReference);
    for (const auto& [a, iid] : produced)
        if (!seen.count(a)) problems.push_back("DEFECT undocumented " + iid + ": no entry with anchor " + a);
    for (const auto& a : seenOrder)
        if (!producedFind(a)) problems.push_back("DEFECT extra " + a + ": no catalogue item renders to this anchor");
    for (const auto& a : seenOrder)
        for (const auto& label : kLabels) {
            bool has = false;
            for (const auto& b : blocks[a])
                if (pyt::startsWith(b, "- **" + label + ":**")) has = true;
            if (!has) problems.push_back("DEFECT field " + a + ": missing '" + label + "'");
        }
    static const std::regex link(R"(\]\(#(ref-[a-z0-9-]+)\))");
    for (std::sregex_iterator i(text.begin(), text.end(), link), end; i != end; ++i)
        if (!seen.count((*i)[1].str())) problems.push_back("DEFECT undocumented " + (*i)[1].str() + ": Panels tab link without an entry");
    if (raw && *raw != expected) {
        const auto exp = pyt::split(expected, '\n');
        const auto got = pyt::split(text, '\n');
        const std::size_t lim = std::min(exp.size(), got.size());
        std::size_t n = lim;
        for (std::size_t k = 0; k < lim; ++k)
            if (exp[k] != got[k]) {
                n = k;
                break;
            }
        problems.push_back(std::string("DEFECT stale ") + kReference + ": differs from the catalogue render at line " +
                           std::to_string(n + 1) + "; run with --write");
    }
}

int runOn(const fs::path& root, bool write) {
    std::vector<std::string> problems;
    const auto cat = load(root, problems);
    if (cat && problems.empty()) {
        if (write) py::writeText(root / pathFromUtf8(kReference), render(*cat));
        check(*cat, root, problems);
    }
    for (const auto& p : problems) std::cout << p << "\n";
    std::cout << "panel reference: " << (cat ? cat->items.size() : 0) << " entries, " << (cat ? cat->groups.size() : 0)
              << " groups, " << problems.size() << " defects\n";
    return problems.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases (the former tests/scripts/test_panel_reference.py) ----

Value obj(std::initializer_list<std::pair<const char*, Value>> kv) {
    Value o = Value::object();
    for (const auto& [k, v] : kv) o.set(k, v);
    return o;
}
Value str(const char* s) { return Value::string(s); }
Value strs(std::initializer_list<const char*> l) {
    Value a = Value::array();
    for (const char* s : l) a.push(str(s));
    return a;
}

Value item(const std::string& iid, const char* kind, std::initializer_list<std::pair<const char*, Value>> kw = {}) {
    const std::string name = iid.substr(iid.rfind(':') + 1);
    Value base = obj({{"id", Value::string(iid)},
                      {"kind", str(kind)},
                      {"shells", strs({"studio2"})},
                      {"name", Value::string(name)},
                      {"purpose", str("Does a thing.")},
                      {"users", strs({"new_user", "composer"})},
                      {"frequency", str("sometimes")},
                      {"task", str("edit")},
                      {"primary", Value::boolean(false)},
                      {"current", str("Today here")},
                      {"home", obj({{"type", str("studio")}, {"target", str("edit")}})},
                      {"panels_group", Value()},
                      {"routes", Value::array()},
                      {"keys", str("Ctrl+2")},
                      {"help", str("Shows the thing you need.")},
                      {"moved_by", str("MG-596")},
                      {"covers", Value::array()},
                      {"reachable_today", Value::boolean(true)}});
    for (const auto& [k, v] : kw) base.set(k, v);
    return base;
}
Value home(const char* type, const char* target) { return obj({{"type", str(type)}, {"target", str(target)}}); }

Value syntheticCatalogue() {
    const auto page = [](const char* id, const char* name, const char* key, const char* purpose) {
        return obj({{"id", str(id)}, {"name", str(name)}, {"key", str(key)}, {"purpose", str(purpose)}});
    };
    Value pages = Value::array({page("create", "Create", "Ctrl+1", "Make songs."), page("edit", "Edit", "Ctrl+2", "Change notes."),
                                page("arrange", "Arrange", "Ctrl+3", "Shape."), page("review", "Review", "Ctrl+4", "Decide.")});
    Value groups = Value::array({obj({{"id", str("edit")}, {"name", str("Edit")}, {"purpose", str("Editing panels.")}}),
                                 obj({{"id", str("ai_setup")}, {"name", str("AI setup")}, {"purpose", str("Providers.")}})});
    Value sections = Value::array({obj({{"id", str("ai")}, {"name", str("AI")}})});
    Value items = Value::array({
        item("menu:File", "menu"),
        item("action:actionNew", "action"),
        item("page:edit", "page", {{"primary", Value::boolean(true)}}),
        item("area:header", "area", {{"home", home("contextual", "header/top bar")}}),
        item("dock:dockTracks", "dock",
             {{"panels_group", str("edit")}, {"home", home("contextual", "edit/left")}, {"purpose", str("Tracks | mute\nand solo.")}}),
        item("tab:dockProviders/setup", "tab", {{"panels_group", str("ai_setup")}, {"home", home("settings", "ai")}}),
        item("tab:dockRoles/catalog", "tab", {{"panels_group", str("edit")}, {"home", home("panels", "edit")}}),
        item("panel:RegionLockPanel", "panel", {{"panels_group", str("edit")}, {"home", home("contextual", "edit/right")}}),
        item("dialog:About", "dialog", {{"home", home("palette", "-")}}),
        item("dialog:Start", "dialog", {{"home", home("contextual", "start/screen")}}),
    });
    return obj({{"schema_version", Value::integer(1)},
                {"studio_pages", pages},
                {"panels_groups", groups},
                {"settings_sections", sections},
                {"items", items}});
}

std::string renderOf(const Value& catalogueJson) {
    TempTree t("panel-reference-render");
    gov::writeFile(t.root(), kCatalogue, py::dumps(catalogueJson));
    std::vector<std::string> problems;
    const auto cat = load(t.root(), problems);
    return cat && problems.empty() ? render(*cat) : std::string();
}

// One planted root: the synthetic catalogue (optionally edited), the reference rendered from the unedited catalogue
// (optionally edited), and the expected defect.
struct Spec {
    std::string name;
    std::function<void(Value&)> editCatalogue;
    std::function<std::optional<std::string>(const std::string&)> editDoc;  // nullopt: no reference file
    std::string catalogueText;                                               // non-empty: written instead of JSON
    bool removeCatalogue = false;
    std::vector<std::string> needles;
    int wantExit = 1;
    std::vector<std::string> args;
};

std::vector<gov::Plant> plants() {
    const Value base = syntheticCatalogue();
    const std::string doc = renderOf(base);
    const auto keepDoc = [](const std::string& d) { return std::optional<std::string>(d); };
    const auto setItem = [](std::size_t i, const char* key, Value v) {
        return [i, key, v](Value& c) { c["items"].at(static_cast<long long>(i)).set(key, v); };
    };
    std::vector<Spec> specs = {
        {"clean", nullptr, keepDoc, "", false, {"panel reference: 8 entries, 2 groups, 0 defects"}, 0, {}},
        {"undocumented", [](Value& c) { c["items"].push(item("dock:dockNew", "dock", {{"panels_group", str("edit")}})); }, keepDoc,
         "", false, {"DEFECT undocumented dock:dockNew"}},
        {"extra", nullptr,
         [](const std::string& d) { return std::optional<std::string>(d + "\n<a id=\"ref-dock-gone\"></a>\n### Gone\n"); }, "",
         false, {"DEFECT extra ref-dock-gone"}},
        {"duplicate_anchor_catalogue", [](Value& c) { c["items"].push(item("dock:docktracks", "dock")); }, keepDoc, "", false,
         {"DEFECT duplicate_anchor ref-dock-docktracks"}},
        {"duplicate_anchor_document", nullptr,
         [](const std::string& d) {
             std::string block = d.substr(d.find("<a id=\"ref-dock-docktracks\">"));
             block = block.substr(0, block.find("\n\n<a id=") + 1);
             return std::optional<std::string>(d + "\n" + block);
         },
         "", false, {"DEFECT duplicate_anchor ref-dock-docktracks"}},
        {"field", nullptr, [](const std::string& d) { return std::optional<std::string>(pyt::replaceFirst(d, "- **Keys:** Ctrl+2\n", "")); },
         "", false, {"DEFECT field"}},
        {"stale", nullptr,
         [](const std::string& d) { return std::optional<std::string>(pyt::replaceFirst(d, "Shows the thing you need.", "Hand edit.")); },
         "", false, {"DEFECT stale", "line"}},
        {"stale_crlf", nullptr, [](const std::string& d) { return std::optional<std::string>(pyt::replaceAll(d, "\n", "\r\n")); }, "",
         false, {"DEFECT stale"}},
        {"input_missing", nullptr, keepDoc, "", true, {"DEFECT input"}},
        {"input_bad_json", nullptr, keepDoc, "{not json", false, {"DEFECT input"}},
        {"input_unknown_group", setItem(4, "panels_group", str("nowhere")), keepDoc, "", false, {"DEFECT input dock:dockTracks"}},
        {"input_unknown_frequency", setItem(4, "frequency", str("often")), keepDoc, "", false, {"DEFECT input dock:dockTracks"}},
        {"input_empty_field", setItem(4, "help", str("")), keepDoc, "", false, {"DEFECT input dock:dockTracks"}},
        {"input_unknown_page", setItem(2, "home", home("studio", "mix")), keepDoc, "", false, {"DEFECT input page:edit"}},
        {"write_refused_on_input_defect", setItem(4, "frequency", str("often")), keepDoc, "", false, {"DEFECT input"}, 1,
         {"--write"}},
        {"missing_reference", nullptr, [](const std::string&) { return std::optional<std::string>(); }, "", false,
         {"DEFECT undocumented page:edit", "DEFECT stale"}},
    };
    std::vector<gov::Plant> out;
    for (const auto& s : specs) {
        Value cat = base;
        if (s.editCatalogue) s.editCatalogue(cat);
        const std::string catText = !s.catalogueText.empty() ? s.catalogueText : py::dumps(cat);
        const std::optional<std::string> ref = s.editDoc(doc);
        const bool removeCat = s.removeCatalogue;
        gov::Plant p{s.name,
                     [catText, ref, removeCat](const fs::path& d, const fs::path&) {
                         if (!removeCat) gov::writeFile(d, kCatalogue, catText);
                         else fs::create_directories(d / pathFromUtf8("docs/lab/engineering/rounds/round4/ux"));
                         if (ref) py::writeText(d / pathFromUtf8(kReference), *ref);
                     },
                     s.wantExit, s.needles, s.args};
        out.push_back(p);
    }
    return out;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "panel-reference");
    bool write = false;
    for (const auto& a : ctx.args) {
        if (a == "--write") write = true;
        else {
            std::cout << "usage: mg_repo_check panel-reference [--root DIR] [--write] [--self-test] [--plant DIR]\n";
            return kExitError;
        }
    }
    return runOn(ctx.root, write);
}

int runPlanted(const Context& ctx) { return run(ctx); }

void selfTest(Cases& c, const Context& ctx) {
    const int before = c.failed();
    const auto ps = plants();
    const int detected = gov::runPlants(c, ps, ctx.root, &runPlanted);
    // the write refusal leaves the reference unchanged
    {
        const auto& p = ps[14];
        TempTree t(p.name);
        p.make(t.root(), ctx.root);
        const auto beforeDoc = readText(t.root() / pathFromUtf8(kReference));
        Context x;
        x.root = t.root();
        x.args = p.args;
        const auto o = runCaptured(&runPlanted, x);
        c.expect("write_refused_keeps_reference", o.exit == 1 && beforeDoc == readText(t.root() / pathFromUtf8(kReference)));
    }
    // determinism and LF: a second --write renders the same bytes, no CRLF
    {
        const auto& p = ps[0];
        TempTree t(p.name);
        p.make(t.root(), ctx.root);
        const auto first = readText(t.root() / pathFromUtf8(kReference)).value_or(std::string());
        Context x;
        x.root = t.root();
        x.args = {"--write"};
        const auto o = runCaptured(&runPlanted, x);
        const auto second = readText(t.root() / pathFromUtf8(kReference)).value_or(std::string());
        c.expect("deterministic_and_lf", o.exit == 0 && first == second && first.find("\r\n") == std::string::npos);
        // content of the synthetic render
        bool content = first.find("<a id=\"ref-dock-docktracks\"></a>") != std::string::npos &&
                       first.find("menu:File") == std::string::npos && first.find("actionNew") == std::string::npos &&
                       first.find("Tracks \\| mute and solo.") != std::string::npos &&
                       first.find(kNotAnchored) != std::string::npos &&
                       first.find("Sometimes; task: edit; for new user, composer") != std::string::npos &&
                       first.find("## Retired\n\nNone.") != std::string::npos &&
                       first.find("[dockTracks](#ref-dock-docktracks)") != std::string::npos;
        for (const auto& label : kLabels) {
            std::size_t n = 0, pos = 0;
            const std::string needle = "- **" + label + ":**";
            while ((pos = first.find(needle, pos)) != std::string::npos) {
                ++n;
                pos += needle.size();
            }
            if (n != 8) content = false;
        }
        c.expect("content", content);
    }
    c.expect("anchor_rule", anchor("tab:dockRoles/catalog") == "ref-tab-dockroles-catalog" &&
                                anchor("dialog:QFileDialog:Export preview as MIDI") ==
                                    "ref-dialog-qfiledialog-export-preview-as-midi" &&
                                anchor("dock:dockTracks") == "ref-dock-docktracks");
    if (c.failed() == before) std::cout << "panel reference selftest: all " << detected << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(panel_reference, "panel-reference", "MG-605 panel reference generated from the Round 4 IA catalogue", run,
              selfTest);

}  // namespace mg::repo_check
