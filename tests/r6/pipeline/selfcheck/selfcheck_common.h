// MG-970 (the platform plan HB): shared steps of the converted self-check tests (selfcheck_preflight.cpp, selfcheck_postflight.cpp,
// selfcheck_planted.cpp), the C++ counterpart of selfcheck_common.py: a planted root with E81 and E82 (E82 after E81),
// the slot binaries under bin/release and their planted evidence-build record; a clean run; `mg_evidence selfcheck` as a
// subprocess; the planted outbound probe child, which stays a Python fixture run as a subprocess (T4): it listens on
// 0.0.0.0 and connects to the host's own non-loopback address, so it never leaves the host.
#pragma once

#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace selfcheck {

namespace fs = std::filesystem;

inline const char* const kChild =
    "import socket, time\n"
    "srv = socket.socket(); srv.bind((\"0.0.0.0\", 0)); srv.listen(1)\n"
    "probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)\n"
    "try:\n"
    "    probe.connect((\"192.0.2.1\", 9))  # UDP connect sends nothing; it only picks the outbound interface\n"
    "    host = probe.getsockname()[0]\n"
    "except OSError:\n"
    "    host = \"127.0.0.1\"\n"
    "probe.close()\n"
    "if not host.startswith(\"127.\"):\n"
    "    c = socket.create_connection((host, srv.getsockname()[1]), timeout=5)\n"
    "    peer, _ = srv.accept()\n"
    "time.sleep(1.5)\n";

inline const std::vector<std::string> kPre = {"entry_hashes", "fixture_manifest", "evidence_build", "outbound_probe"};
inline const std::vector<std::string> kPost = {"results_complete", "attempt_logs", "deviations_listed",
                                               "outputs_declared"};

inline std::unique_ptr<hb::PipelineRoot> planted(const hb::Bins& bins) {
    hb::PlantOptions o;
    o.evidenceBuild = true;
    return std::make_unique<hb::PipelineRoot>(bins, std::vector<std::string>{"E81", "E82"},
                                              hb::Deps{{"E82", {"E81"}}}, o);
}

inline std::pair<fs::path, hb::EvidenceRun> cleanRun(const hb::PipelineRoot& p, const std::string& parent = "clean") {
    const fs::path out = p.tmp() / parent / "run";
    return {out, p.run({"run-all", "--bin-root", p.binRoot().string(), "--out", out.string()})};
}

// The probe command JSON list running the outbound child with the test's Python.
inline std::string outboundCmd(const hb::PipelineRoot& p) {
    const fs::path child = p.tmp() / "outbound_child.py";
    mgh::writeBytes(child, kChild);
    return mgh::canonical(hb::jarray({p.bins().python.string(), "-I", child.string()}));
}

inline hb::EvidenceRun run(const hb::PipelineRoot& p, const fs::path& folder, const std::string& phase,
                           std::vector<std::string> extra = {}, const fs::path& binsRoot = {}) {
    std::vector<std::string> args{"selfcheck", folder.string(), "--phase", phase};
    if (phase != "post") {
        args.push_back("--bin-root");
        args.push_back((binsRoot.empty() ? p.binRoot() : binsRoot).string());
    }
    args.insert(args.end(), extra.begin(), extra.end());
    return p.run(args);
}

inline std::vector<std::string> checkNames(const mgh::JsonValue& doc, bool onlyFailed) {
    std::vector<std::string> v;
    if (const auto* cs = doc.find("checks"))
        for (const auto& c : cs->items)
            if (!onlyFailed || hb::text(c.find("status")) == "fail") v.push_back(hb::text(c.find("check")));
    if (onlyFailed) std::sort(v.begin(), v.end());
    return v;
}

inline std::vector<std::string> failed(const mgh::JsonValue& doc) { return checkNames(doc, true); }

inline std::string list(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return "[" + s + "]";
}

// "check: detail; ..." of the failed checks, for FAIL messages.
inline std::string failedDetails(const mgh::JsonValue& doc) {
    std::string s;
    if (const auto* cs = doc.find("checks"))
        for (const auto& c : cs->items)
            if (hb::text(c.find("status")) == "fail") s += hb::text(c.find("check")) + ": " + hb::text(c.find("detail")) + "; ";
    return s;
}

}  // namespace selfcheck
