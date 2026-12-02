// Round 4 IA catalogue at run time (MG-596, MG-597). See include/midigenesis/shell/ia_catalogue.h.
#include "midigenesis/shell/ia_catalogue.h"

#include <cstddef>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::shell {

namespace detail {
extern const unsigned char kIaCatalogue[];
extern const std::size_t kIaCatalogueSize;
}  // namespace detail

const IaItem* IaCatalogue::find(std::string_view id) const {
    for (const auto& it : items)
        if (it.id == id) return &it;
    return nullptr;
}

const IaGroup* IaCatalogue::group(std::string_view id) const {
    for (const auto& g : groups)
        if (g.id == id) return &g;
    return nullptr;
}

std::vector<const IaItem*> IaCatalogue::panels() const {
    std::vector<const IaItem*> out;
    for (const auto& it : items)
        if (!it.panelsGroup.empty()) out.push_back(&it);
    return out;
}

std::vector<const IaItem*> IaCatalogue::panelsIn(std::string_view g) const {
    std::vector<const IaItem*> out;
    for (const auto& it : items)
        if (it.panelsGroup == g) out.push_back(&it);
    return out;
}

Result<IaCatalogue> parseIaCatalogue(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok()) return Error{"shell.ia.json", "the IA catalogue is not valid JSON: " + parsed.error().message};
    const Json& j = parsed.value();
    if (!j.isObject()) return Error{"shell.ia.json", "the IA catalogue is not a JSON object"};
    for (const char* key : {"studio_pages", "panels_groups", "items"})
        if (!j[key].isArray()) return Error{"shell.ia.section", std::string("the IA catalogue has no '") + key + "' list"};
    IaCatalogue c;
    for (const auto& p : j["studio_pages"].asArray())
        c.pages.push_back({p["id"].asString(), p["name"].asString(), p["key"].asString(), p["purpose"].asString()});
    for (const auto& g : j["panels_groups"].asArray()) c.groups.push_back({g["id"].asString(), g["name"].asString(), g["purpose"].asString()});
    std::set<std::string> ids;
    for (const auto& x : j["items"].asArray()) {
        IaItem it;
        it.id = x["id"].asString();
        it.kind = x["kind"].asString();
        it.name = x["name"].asString();
        it.purpose = x["purpose"].asString();
        it.help = x["help"].asString();
        it.keys = x["keys"].asString();
        it.homeType = x["home"]["type"].asString();
        it.homeTarget = x["home"]["target"].asString();
        it.panelsGroup = x["panels_group"].isString() ? x["panels_group"].asString() : std::string();
        it.current = x["current"].asString();
        it.movedBy = x["moved_by"].asString();
        it.primary = x["primary"].asBool();
        it.reachable = x["reachable_today"].asBool();
        if (x["covers"].isArray())
            for (const auto& cv : x["covers"].asArray()) it.covers.push_back(cv.asString());
        if (it.id.empty() || it.name.empty()) return Error{"shell.ia.item", "an IA catalogue item has no id or name"};
        if (!ids.insert(it.id).second) return Error{"shell.ia.duplicate", "the IA catalogue lists " + it.id + " twice"};
        if (it.homeType != "retire" && it.help.empty()) return Error{"shell.ia.help", it.id + " has no help text"};
        if (!it.panelsGroup.empty() && !c.group(it.panelsGroup))
            return Error{"shell.ia.group", it.id + " names the unknown Panels group " + it.panelsGroup};
        c.items.push_back(std::move(it));
    }
    return c;
}

std::string_view embeddedIaCatalogueText() {
    return {reinterpret_cast<const char*>(detail::kIaCatalogue), detail::kIaCatalogueSize};
}

namespace {
struct Loaded {
    IaCatalogue catalogue;
    std::string error;
};
const Loaded& loaded() {
    static const Loaded l = [] {
        Loaded out;
        auto r = parseIaCatalogue(embeddedIaCatalogueText());
        if (r.ok()) out.catalogue = std::move(r.value());
        else out.error = r.error().code + ": " + r.error().message;
        return out;
    }();
    return l;
}
}  // namespace

const IaCatalogue& iaCatalogue() { return loaded().catalogue; }
std::string iaCatalogueError() { return loaded().error; }

}  // namespace mg::shell
