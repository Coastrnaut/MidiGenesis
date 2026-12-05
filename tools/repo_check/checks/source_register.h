#pragma once
// Research source register reader shared by repository checks: port of scripts/source_register.py load_register.
// Moved unchanged from provider_privacy.cpp (MG-848) by MG-851 (R6-275) so the evaluation protocol check reads the
// register the same way. Header-only; portable standard C++20; no process start, no network. No subcommand here.
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "checks/gov_text.h"

namespace mg::repo_check::gov {

// scripts/source_register.py load_register(<root>/docs/lab/engineering/research): the register/ directory (header.json
// plus one file per entry) or a legacy sources.json. Returns the "sources" list; throws std::runtime_error.
inline std::vector<py::Value> loadSources(const fs::path& researchDir) {
    std::error_code ec;
    fs::path p = researchDir;
    const auto parseFile = [](const fs::path& f) {
        const auto text = py::readText(f);
        if (!text) throw std::runtime_error("[Errno 2] No such file or directory: '" + utf8(f.filename()) + "'");
        std::string err;
        auto v = py::loads(*text, &err);
        if (!v) throw std::runtime_error(err);
        return *v;
    };
    const auto readDir = [&](const fs::path& reg) {
        std::vector<std::pair<std::pair<long long, std::string>, py::Value>> srcs;
        for (fs::recursive_directory_iterator it(reg, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            if (!it->is_regular_file(e2) || gov::suffix(it->path()) != ".json") continue;
            const py::Value v = parseFile(it->path());  // every file must parse, as in from_files/read_dir
            const std::string r = relPosix(reg, it->path());
            if (r.rfind("sources/", 0) == 0) {
                long long num = 0;
                bool digit = false;
                for (char c : r) {
                    if (c >= '0' && c <= '9') {
                        num = num * 10 + (c - '0');
                        digit = true;
                    } else if (digit) {
                        break;
                    }
                }
                srcs.push_back({{num, r}, v});
            }
        }
        if (!fs::is_regular_file(reg / "header.json", ec)) throw std::runtime_error("'header.json'");
        std::sort(srcs.begin(), srcs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<py::Value> out;
        for (auto& s : srcs) out.push_back(std::move(s.second));
        return out;
    };
    if (fs::is_directory(p, ec) && fs::is_directory(p / "register", ec)) p = p / "register";
    if (fs::is_directory(p, ec) && fs::exists(p / "header.json", ec)) return readDir(p);
    if (fs::is_directory(p, ec)) p = p / "sources.json";
    if (p.filename() == "sources.json" && !fs::exists(p, ec) && fs::is_directory(p.parent_path() / "register", ec))
        return readDir(p.parent_path() / "register");
    const py::Value doc = parseFile(p);
    const py::Value* s = doc.isObj() ? doc.find("sources") : nullptr;
    return s && s->isArr() ? s->items() : std::vector<py::Value>{};
}

}  // namespace mg::repo_check::gov
