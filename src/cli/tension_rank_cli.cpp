// midigenesis tension-rank (MG-1439): ranks candidate songs by the distance between their per-bar tonal tension
// (MG-262) and a drawn per-bar curve, and prints midigenesis.tension_rank/1 JSON with the per-bar tension-density
// correlation labelled "not a quality measure". Read-only and offline; nothing contacts a model.
// Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse. Contract:
// specs/1439-mg-1439-auto-refine-loop-musician-present/contracts/tension-rank.md.
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/tension_rank.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "command_usage.h"

using namespace mg;

void writeTensionRankUsage(std::ostream& os) {
    os << "usage: midigenesis tension-rank --curve V1,V2,...,Vn FILE.mid|FILE.mgproj [FILE...]\n"
                 "  One curve value 0..1 per bar (bar 1 first, at most 512); 1 to 32 candidates. Ranks the candidates\n"
                 "  by the mean absolute distance between their per-bar tonal tension and the curve, closest first, and\n"
                 "  prints midigenesis.tension_rank/1 JSON. Offline and read-only.\n";
}

namespace {

int tensionRankUsage(const std::string& why) {
    if (!why.empty()) std::cerr << "error: " << why << "\n";
    writeTensionRankUsage(std::cerr);
    return 2;
}

bool parseCurve(const std::string& text, std::vector<double>& out, std::string& why) {
    std::size_t pos = 0;
    while (true) {
        const std::size_t comma = text.find(',', pos);
        const std::string item = text.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        if (item.empty()) {
            why = "an empty curve value";
            return false;
        }
        std::size_t used = 0;
        double v = 0;
        try {
            v = std::stod(item, &used);
        } catch (const std::exception&) {
            used = 0;
        }
        if (used != item.size() || !std::isfinite(v)) {
            why = "curve value '" + item + "' is not a number";
            return false;
        }
        if (v < 0.0 || v > 1.0) {
            why = "curve value '" + item + "' is outside 0..1";
            return false;
        }
        out.push_back(v);
        if (out.size() > analysis::kMaxTensionCurveBars) {
            why = "the curve has more than 512 values";
            return false;
        }
        if (comma == std::string::npos) return true;
        pos = comma + 1;
    }
}

Result<Composition> loadCandidate(const std::string& path) {
    if (path.size() > 7 && path.substr(path.size() - 7) == ".mgproj") return loadProject(path);
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    auto smf = midi::readSmf(bytes.value());
    if (!smf) return smf.error();
    midi::ImportReport rep;
    return midi::smfToComposition(smf.value(), rep);
}

}  // namespace

int runTensionRankCommand(int argc, char** argv) {
    std::vector<double> curve;
    bool hasCurve = false;
    std::vector<std::string> files;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--curve" && i + 1 < argc && !hasCurve) {
            std::string why;
            if (!parseCurve(argv[++i], curve, why)) return tensionRankUsage(why);
            hasCurve = true;
        } else if (s.rfind("--", 0) == 0) {
            return tensionRankUsage("unknown or repeated option " + s);
        } else {
            files.push_back(s);
        }
    }
    if (!hasCurve) return tensionRankUsage("--curve is required");
    if (files.empty()) return tensionRankUsage("no candidate file");
    if (files.size() > analysis::kMaxTensionCandidates) return tensionRankUsage("more than 32 candidates");
    std::vector<Composition> songs;
    songs.reserve(files.size());
    for (const auto& f : files) {
        auto c = loadCandidate(f);
        if (!c) {
            std::cerr << "error: " << f << ": " << c.error().message << "\n";
            return c.error().code.rfind("io.", 0) == 0 ? 3 : 4;
        }
        songs.push_back(std::move(c.value()));
    }
    std::vector<std::pair<std::string, const Composition*>> candidates;
    for (std::size_t i = 0; i < files.size(); ++i)
        candidates.emplace_back(std::filesystem::path(files[i]).filename().string(), &songs[i]);
    std::cout << analysis::tensionRankJson(analysis::rankByTensionCurve(curve, candidates)).dump(1) << "\n";
    return 0;
}
