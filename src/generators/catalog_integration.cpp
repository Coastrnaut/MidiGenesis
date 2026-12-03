// MG-252 catalog integration rules (see catalog_integration.h).
#include "midigenesis/generators/catalog_integration.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace mg::gen {

const std::vector<std::string>& catalogCategoryVocabulary() {
    static const std::vector<std::string> v = {
        "accompaniment", "ambient",  "arpeggio", "automata",  "bass",    "canon",       "chaos",      "counterpoint", "drums",
        "energy",        "expectation", "expression", "form", "fractal", "graph",      "groove",     "idiom",        "lsystem",
        "math",          "melody",   "minimalism", "motif",   "orchestration", "phrase", "progression", "rhythm",     "search",
        "sequence",      "serial",   "spectral", "stochastic", "technique", "texture",  "tonal",      "transition",   "voice_leading"};
    return v;
}

namespace {
bool identifier(const std::string& s, std::size_t maxLen) {
    if (s.empty() || s.size() > maxLen) return false;
    if (s[0] < 'a' || s[0] > 'z') return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}
bool knownRole(TrackRole r) {
    int i = static_cast<int>(r);
    return i >= 0 && i <= static_cast<int>(TrackRole::Other);
}
}  // namespace

bool isCatalogId(const std::string& s) { return identifier(s, 64); }
bool isCatalogParamName(const std::string& s) { return identifier(s, 32); }

std::vector<CatalogGap> validateCatalogMetadata(const GeneratorRegistry& registry, std::size_t target) {
    std::vector<CatalogGap> gaps;
    const auto all = registry.list(true);
    const auto& vocab = catalogCategoryVocabulary();
    std::set<std::string> ids, names;
    for (const auto& s : all) {
        auto gap = [&](const char* kind, std::string detail) { gaps.push_back({s.id, kind, std::move(detail)}); };
        if (!isCatalogId(s.id)) gap("metadata", "id does not match ^[a-z][a-z0-9_]{0,63}$");
        if (!ids.insert(s.id).second) gap("duplicate", "id registered twice");
        if (s.name.empty()) gap("metadata", "empty name");
        else if (!names.insert(s.name).second) gap("duplicate", "name '" + s.name + "' used by another strategy");
        if (s.version < 1) gap("metadata", "version below 1");
        if (!std::binary_search(vocab.begin(), vocab.end(), s.category)) gap("vocabulary", "category '" + s.category + "' is not in the catalog vocabulary");
        if (s.roles.empty()) gap("metadata", "no roles");
        std::set<int> roles;
        for (auto r : s.roles) {
            if (!knownRole(r)) gap("vocabulary", "role outside the TrackRole vocabulary");
            if (!roles.insert(static_cast<int>(r)).second) gap("metadata", "role " + roleName(r) + " listed twice");
        }
        if (s.description.size() < 20) gap("metadata", "description shorter than 20 characters");
        if (s.provenance.empty()) gap("metadata", "empty provenance");
        if (s.seedPolicy != SeedPolicy::Open && s.seedPolicyReason.empty()) gap("metadata", "seed policy " + seedPolicyName(s.seedPolicy) + " without a reason");
        std::set<std::string> params;
        for (const auto& p : s.params) {
            if (!isCatalogParamName(p.name)) gap("parameter", "parameter name '" + p.name + "' does not match ^[a-z][a-z0-9_]{0,31}$");
            if (!params.insert(p.name).second) gap("parameter", "parameter '" + p.name + "' declared twice");
            if (!std::isfinite(p.min) || !std::isfinite(p.max) || !std::isfinite(p.def)) gap("parameter", "parameter '" + p.name + "' has a non-finite bound or default");
            else {
                if (!(p.min < p.max)) gap("parameter", "parameter '" + p.name + "' needs min < max");
                if (p.def < p.min || p.def > p.max) gap("parameter", "parameter '" + p.name + "' default outside [min, max]");
                if (p.integer && (p.min != std::floor(p.min) || p.max != std::floor(p.max) || p.def != std::floor(p.def)))
                    gap("parameter", "integer parameter '" + p.name + "' needs whole-number bounds and default");  // MG-621
            }
            if (p.description.empty()) gap("parameter", "parameter '" + p.name + "' has no description");
        }
    }
    if (all.size() < target)
        gaps.push_back({"*", "count", std::to_string(all.size()) + " strategies registered, target is " + std::to_string(target) + " (short by " +
                                          std::to_string(target - all.size()) + ")"});
    return gaps;
}

}  // namespace mg::gen
