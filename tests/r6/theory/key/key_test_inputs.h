#pragma once
// MG-736 (R6-177) shared test-side loader of the key-estimate equivalence set (spec FR-011), in fixed order:
//   songs/<name>     24 R6-004 songs, tests/fixtures/r6/main/songs/*.mgl, MGL parse + compile (seed 20261203);
//   dev-mid/<name>   415 MG-725 development passages, tests/r6/theory/fixtures/dev/*.mid, readSmf + smfToComposition
//                    (no chord map);
//   dev-mgl/<name>   360 development passages with an .mgl, compiled with their chord map and roles;
//   baseline/<name>  the 7 compositions of tests/support/metric_reference_fixtures.h.
// Each item has a stable id `<set>/<name>`. Qt-free; used by the three MG-736 checks.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "metric_reference_fixtures.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

namespace mg::keytest {

namespace fs = std::filesystem;

inline constexpr std::uint64_t kCompileSeed = 20261203;

struct Item {
    std::string set;
    std::string name;
    Composition comp;
    std::string id() const { return set + "/" + name; }
};

inline std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline bool compileMgl(const fs::path& p, Composition& out) {
    auto parsed = mgl::parseAny(readText(p));
    if (!parsed.ok()) return false;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return false;
    out = *compiled.composition;
    return true;
}

inline std::vector<fs::path> sortedFiles(const fs::path& dir, const std::string& suffix) {
    std::vector<fs::path> files;
    if (!fs::is_directory(dir)) return files;
    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string n = e.path().filename().string();
        if (n.size() > suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0)
            files.push_back(e.path());
    }
    std::sort(files.begin(), files.end());
    return files;
}

inline std::string stem(const fs::path& p, const std::string& suffix) {
    const std::string n = p.filename().string();
    return n.substr(0, n.size() - suffix.size());
}

// Loads the whole equivalence set. `errors` receives one line per file that does not load; counts are checked by the
// caller against 24/415/360/7.
inline std::vector<Item> loadEquivalenceSet(const fs::path& repoRoot, std::vector<std::string>& errors) {
    std::vector<Item> items;
    for (const auto& p : sortedFiles(repoRoot / "tests/fixtures/r6/main/songs", ".mgl")) {
        Item it{"songs", stem(p, ".mgl"), {}};
        if (!compileMgl(p, it.comp)) errors.push_back("songs/" + it.name + ": does not compile");
        else items.push_back(std::move(it));
    }
    const fs::path dev = repoRoot / "tests/r6/theory/fixtures/dev";
    for (const auto& p : sortedFiles(dev, ".mid")) {
        Item it{"dev-mid", stem(p, ".mid"), {}};
        auto bytes = midi::readFileBytes(p.string());
        if (!bytes.ok()) { errors.push_back("dev-mid/" + it.name + ": unreadable"); continue; }
        auto smf = midi::readSmf(bytes.value());
        if (!smf.ok()) { errors.push_back("dev-mid/" + it.name + ": does not parse"); continue; }
        midi::ImportReport rep;
        auto comp = midi::smfToComposition(smf.value(), rep);
        if (!comp.ok()) { errors.push_back("dev-mid/" + it.name + ": import failed"); continue; }
        it.comp = comp.value();
        items.push_back(std::move(it));
    }
    for (const auto& p : sortedFiles(dev, ".mgl")) {
        Item it{"dev-mgl", stem(p, ".mgl"), {}};
        if (!compileMgl(p, it.comp)) errors.push_back("dev-mgl/" + it.name + ": does not compile");
        else items.push_back(std::move(it));
    }
    for (auto& nc : testfx::metricReferenceFixtures()) items.push_back(Item{"baseline", nc.first, nc.second});
    return items;
}

inline std::size_t countSet(const std::vector<Item>& items, const std::string& set) {
    return static_cast<std::size_t>(
        std::count_if(items.begin(), items.end(), [&](const Item& i) { return i.set == set; }));
}

}  // namespace mg::keytest
