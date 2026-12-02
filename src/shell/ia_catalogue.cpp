// Round 4 information-architecture catalogue (MG-598). See include/midigenesis/shell/ia_catalogue.h.
#include "midigenesis/shell/ia_catalogue.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::shell::detail {
extern const unsigned char kIaCatalogue[];
extern const std::size_t kIaCatalogueSize;
}  // namespace mg::shell::detail

namespace mg::shell {

bool IaItem::inShell(std::string_view shell) const {
    return std::find(shells.begin(), shells.end(), shell) != shells.end();
}

bool IaItem::isPanel() const { return kind == "dock" || kind == "tab" || kind == "panel"; }

bool IaItem::retired() const { return homeType == "retire"; }

std::string_view IaItem::localId() const {
    const std::string_view v(id);
    const auto colon = v.find(':');
    return colon == std::string_view::npos ? v : v.substr(colon + 1);
}

const IaItem* IaCatalogue::find(std::string_view id) const {
    for (const auto& i : items)
        if (i.id == id) return &i;
    return nullptr;
}

const IaItem* IaCatalogue::owner(std::string_view inventoryId, std::string_view shell) const {
    if (const IaItem* own = find(inventoryId); own && own->inShell(shell) && !own->retired()) return own;
    for (const auto& i : items) {
        if (!i.inShell(shell) || i.retired()) continue;
        if (std::find(i.covers.begin(), i.covers.end(), inventoryId) != i.covers.end()) return &i;
    }
    return nullptr;
}

std::vector<std::string> IaCatalogue::inventoryCommands(std::string_view shell) const {
    std::vector<std::string> out;
    std::set<std::string, std::less<>> seen;
    auto add = [&](std::string_view full) {
        if (full.rfind("action:", 0) != 0) return;
        const std::string id(full.substr(7));
        if (seen.insert(id).second) out.push_back(id);
    };
    for (const auto& i : items) {
        if (!i.inShell(shell) || i.retired()) continue;
        if (i.kind == "action") add(i.id);
        for (const auto& c : i.covers) add(c);
    }
    return out;
}

std::vector<const IaItem*> IaCatalogue::panels(std::string_view shell) const {
    std::vector<const IaItem*> out;
    for (const auto& i : items)
        if (i.isPanel() && i.inShell(shell) && !i.retired()) out.push_back(&i);
    return out;
}

namespace {
std::string str(const Json& j) { return j.isString() ? j.asString() : std::string(); }

std::vector<std::string> strings(const Json& j) {
    std::vector<std::string> out;
    if (!j.isArray()) return out;
    for (const Json& v : j.asArray())
        if (v.isString()) out.push_back(v.asString());
    return out;
}

std::vector<IaSection> sections(const Json& j) {
    std::vector<IaSection> out;
    if (!j.isArray()) return out;
    for (const Json& v : j.asArray()) out.push_back({str(v["id"]), str(v["name"]), str(v["purpose"])});
    return out;
}
}  // namespace

Result<IaCatalogue> parseIaCatalogue(std::string_view json) {
    auto parsed = Json::parse(json);
    if (!parsed.ok()) return Error{"shell.catalogue.parse", "the catalogue is not valid JSON: " + parsed.error().message};
    const Json& root = parsed.value();
    if (!root.isObject() || !root["items"].isArray()) return Error{"shell.catalogue.parse", "the catalogue has no items array"};
    IaCatalogue c;
    c.settingsSections = sections(root["settings_sections"]);
    c.panelsGroups = sections(root["panels_groups"]);
    for (const Json& it : root["items"].asArray()) {
        IaItem i;
        i.id = str(it["id"]);
        i.kind = str(it["kind"]);
        if (i.id.empty() || i.kind.empty()) return Error{"shell.catalogue.parse", "a catalogue item has no id or kind"};
        i.name = str(it["name"]);
        i.help = str(it["help"]);
        i.keys = str(it["keys"]);
        i.homeType = str(it["home"]["type"]);
        i.homeTarget = str(it["home"]["target"]);
        i.panelsGroup = str(it["panels_group"]);
        i.shells = strings(it["shells"]);
        i.covers = strings(it["covers"]);
        i.reachableToday = it.contains("reachable_today") ? it["reachable_today"].asBool(true) : true;
        i.primary = it["primary"].asBool(false);
        c.items.push_back(std::move(i));
    }
    return c;
}

std::string_view embeddedIaCatalogueText() {
    return {reinterpret_cast<const char*>(detail::kIaCatalogue), detail::kIaCatalogueSize};
}

const Result<IaCatalogue>& embeddedIaCatalogue() {
    static const Result<IaCatalogue> r = parseIaCatalogue(embeddedIaCatalogueText());
    return r;
}

}  // namespace mg::shell
