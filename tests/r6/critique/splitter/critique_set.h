#pragma once
// MG-723/MG-741 test support: read the frozen MG-701 critique validation set (R6-211) only through its manifest.
// Every listed file's sha256 is recomputed first; a mismatch or a missing file refuses the load and names the file.
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::critique_test {

inline std::optional<std::string> readBytes(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

inline const char* kManifest = "tests/r6/critique/validation_set/manifest.json";

struct CritiqueSet {
    mg::Json manifest;
    std::vector<mg::Json> statements;  // statements.jsonl, file order
    mg::Json facts;                    // facts.json
    mg::Json templates;                // scripts/experiments/critique_templates.json
    std::string setSha256;
};

// `files` maps repo-relative paths to their bytes (the test plants a changed copy). Returns the refusal text on error.
inline std::string loadCritiqueSet(const std::map<std::string, std::string>& files, CritiqueSet& out) {
    const auto m = files.find(kManifest);
    if (m == files.end()) return std::string("missing file ") + kManifest;
    auto parsed = mg::Json::parse(m->second);
    if (!parsed.ok()) return std::string("manifest does not parse: ") + kManifest;
    out.manifest = parsed.value();
    for (const auto& f : out.manifest["files"].asArray()) {
        const std::string path = f["path"].asString();
        const auto it = files.find(path);
        if (it == files.end()) return "missing file " + path;
        if (mg::sha256Hex(it->second) != f["sha256"].asString()) return "sha256 mismatch: " + path;
    }
    out.setSha256 = out.manifest["set_sha256"].asString();
    auto get = [&](const std::string& path, mg::Json& dst) {
        auto r = mg::Json::parse(files.at(path));
        if (!r.ok()) return false;
        dst = r.value();
        return true;
    };
    if (!get("tests/r6/critique/validation_set/facts.json", out.facts)) return "facts.json does not parse";
    if (!get("scripts/experiments/critique_templates.json", out.templates)) return "critique_templates.json does not parse";
    std::istringstream lines(files.at("tests/r6/critique/validation_set/statements.jsonl"));
    std::string line;
    while (std::getline(lines, line)) {
        if (line.empty()) continue;
        auto r = mg::Json::parse(line);
        if (!r.ok()) return "statements.jsonl line does not parse";
        out.statements.push_back(r.value());
    }
    return {};
}

// The manifest and every file it lists, read from the repository root (absent files are simply not in the map).
inline std::map<std::string, std::string> readSetFiles(const std::filesystem::path& root) {
    std::map<std::string, std::string> files;
    if (auto m = readBytes(root / kManifest)) {
        files[kManifest] = *m;
        auto parsed = mg::Json::parse(*m);
        if (parsed.ok())
            for (const auto& f : parsed.value()["files"].asArray()) {
                const std::string path = f["path"].asString();
                if (auto b = readBytes(root / path)) files[path] = *b;
            }
    }
    return files;
}

// Song id -> its facts.json entry.
inline std::map<std::string, mg::Json> songsById(const mg::Json& facts) {
    std::map<std::string, mg::Json> out;
    for (const auto& s : facts["songs"].asArray()) out[s["song"].asString()] = s;
    return out;
}

// The section of a song that contains bars [a, b] (empty when none does).
inline std::string sectionContaining(const mg::Json& song, int a, int b) {
    for (const auto& s : song["sections"].asArray())
        if (s["start_bar"].asInt() <= a && b <= s["end_bar"].asInt()) return s["name"].asString();
    return {};
}

inline std::vector<std::string> sectionNames(const mg::Json& song) {
    std::vector<std::string> out;
    for (const auto& s : song["sections"].asArray()) out.push_back(s["name"].asString());
    return out;
}

}  // namespace mg::critique_test
