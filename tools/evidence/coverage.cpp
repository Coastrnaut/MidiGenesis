#include "coverage.h"

namespace mgevidence::coverage {

namespace {

std::string number(const mg::Json& v) { return std::to_string(v.isInt() ? v.asInt() : 0); }

}  // namespace

mg::Json of(const mg::Json& statusRows, const std::set<std::string>& skipped) {
    std::int64_t ran = 0, reused = 0, open = 0;
    mg::Json list = mg::Json::array();
    for (const auto& s : statusRows.asArray()) {
        const std::string id = s["id"].asString(), status = s["status"].asString();
        if (skipped.count(id)) {
            mg::Json x = mg::Json::object();
            x["id"] = mg::Json(id);
            x["reason"] = s["reason"];
            list.push(x);
        } else if (status == "ran") {
            ++ran;
        } else if (status == "reused") {
            ++reused;
        } else {
            ++open;
        }
    }
    mg::Json c = mg::Json::object();
    c["registered"] = mg::Json(static_cast<std::int64_t>(statusRows.asArray().size()));
    c["ran"] = mg::Json(ran);
    c["reused"] = mg::Json(reused);
    c["skipped"] = mg::Json(static_cast<std::int64_t>(list.asArray().size()));
    c["not_completed"] = mg::Json(open);
    c["skipped_entries"] = list;
    return c;
}

bool has(const mg::Json& doc) {
    return doc.isObject() && doc.contains("coverage") && doc["coverage"].isObject() &&
           doc["coverage"]["skipped_entries"].isArray();
}

std::set<std::string> skippedIds(const mg::Json& doc) {
    std::set<std::string> ids;
    if (has(doc))
        for (const auto& s : doc["coverage"]["skipped_entries"].asArray()) ids.insert(s["id"].asString());
    return ids;
}

std::string reasonOf(const mg::Json& doc, const std::string& id) {
    if (has(doc))
        for (const auto& s : doc["coverage"]["skipped_entries"].asArray())
            if (s["id"].asString() == id) return s["reason"].asString();
    return "";
}

std::string line(const mg::Json& block) {
    std::string list;
    for (const auto& s : block["skipped_entries"].asArray())
        list += (list.empty() ? "" : "; ") + s["id"].asString() + ": " + s["reason"].asString();
    std::string out = number(block["ran"]) + " of " + number(block["registered"]) + " ran, " + number(block["reused"]) +
                      " reused, " + number(block["skipped"]) + " skipped (" + list + ")";
    if (block["not_completed"].isInt() && block["not_completed"].asInt() > 0)
        out += ", " + number(block["not_completed"]) + " not completed";
    return out;
}

}  // namespace mgevidence::coverage
