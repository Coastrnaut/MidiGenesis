// MG-971 (Round 7 HB): shared steps of the converted journal harnesses (formerly resume_common.py): an uninterrupted
// reference run listing its kill points, a run paused at one kill point and killed with its whole process tree, a
// resume, and the resume record. Every run folder is called `run` so content roots compare across parents. The subject
// `mg_evidence run-all` runs only as a subprocess (T1, T4).
#pragma once

#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "proc_tree.h"

#include <cctype>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace journal {

namespace fs = std::filesystem;

inline const std::vector<std::string>& kinds() {
    static const std::vector<std::string> k = {"start:", "done:", "atomic:", "bundle:"};
    return k;
}

inline bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

inline std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto nl = text.find('\n', start);
        std::string l = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(l);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

inline std::vector<std::string> runArgs(const hb::PipelineRoot& p, const fs::path& out) {
    return {"run-all", "--dev-bin", p.devBin().string(), "--out", out.string()};
}

inline hb::EvidenceRun resume(const hb::PipelineRoot& p, const fs::path& out, const std::vector<std::string>& extra = {}) {
    std::vector<std::string> a = {"run-all", "--resume", out.string(), "--dev-bin", p.devBin().string()};
    a.insert(a.end(), extra.begin(), extra.end());
    return p.run(a);
}

struct Reference {
    bool ok = false;
    std::string error;
    fs::path folder;
    std::optional<std::string> root;
    std::vector<std::string> labels;
};

// An uninterrupted run in <tmp>/<parent>/run with the kill points listed in <tmp>/<parent>-points.txt.
inline Reference reference(const hb::PipelineRoot& p, const std::string& parent) {
    Reference ref;
    ref.folder = p.tmp() / parent / "run";
    const fs::path marker = p.tmp() / (parent + "-points.txt");
    auto a = runArgs(p, ref.folder);
    a.insert(a.end(), {"--test-pause-file", marker.string(), "--test-pause-at", "0"});
    const auto r = p.run(a);
    if (r.code() != 0 || r.str("outcome") != "complete") {
        ref.error = "reference run failed: " + r.brief();
        return ref;
    }
    for (const auto& l : lines(hb::readText(marker))) {
        if (l.empty() || !std::isdigit(static_cast<unsigned char>(l[0]))) continue;
        const auto sp = l.find(' ');
        ref.labels.push_back(sp == std::string::npos ? std::string() : l.substr(sp + 1));
    }
    ref.root = hb::contentRoot(ref.folder);
    ref.ok = true;
    return ref;
}

struct Killed {
    fs::path folder;
    std::optional<std::string> label;  // nullopt when the run ended before the point
    std::string error;
};

// A run paused at kill point `at` (1-based) in <tmp>/<parent>/run, killed there with its process tree.
inline Killed killed(const hb::PipelineRoot& p, const std::string& parent, std::size_t at) {
    Killed k;
    k.folder = p.tmp() / parent / "run";
    const fs::path marker = p.tmp() / (parent + "-pause.txt");
    auto a = runArgs(p, k.folder);
    a.insert(a.end(), {"--test-pause-file", marker.string(), "--test-pause-at", std::to_string(at)});
    const auto cmd = hb::evidenceCommand(p.bins(), a, p.root());
    const auto res = hb::startPausedAndKill(cmd, p.tmp(), marker, 300.0);
    k.label = res.label;
    k.error = res.error;
    return k;
}

inline mgh::JsonValue resumeDoc(const fs::path& out) {
    try {
        return mgh::parseJson(hb::readText(out / "resume.json"));
    } catch (const std::exception&) {
        return hb::jobject();
    }
}

inline bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}

inline std::string rootText(const std::optional<std::string>& r) { return r ? *r : std::string("(none)"); }

}  // namespace journal
