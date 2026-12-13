// See refusals.h.
#include "refusals.h"

#include "canonjson.h"

#include <array>

namespace mgevidence {

namespace {

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::vector<std::string> components(const fs::path& p) {
    std::vector<std::string> out;
    for (const auto& part : p) {
        std::string s = lower(pathToUtf8(part));
        if (!s.empty() && s != "/" && s != "\\") out.push_back(s);
    }
    return out;
}

fs::path absoluteNormal(const fs::path& p) {
    std::error_code ec;
    fs::path a = fs::absolute(p, ec);
    if (ec) a = p;
    return a.lexically_normal();
}

struct Rule {
    std::array<const char*, 4> parts;
    std::size_t n;
    const char* code;
    const char* what;
};

// Sequences of components (relative to any folder) that are refused.
constexpr Rule kRules[] = {
    {{"tests", "fixtures", "r6", "holdout"}, 4, "evidence.refused.sealed", "the sealed holdout fixtures"},
    {{"tests", "fixtures", "r6", "main"}, 4, "evidence.refused.registered_set", "the registered R6-004 fixture set"},
};

bool containsSequence(const std::vector<std::string>& c, const Rule& r) {
    if (c.size() < r.n) return false;
    for (std::size_t i = 0; i + r.n <= c.size(); ++i) {
        bool all = true;
        for (std::size_t k = 0; k < r.n && all; ++k) all = c[i + k] == r.parts[k];
        if (all) return true;
    }
    return false;
}

bool isPrefix(const std::vector<std::string>& prefix, const std::vector<std::string>& full) {
    if (prefix.size() > full.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); ++i)
        if (prefix[i] != full[i]) return false;
    return true;
}

}  // namespace

bool hasSealedName(const std::string& path) { return lower(path).find("holdout") != std::string::npos; }

bool refusedComponent(const std::string& name) {
    const std::string n = lower(name);
    return n == "r6-holdout" || n == "midigenesis-holdout-backup";
}

std::optional<Refusal> refusedPath(const fs::path& p, const fs::path& root, const std::string& position) {
    const auto c = components(absoluteNormal(p));
    for (const auto& part : c) {
        if (part == "r6-holdout")
            return Refusal{"evidence.refused.holdout",
                           position + " is under out/r6-holdout (the sealed holdout is never read before MG-769)"};
        if (part == "midigenesis-holdout-backup")
            return Refusal{"evidence.refused.backup", position + " is under the holdout backup (never read)"};
    }
    for (const auto& r : kRules)
        if (containsSequence(c, r))
            return Refusal{r.code, position + " is in " + r.what + " (development, synthetic or planted inputs only)"};
    // A folder that holds a refused location of the root: a walk of it would reach the location.
    const fs::path rootAbs = absoluteNormal(root);
    const std::vector<fs::path> inside = {rootAbs / "out" / "r6-holdout", rootAbs / "tests" / "fixtures" / "r6" / "holdout",
                                          rootAbs / "tests" / "fixtures" / "r6" / "main"};
    for (const auto& loc : inside)
        if (isPrefix(c, components(loc)))
            return Refusal{"evidence.refused.contains_registered",
                           position + " contains a refused location (holdout or registered fixtures); name a folder below it"};
    return std::nullopt;
}

std::vector<std::int64_t> registeredSeeds(const fs::path& root, std::string* source) {
    std::vector<std::int64_t> seeds;
    const fs::path m = root / "tests" / "fixtures" / "r6" / "manifest.json";
    std::error_code ec;
    if (!fs::is_regular_file(m, ec)) {
        if (source) *source = "missing";
        return seeds;
    }
    const auto bytes = readBytes(m);
    std::string why;
    const auto v = bytes ? parseJson(*bytes, &why) : std::nullopt;
    if (!v || !v->isObject() || !v->contains("run_seeds") || !(*v)["run_seeds"].isArray()) {
        if (source) *source = "unreadable";
        return seeds;
    }
    for (const auto& s : (*v)["run_seeds"].asArray())
        if (s.isInt()) seeds.push_back(s.asInt());
    if (source) *source = "manifest";
    return seeds;
}

}  // namespace mgevidence
