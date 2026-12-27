#include "midigenesis/ai/model_names.h"

#include <algorithm>
#include <initializer_list>

namespace mg::ai {
namespace {

bool hasAny(const Json& o, std::initializer_list<const char*> keys) {
    for (const char* k : keys)
        if (o.contains(k)) return true;
    return false;
}

void walk(const std::string& output, const Json& j, const std::string& place, std::vector<ModelNameFinding>& out) {
    if (j.isArray()) {
        const auto& a = j.asArray();
        for (std::size_t i = 0; i < a.size(); ++i) walk(output, a[i], place + "[" + std::to_string(i) + "]", out);
        return;
    }
    if (!j.isObject()) return;
    // "model" alone is also a setting's name; beside the marks of an answer it is the served model.
    const bool served = hasAny(j, {"model_served", "served_model"}) || (j.contains("model") && hasAny(j, {"stop_reason", "usage", "tokens"}));
    const bool pinned = hasAny(j, {"model_pinned", "pinned_model"}) || (!j.contains("model") && j.contains("requested_model"));
    // The configuration of a run (selection, model, pinned_model) names a chosen model, not an answer.
    const bool setting = j.contains("model") && !served;
    const char* result = j.contains("outcome") ? "outcome" : "state";
    const bool failed = j.contains(result) && j[result].isString() && j[result].asString() != "ok" && j[result].asString() != "replied";
    if (served && !pinned) out.push_back({output, place, "pinned"});
    if (pinned && !served && !setting && !failed) out.push_back({output, place, "served"});
    for (const auto& [key, value] : j.asObject()) walk(output, value, place.empty() ? key : place + "." + key, out);
}

}  // namespace

std::vector<ModelNameFinding> modelNameFindings(const std::string& output, const Json& document) {
    std::vector<ModelNameFinding> out;
    walk(output, document, "", out);
    return out;
}

std::string modelNamesText(const std::string& served, const std::string& pinned) {
    if (served.empty() || served == pinned) return pinned;
    return pinned.empty() ? served : served + ", pinned " + pinned;
}

std::string clipModelName(const std::string& name) {
    std::size_t n = std::min(name.size(), kModelNameMaxBytes);
    while (n > 0 && n < name.size() && (static_cast<unsigned char>(name[n]) & 0xC0) == 0x80) --n;
    return name.substr(0, n);
}

std::string otherModelText(const std::string& served, const std::string& asked) {
    const std::string who = served.empty() ? "The answer does not say which model wrote it; you asked for '" + asked + "'."
                                           : "The model '" + served + "' answered, not '" + asked + "', which you asked for.";
    return who + " The answer was paid for, so it is kept. Nothing was sent again.";
}

}  // namespace mg::ai
