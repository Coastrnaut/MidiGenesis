// MG-922: e06 and e60 make_cases in C++ (see midigenesis/analysis/lock_cases.h).
#include "midigenesis/analysis/lock_cases.h"

#include <cstdio>

#include "midigenesis/analysis/py_random.h"
#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

struct E06Size {
    const char* condition;
    const char* locks;
    int perPrincipal;
    std::vector<const char*> kinds;
    const char* expected;
};

const std::vector<E06Size>& e06Sizes() {
    static const std::vector<E06Size> s = {
        {"adjacent", "on", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"},
        {"adjacent", "off", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"},
        {"disjoint", "on", 150, {"far_velocity"}, "commit"},
        {"overlapping", "on", 30, {"locked_velocity"}, "refuse"},
        {"rt_c07_2", "off", 15, {"old_chord_pitch"}, "commit"}};
    return s;
}

std::string mainId(int n) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "main-%02d", n);
    return buf;
}

}  // namespace

Json e06Cases() {
    std::vector<std::string> songIds;
    for (int n = 1; n <= 24; ++n) songIds.push_back(mainId(n));
    pyrandom::PyRandom rng(std::to_string(kLockCasesSeed) + "|E06");
    Json out = Json::array();
    int n = 0;
    for (const auto& s : e06Sizes()) {
        for (const char* principal : {"cli", "mcp"}) {
            std::vector<std::string> songs;
            for (int i = 0; i < s.perPrincipal; ++i) songs.push_back(songIds[static_cast<std::size_t>(i) % songIds.size()]);
            rng.shuffle(songs);
            for (std::size_t i = 0; i < songs.size(); ++i) {
                ++n;
                char id[16];
                std::snprintf(id, sizeof id, "E06-%04d", n);
                Json c = Json::object();
                c["case"] = std::string(id);
                c["song"] = songs[i];
                c["principal"] = principal;
                c["condition"] = s.condition;
                c["locks"] = s.locks;
                c["kind"] = s.kinds[i % s.kinds.size()];
                c["rank"] = static_cast<std::int64_t>(rng.randrange(2147483648LL));
                c["expected"] = s.expected;
                out.push(c);
            }
        }
    }
    Json sizes = Json::array();
    for (const auto& s : e06Sizes()) {
        Json e = Json::object();
        e["condition"] = s.condition;
        e["locks"] = s.locks;
        e["per_principal"] = s.perPrincipal;
        sizes.push(e);
    }
    Json doc = Json::object();
    doc["schema"] = "midigenesis.r6.e06_cases.v1";
    doc["seed"] = static_cast<std::int64_t>(kLockCasesSeed);
    doc["sizes"] = sizes;
    doc["cases"] = out;
    return doc;
}

Json e60Cases(const std::vector<std::string>& songIdsIn, int perClassIn) {
    std::vector<std::string> songIds = songIdsIn;
    if (songIds.empty())
        for (int n : {1, 4, 7, 10, 13, 16, 19, 22}) songIds.push_back(mainId(n));
    const int perClass = perClassIn > 0 ? perClassIn : 5;
    const std::vector<std::string> classes = {"control", "stale_disjoint", "stale_conflict"};
    Json out = Json::array();
    for (const auto& song : songIds) {
        std::vector<std::string> order;
        for (const auto& c : classes)
            for (int k = 0; k < perClass; ++k) order.push_back(c);
        pyrandom::PyRandom(std::to_string(kLockCasesSeed) + "|" + song).shuffle(order);
        for (std::size_t i = 0; i < order.size(); ++i) {
            char id[8];
            std::snprintf(id, sizeof id, "%02d", static_cast<int>(i + 1));
            Json c = Json::object();
            c["case"] = song + "#" + id;
            c["workspace"] = song;
            c["class"] = order[i];
            c["note_rank"] = static_cast<std::int64_t>(3 * i);
            out.push(c);
        }
    }
    Json cl = Json::array();
    for (const auto& c : classes) cl.push(c);
    Json doc = Json::object();
    doc["schema"] = "midigenesis.r6.e60_cases.v1";
    doc["seed"] = static_cast<std::int64_t>(kLockCasesSeed);
    doc["classes"] = cl;
    doc["cases"] = out;
    return doc;
}

std::string casesSha256(const Json& cases) { return sha256Hex(cases.dump()); }

}  // namespace mg::analysis
