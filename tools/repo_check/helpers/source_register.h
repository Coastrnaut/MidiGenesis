#pragma once
// Research source register reader (MG-850, R6-274): the C++ port of load_register() of the former scripts/source_register (removed by MG-869).
// Header-only so the porting batch adds no entry to the shared helper list. Portable standard C++20.
//
// Layout below tools/repo_check/data/research/register/ (one file per entry):
//   header.json, excluded.json, sources/S001.json, feature-map/MG-137.json
// loadRegister() returns the legacy single-file shape {<header keys>, sources: [...], feature_map: {...},
// excluded: [...]} with sources and feature_map ordered by the first number in the relative path (then the path),
// exactly as from_files() does. The path may be the research folder, the register folder or a legacy sources.json
// file, with the precedence of load_register():
//   1. a folder holding register/ -> that register folder
//   2. a folder holding header.json -> read the one-file-per-entry layout
//   3. a folder -> <folder>/sources.json
//   4. a missing sources.json beside a register/ folder -> that register folder
//   5. otherwise the legacy file is parsed
// On failure nullopt is returned and *error holds a Python-style message (OSError or json error text).
#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "helpers/py_json.h"

namespace mg::repo_check::sreg {

namespace fs = std::filesystem;

inline std::string nativeStr(const fs::path& p) {
    fs::path q = p;
    q.make_preferred();
    const auto u8 = q.u8string();
    return std::string(u8.begin(), u8.end());
}

// repr() of a Windows path string as Python prints it inside OSError messages.
inline std::string pathRepr(const fs::path& p) { return py::reprString(nativeStr(p)); }

// (first run of ASCII digits as a number, the path) like source_register._num.
inline std::pair<long long, std::string> numKey(const std::string& rel) {
    long long n = 0;
    bool found = false;
    for (std::size_t i = 0; i < rel.size(); ++i) {
        if (rel[i] >= '0' && rel[i] <= '9') {
            found = true;
            std::size_t j = i;
            while (j < rel.size() && rel[j] >= '0' && rel[j] <= '9') {
                n = n * 10 + (rel[j] - '0');
                ++j;
            }
            break;
        }
    }
    return {found ? n : 0, rel};
}

// Every *.json file below root (recursive), keyed by its posix relative path.
inline std::vector<std::pair<std::string, fs::path>> jsonFiles(const fs::path& root) {
    std::vector<std::pair<std::string, fs::path>> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto u8 = it->path().filename().u8string();
        const std::string name(u8.begin(), u8.end());
        if (name.size() < 5 || name.substr(name.size() - 5) != ".json") continue;
        const auto rel8 = it->path().lexically_relative(root).generic_u8string();
        out.emplace_back(std::string(rel8.begin(), rel8.end()), it->path());
    }
    return out;
}

inline std::optional<py::Value> parseFile(const fs::path& p, std::string* error) {
    const auto text = py::readText(p);
    if (!text) {
        if (error) *error = "[Errno 2] No such file or directory: " + pathRepr(p);
        return std::nullopt;
    }
    std::string err;
    auto v = py::loads(*text, &err);
    if (!v && error) *error = err;
    return v;
}

// from_files(read_dir(dir))
inline std::optional<py::Value> fromDir(const fs::path& dir, std::string* error) {
    const auto files = jsonFiles(dir);
    const fs::path* header = nullptr;
    const fs::path* excluded = nullptr;
    std::vector<std::pair<std::pair<long long, std::string>, fs::path>> srcs, fmap;
    for (const auto& [rel, p] : files) {
        if (rel == "header.json") header = &p;
        else if (rel == "excluded.json") excluded = &p;
        if (rel.rfind("sources/", 0) == 0) srcs.push_back({numKey(rel), p});
        if (rel.rfind("feature-map/", 0) == 0) fmap.push_back({numKey(rel), p});
    }
    if (!header) {
        if (error) *error = "'header.json'";
        return std::nullopt;
    }
    auto head = parseFile(*header, error);
    if (!head) return std::nullopt;
    std::sort(srcs.begin(), srcs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::sort(fmap.begin(), fmap.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    py::Value sources = py::Value::array();
    for (const auto& [key, p] : srcs) {
        auto v = parseFile(p, error);
        if (!v) return std::nullopt;
        sources.push(std::move(*v));
    }
    py::Value featureMap = py::Value::object();
    for (const auto& [key, p] : fmap) {
        auto v = parseFile(p, error);
        if (!v) return std::nullopt;
        const std::string& rel = key.second;
        featureMap.set(rel.substr(12, rel.size() - 12 - 5), std::move(*v));
    }
    py::Value exc = py::Value::array();
    if (excluded) {
        auto v = parseFile(*excluded, error);
        if (!v) return std::nullopt;
        exc = std::move(*v);
    }
    // {**head, "sources": ..., "feature_map": ..., "excluded": ...}
    py::Value out = py::Value::object();
    if (head->isObj())
        for (std::size_t i = 0; i < head->keys().size(); ++i) out.set(head->keys()[i], head->values()[i]);
    out.set("sources", std::move(sources));
    out.set("feature_map", std::move(featureMap));
    out.set("excluded", std::move(exc));
    return out;
}

inline std::optional<py::Value> loadRegister(fs::path p, std::string* error) {
    std::error_code ec;
    if (fs::is_directory(p, ec) && fs::is_directory(p / "register", ec)) p = p / "register";
    if (fs::is_directory(p, ec) && fs::exists(p / "header.json", ec)) return fromDir(p, error);
    if (fs::is_directory(p, ec)) p = p / "sources.json";
    if (p.filename() == "sources.json" && !fs::exists(p, ec) && fs::is_directory(p.parent_path() / "register", ec))
        return fromDir(p.parent_path() / "register", error);
    return parseFile(p, error);
}

// load_register(path)["sources"] for the checks that only read the entries (provider-privacy, evaluation-protocol;
// MG-854 merged MG-851's gov::loadSources reader into this one). Throws std::runtime_error with the Python-style text.
inline std::vector<py::Value> loadSources(const fs::path& p) {
    std::string err;
    const auto reg = loadRegister(p, &err);
    if (!reg) throw std::runtime_error(err);
    const py::Value* s = reg->isObj() ? reg->find("sources") : nullptr;
    return s && s->isArr() ? s->items() : std::vector<py::Value>{};
}

// json.dumps(register, ensure_ascii=False, indent=2): the legacy single-file form planted trees use.
inline std::string legacyText(const py::Value& reg) { return py::dumps(reg, 2, false); }

}  // namespace mg::repo_check::sreg
