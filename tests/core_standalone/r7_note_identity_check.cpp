// MG-985 core.r7_note_identity (Round 7 L1): cross-platform note identity. For each dev fixture song in
// tests/fixtures/mgl/genres, each seed and each engine arm, the song is compiled and the metric seam's scored-notes
// hashes (notes = the exact start:duration:pitch:velocity lists, identity = the pitch sequences, per track in stable
// onset order) are compared with pins taken from the Windows x64 MSVC Release build before any part 2 source edit.
// reproduction-rules.md allows no tolerance for notes, so every platform must give exactly these hashes. A mismatch
// names the cell; its cause is fixed in its own scoped feature (MG-994..MG-999), never by changing a Windows pin.
// A planted one-note change runs first and must be caught. The Linux side is first run by the Linux CI job (MG-993).
// MG-2769: an optional receipt file gets the platform, the compiler, the source commit and every computed hash, also when
// a hash differs from its pin; tests/core_standalone/note_identity_receipts.cmake compares the receipts of two platforms.
// Usage: r7_note_identity_check <fixture dir> [<receipt file>]
// Exit 0 OK, 1 a failed check, 2 usage error, unreadable fixture or unwritable receipt.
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
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/core/build_provenance.h"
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
        {"lofi_hiphop/s1/boundary-aware~identity", "ef7d9246b7774d172372284fda8e863fb9ead9e8aa42422f034d323c30762201"},
        {"lofi_hiphop/s1/boundary-aware~notes", "2aa5dd4c37ea030b8a2cb9a8d9c1b270de4f55f94875ab3addebda2192df52c0"},
        {"lofi_hiphop/s1/default~identity", "ae4100704c4af55dc19c378a2c15a6c167e50d46bbdb9e433ae9fe1dd08d204c"},
        {"lofi_hiphop/s1/default~notes", "21fe8d2d018f88c877c0453f22b36a63c219c02e1068e0c31b64105b113063b1"},
        {"lofi_hiphop/s20261203/boundary-aware~identity", "aa9eef65f62619b73ddc1894685365bc81639e4299f9faf91cb3400ed1c99ddc"},
        {"lofi_hiphop/s20261203/boundary-aware~notes", "7741c4154048df9c828f9c115cbb7014db002fd314ca77d45e49e48c26b15ac0"},
        {"lofi_hiphop/s20261203/default~identity", "8a79976b0230014d6a21c418492cb85b7f23e76358c5441952c98c4825d5bc65"},
        {"lofi_hiphop/s20261203/default~notes", "aa65fa789e0181effd269e16162dd7c0eb65034175b715ac2010c4cc70aaa690"},
        {"pop/s1/boundary-aware~identity", "ceb59a10e0aba9529cdcdcc041c066cc9faa4edab3952b83fc8c8ee5ebbd1ae8"},
        {"pop/s1/boundary-aware~notes", "4b73fc74d04170cb1fc28adca4d244ebc4de5e462d6865b011489bdb39a16513"},
        {"pop/s1/default~identity", "9d68eb1fdd0dd2d24fd948ea9ea5417474ce9765c178529e1c73451eaf59f583"},
        {"pop/s1/default~notes", "cb74721d7d53e70b14d482c9cdad421cd7d1180951e023533fe700b00272c7c1"},
        {"pop/s20261203/boundary-aware~identity", "851ecd306739ae75681dcdc85a66367650203cff027dde2a209ba4cd81e0ca53"},
        {"pop/s20261203/boundary-aware~notes", "8936e15b38b6365d67d7f6f6c4d5e4bbdc9d4cad4b53c5196c6a8bbb6b4a4958"},
        {"pop/s20261203/default~identity", "b1159915c252029d3a6073e7300e3b2c21cbfafa01020909b14980ff7badc7cb"},
        {"pop/s20261203/default~notes", "631ed0b3fb0d0c47a21637f3a7f5fa024792d7c65afc425a25ad80eaf67a0898"},
        {"rnb/s1/boundary-aware~identity", "863f0c9b79026cbcf4f063b902280407ea2b0106364dcc5a204b96b1ae0803f4"},
        {"rnb/s1/boundary-aware~notes", "fd4ae274f646b20148b6dde152775b694f3adfec2babc6be818faeebb95032bf"},
        {"rnb/s1/default~identity", "0541a9ac0ee4756d7ba3fe5eb1f230afe2193da10e0dd411d51998d00e2c536a"},
        {"rnb/s1/default~notes", "a9129bbb338208a9b34079878391f829c727f1f87cc4a6bff83b296f752dc7e4"},
        {"rnb/s20261203/boundary-aware~identity", "fce56dec948e4f27a7e3c57477207c856e5a504278dfcec017759b90bf5274a3"},
        {"rnb/s20261203/boundary-aware~notes", "879954c1bd1a58cec9d41c388c5a2dfe2ca2f69745e1ca0fa8c1f9ecb998adb6"},
        {"rnb/s20261203/default~identity", "81d6657fcc1a5e7396d9f22a8c7f1ba9f2da438bf1e40543e9e3f1ad888d9aa8"},
        {"rnb/s20261203/default~notes", "9ec352383f177769479327e26959bab1e644232ce2bdfbdf4f386bd41a5fdcf4"},
        {"rock/s1/boundary-aware~identity", "50ce6c9355668d201c3e3f1ed9ebb012f0b031d952093f7fc3f1539774b60921"},
        {"rock/s1/boundary-aware~notes", "534e21d0f377cbf2870cd374184f3b65c094a1c0a3d6036cb271d5855f099360"},
        {"rock/s1/default~identity", "50ce6c9355668d201c3e3f1ed9ebb012f0b031d952093f7fc3f1539774b60921"},
        {"rock/s1/default~notes", "534e21d0f377cbf2870cd374184f3b65c094a1c0a3d6036cb271d5855f099360"},
        {"rock/s20261203/boundary-aware~identity", "0ef0c886aa7f9b461f6724000d709513dbb052b9d1c8949579e05a1508867c69"},
        {"rock/s20261203/boundary-aware~notes", "2ddd84795f75a207f260bc67148e8ab0004e8ef60760fc1f0820f9baaa217544"},
        {"rock/s20261203/default~identity", "0ef0c886aa7f9b461f6724000d709513dbb052b9d1c8949579e05a1508867c69"},
        {"rock/s20261203/default~notes", "2ddd84795f75a207f260bc67148e8ab0004e8ef60760fc1f0820f9baaa217544"},
        {"trap/s1/boundary-aware~identity", "c4ddb9a742a31afea9f1ec5ed54c5aca82476d2b64f6036a205a113183fe8df3"},
        {"trap/s1/boundary-aware~notes", "b1f38886c6908355974467b986b0f9dc18c96dca1b8b50efebc51233e0968dcb"},
        {"trap/s1/default~identity", "1cfe347bfd3be0eff23191fa45a7d9a4f4972c38fdb39d939ac7de499f0a6440"},
        {"trap/s1/default~notes", "70314943d9e27904a23eafd95f6ed7ff976fa337bbd8d04a3538a1cd0dcc7549"},
        {"trap/s20261203/boundary-aware~identity", "cd07fe1b3922b6f3ab8687dd25b7fe4115bb0933c1a4c76ec15e3cff560ab99e"},
        {"trap/s20261203/boundary-aware~notes", "a9760424258d14d6493e026bb392720f9dd73395b4bd545c816c06a2270370f1"},
        {"trap/s20261203/default~identity", "37f915426010bbaa21ee24b82e95420e36b8177bf74d7cacceb9c2d7e087a43e"},
        {"trap/s20261203/default~notes", "fbce7dc0a3797c5443e11bf139c9e25f6470283ef45a6aaa04f68bc098e639fb"},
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

const char* platformName() {
#if defined(_WIN32) && defined(_M_X64)
    return "windows-x64";
#elif defined(__linux__) && defined(__x86_64__)
    return "linux-x64";
#elif defined(__APPLE__) && defined(__aarch64__)
    return "macos-arm64";
#else
    return "unknown";
#endif
}

// One tab-separated line each: platform, compiler, commit, then cell, kind and hash, sorted. `got` keys are <cell>~<kind>.
bool writeReceipt(const fs::path& file, const std::map<std::string, std::string>& got) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << "platform\t" << platformName() << "\ncompiler\t" << thisBuild().compiler << "\ncommit\t" << thisBuild().sourceCommit << "\n";
    for (const auto& [key, hash] : got) {
        const std::size_t mark = key.rfind('~');
        out << key.substr(0, mark) << "\t" << key.substr(mark + 1) << "\t" << hash << "\n";
    }
    out.close();
    return !out.fail();
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_note_identity_check, int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: r7_note_identity_check <fixture dir> [<receipt file>]\n";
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
    if (argc > 2 && !writeReceipt(fs::path(argv[2]), got)) {
        std::cout << "FAIL cannot write the receipt\n";
        return 2;
    }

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
