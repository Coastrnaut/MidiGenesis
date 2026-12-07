// MG-985 core.r7_note_identity (Round 7 L1): cross-platform note identity. For each dev fixture song in
// tests/fixtures/mgl/genres, each seed and each engine arm, the song is compiled and the metric seam's scored-notes
// hashes (notes = the exact start:duration:pitch:velocity lists, identity = the pitch sequences, per track in stable
// onset order) are compared with pins taken from the Windows x64 MSVC Release build before any part 2 source edit.
// reproduction-rules.md allows no tolerance for notes, so every platform must give exactly these hashes. A mismatch
// names the cell; its cause is fixed in its own scoped feature (MG-994..MG-999), never by changing a Windows pin.
// A planted one-note change runs first and must be caught. The Linux side is first run by the Linux CI job (MG-993).
// Usage: r7_note_identity_check <fixture dir>     Exit 0 OK, 1 a failed check, 2 usage error or unreadable fixture.
#include "mg_test_main.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

const char* const kSongs[] = {"lofi_hiphop", "pop", "rnb", "rock", "trap"};
const std::uint64_t kSeeds[] = {1, 20261203};
const gen::EngineMode kArms[] = {gen::EngineMode::Default, gen::EngineMode::BoundaryAware};

// Pins: Windows x64 MSVC Release of feat/mg-983-985-linux-build at 19b9cccd8 (main 0edb53a0e merged plus the MG-984
// part 1 include fixes, whose 4 output pins pass), before any part 2 source edit.
const std::map<std::string, std::string>& pins() {
    static const std::map<std::string, std::string> p = {
        // PINS-BEGIN
        // PINS-END
    };
    return p;
}

bool readText(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

// Returns the composition, or nullopt after printing why (a song that does not parse or compile is a failure).
std::optional<Composition> compileSong(const std::string& song, const std::string& text, std::uint64_t seed,
                                       gen::EngineMode arm) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) {
        std::cout << "FAIL song " << song << " does not parse\n";
        return std::nullopt;
    }
    mgl::CompileOptions opt;
    opt.seed = seed;
    opt.engineMode = arm;
    auto compiled = mgl::compile(*parsed.document, opt);
    if (!compiled.ok()) {
        std::cout << "FAIL song " << song << " seed " << seed << " arm " << gen::engineModeName(arm)
                  << " does not compile\n";
        return std::nullopt;
    }
    return std::move(*compiled.composition);
}

std::string cellKey(const std::string& song, std::uint64_t seed, gen::EngineMode arm) {
    std::ostringstream k;
    k << song << "/s" << seed << "/" << gen::engineModeName(arm);
    return k.str();
}

// The planted case (FR-009): one note's velocity changed by one must change the notes hash and keep the identity hash.
bool planted(Composition c, const std::string& cell) {
    const analysis::SeamReport before = analysis::seamReport(c);
    Note* target = nullptr;
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            target = &t.notes.front();
            break;
        }
    if (target == nullptr) {
        std::cout << "FAIL planted " << cell << ": no track has notes\n";
        return false;
    }
    target->velocity = target->velocity >= 127 ? target->velocity - 1 : target->velocity + 1;
    const analysis::SeamReport after = analysis::seamReport(c);
    const bool notesDiffer = after.scoredNotesSha256 != before.scoredNotesSha256;
    const bool identitySame = after.scoredIdentitySha256 == before.scoredIdentitySha256;
    if (notesDiffer && identitySame) {
        std::cout << "planted " << cell << ": caught (notes differ, identity matches)\n";
        return true;
    }
    std::cout << "FAIL planted " << cell << ": notes " << (notesDiffer ? "differ" : "UNCHANGED") << ", identity "
              << (identitySame ? "matches" : "CHANGED") << "\n";
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_note_identity_check, int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: r7_note_identity_check <fixture dir>\n";
        return 2;
    }
    const fs::path dir = fs::path(argv[1]) / "mgl" / "genres";
    std::map<std::string, std::string> texts;
    for (const char* song : kSongs) {
        std::string text;
        if (!readText(dir / (std::string(song) + ".mgl"), text)) {
            std::cout << "FAIL cannot read fixture mgl/genres/" << song << ".mgl\n";
            return 2;
        }
        texts[song] = text;
    }

    bool ok = true;
    bool plantedOk = false;
    std::map<std::string, std::string> got;
    for (const char* song : kSongs)
        for (std::uint64_t seed : kSeeds)
            for (gen::EngineMode arm : kArms) {
                const std::string cell = cellKey(song, seed, arm);
                auto c = compileSong(song, texts[song], seed, arm);
                if (!c) {
                    ok = false;
                    continue;
                }
                if (got.empty()) plantedOk = planted(*c, cell);  // the first cell: lofi_hiphop/s1/default
                const analysis::SeamReport r = analysis::seamReport(*c);
                got[cell + "~notes"] = r.scoredNotesSha256;
                got[cell + "~identity"] = r.scoredIdentitySha256;
            }
    ok = ok && plantedOk;

    int matched = 0;
    for (const auto& [key, hash] : got) {
        auto it = pins().find(key);
        if (it == pins().end()) {
            std::cout << "FAIL PIN " << key << " " << hash << " has no pin\n";
            ok = false;
        } else if (it->second != hash) {
            std::cout << "FAIL PIN " << key << " " << hash << " MISMATCH (pin " << it->second << ")\n";
            ok = false;
        } else {
            std::cout << "PIN " << key << " " << hash << " ok\n";
            ++matched;
        }
    }
    if (pins().size() != got.size()) {
        std::cout << "FAIL " << pins().size() << " pins for " << got.size() << " hashes\n";
        ok = false;
    }
    if (ok) {
        std::cout << "r7_note_identity_check: OK (" << got.size() / 2 << " cells, " << matched
                  << " pins, planted change caught)\n";
        return 0;
    }
    std::cout << "r7_note_identity_check: FAILED (" << matched << " of " << got.size() << " pins matched"
              << (plantedOk ? "" : ", planted change not caught") << ")\n";
    return 1;
}
