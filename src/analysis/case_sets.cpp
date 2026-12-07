// MG-929: see include/midigenesis/analysis/case_sets.h.
#include "midigenesis/analysis/case_sets.h"

#include <cstdio>
#include <map>
#include <set>

#include "midigenesis/analysis/paraphrase_audit.h"
#include "midigenesis/analysis/py_random.h"

namespace mg::analysis::casesets {

namespace {

constexpr std::int64_t kSeed = 20261203;

std::string pad(int n, int width) {
    char b[32];
    std::snprintf(b, sizeof b, "%0*d", width, n);
    return b;
}

Json strings(std::initializer_list<const char*> xs) {
    Json a = Json::array();
    for (const char* x : xs) a.push(Json(x));
    return a;
}

}  // namespace

Json e06Cases() {
    struct Size {
        const char* cond;
        const char* locks;
        int per;
        std::vector<const char*> kinds;
        const char* expected;
    };
    const std::vector<Size> sizes = {
        {"adjacent", "on", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"},
        {"adjacent", "off", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"},
        {"disjoint", "on", 150, {"far_velocity"}, "commit"},
        {"overlapping", "on", 30, {"locked_velocity"}, "refuse"},
        {"rt_c07_2", "off", 15, {"old_chord_pitch"}, "commit"}};
    std::vector<std::string> songIds;
    for (int n = 1; n <= 24; ++n) songIds.push_back("main-" + pad(n, 2));
    pyrandom::PyRandom rng(std::to_string(kSeed) + "|E06");
    Json cases = Json::array();
    int n = 0;
    for (const auto& s : sizes) {
        for (const char* principal : {"cli", "mcp"}) {
            std::vector<std::string> songs;
            for (int i = 0; i < s.per; ++i) songs.push_back(songIds[static_cast<std::size_t>(i) % songIds.size()]);
            rng.shuffle(songs);
            for (std::size_t i = 0; i < songs.size(); ++i) {
                ++n;
                Json c = Json::object();
                c["case"] = "E06-" + pad(n, 4);
                c["song"] = songs[i];
                c["principal"] = principal;
                c["condition"] = s.cond;
                c["locks"] = s.locks;
                c["kind"] = s.kinds[i % s.kinds.size()];
                c["rank"] = static_cast<std::int64_t>(rng.randrange(std::uint64_t{1} << 31));
                c["expected"] = s.expected;
                cases.push(c);
            }
        }
    }
    Json sz = Json::array();
    for (const auto& s : sizes) {
        Json r = Json::object();
        r["condition"] = s.cond;
        r["locks"] = s.locks;
        r["per_principal"] = s.per;
        sz.push(r);
    }
    Json out = Json::object();
    out["schema"] = "midigenesis.r6.e06_cases.v1";
    out["seed"] = kSeed;
    out["sizes"] = sz;
    out["cases"] = cases;
    return out;
}

Json e60Cases() {
    const std::vector<const char*> classes = {"control", "stale_disjoint", "stale_conflict"};
    constexpr int kPerClass = 5;
    Json cases = Json::array();
    for (int n : {1, 4, 7, 10, 13, 16, 19, 22}) {
        const std::string song = "main-" + pad(n, 2);
        std::vector<std::string> order;
        for (const char* c : classes)
            for (int k = 0; k < kPerClass; ++k) order.push_back(c);
        pyrandom::PyRandom(std::to_string(kSeed) + "|" + song).shuffle(order);
        for (std::size_t i = 0; i < order.size(); ++i) {
            Json c = Json::object();
            c["case"] = song + "#" + pad(static_cast<int>(i) + 1, 2);
            c["workspace"] = song;
            c["class"] = order[i];
            c["note_rank"] = static_cast<std::int64_t>(3 * i);
            cases.push(c);
        }
    }
    Json out = Json::object();
    out["schema"] = "midigenesis.r6.e60_cases.v1";
    out["seed"] = kSeed;
    out["classes"] = strings({"control", "stale_disjoint", "stale_conflict"});
    out["cases"] = cases;
    return out;
}

Comparison compare(const Json& frozen, const Json& regenerated) {
    Comparison r;
    std::set<std::string> fields;
    if (frozen.isObject())
        for (const auto& [k, v] : frozen.asObject()) fields.insert(k);
    if (regenerated.isObject())
        for (const auto& [k, v] : regenerated.asObject()) fields.insert(k);
    for (const auto& f : fields) {
        if (f == "cases") continue;
        const bool a = frozen.isObject() && frozen.contains(f), b = regenerated.isObject() && regenerated.contains(f);
        if (a != b || (a && !paraphrase::jsonEqual(frozen[f], regenerated[f]))) r.differing.push_back("field " + f);
    }
    auto byId = [](const Json& set, std::vector<std::string>& order) {
        std::map<std::string, Json> m;
        if (set.isObject() && set.contains("cases") && set["cases"].isArray())
            for (const auto& c : set["cases"].asArray()) {
                std::string id = "?";
                if (c.isObject() && c.contains("case")) id = c["case"].isString() ? c["case"].asString() : c["case"].dump();
                if (!m.count(id)) order.push_back(id);
                m.emplace(id, c);
            }
        return m;
    };
    std::vector<std::string> fo, ro;
    const auto f = byId(frozen, fo), g = byId(regenerated, ro);
    r.compared = ro.size();
    for (const auto& id : ro) {
        auto it = f.find(id);
        if (it == f.end()) r.differing.push_back("extra " + id);
        else if (!paraphrase::jsonEqual(it->second, g.at(id))) r.differing.push_back("changed " + id);
    }
    for (const auto& id : fo)
        if (!g.count(id)) r.differing.push_back("missing " + id);
    // Python compares whole values: the same cases in another order also differ.
    if (r.differing.empty() && fo != ro) r.differing.push_back("field cases (order)");
    r.matches = r.differing.empty();
    return r;
}

}  // namespace mg::analysis::casesets
