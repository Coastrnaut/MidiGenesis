// MG-970 (the platform plan HB): shared steps of the converted clean-room tests (cleanroom_compare.cpp, cleanroom_planted_diff.cpp),
// the C++ counterpart of cleanroom_common.py: bundle pairs built from the MG-791 synthetic run folder (the candidate's copy
// changed by a planted edit) with `mg_evidence bundle write`, and `mg_evidence cleanroom` as a subprocess. Everything
// lives in a temporary folder.
#pragma once

#include "files.h"
#include "hb_evidence.h"
#include "hb_zip.h"

#include <functional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace cleanroom {

namespace fs = std::filesystem;

// `mg_evidence cleanroom <args>`; `--root <repository>` when the call names none (as the old harness gave the new tool).
inline hb::EvidenceRun run(const hb::Bins& bins, std::vector<std::string> args, const fs::path& cwd) {
    args.insert(args.begin(), "cleanroom");
    bool hasRoot = false;
    for (const auto& a : args) hasRoot = hasRoot || a == "--root";
    return hb::runEvidence(bins, args, hasRoot ? fs::path() : bins.source, cwd);
}

inline void replace(const fs::path& path, const std::string& from, const std::string& to) {
    std::string data = hb::readText(path);
    const auto at = data.find(from);
    if (at == std::string::npos) throw std::runtime_error(path.filename().string() + ": '" + from + "' not found");
    data.replace(at, from.size(), to);
    mgh::writeBytes(path, data);
}

inline fs::path bundle(const hb::Bins& bins, const fs::path& folder) {
    const auto r = hb::runEvidence(bins, {"bundle", "write", folder.string()}, {}, folder.parent_path(), 300);
    if (r.code() != 0) throw std::runtime_error("bundle " + folder.string() + ": " + r.brief());
    return folder / "bundle.zip";
}

// Two bundles of the fixture run folder (same folder name, different parents); plant(run dir) edits the candidate's
// copy first. Returns (reference zip, candidate zip).
inline std::pair<fs::path, fs::path> pair(const hb::Bins& bins, const fs::path& tmp, const std::string& label,
                                          const std::function<void(const fs::path&)>& plant = {}) {
    std::vector<fs::path> out;
    for (const char* side : {"ref", "cand"}) {
        const fs::path d = tmp / label / side / "fixture-run";
        std::error_code ec;
        fs::create_directories(d.parent_path(), ec);
        fs::copy(bins.source / "tests/r6/pipeline/bundle/fixture-run", d, fs::copy_options::recursive, ec);
        if (std::string(side) == "cand" && plant) plant(d);
        out.push_back(bundle(bins, d));
    }
    return {out[0], out[1]};
}

// A copy of bundle `src` at `dst`, entry `drop` left out and the first "run" of entry `change` written "rUn"
// (test_cleanroom_planted_diff.rewrite; MG-1083c5 moved it here from cleanroom_planted_diff.cpp unchanged).
inline void rewrite(const fs::path& src, const fs::path& dst, const std::string& change, const std::string& drop) {
    const auto a = hb::zip::read(src);
    std::vector<hb::zip::Entry> out;
    for (auto e : a.entries) {
        if (e.name == drop) continue;
        if (!change.empty() && e.name == change) {
            const auto at = e.data.find("run");
            if (at != std::string::npos) e.data.replace(at, 3, "rUn");
        }
        out.push_back(e);
    }
    mgh::writeBytes(dst, hb::zip::write(out));
}

}  // namespace cleanroom
