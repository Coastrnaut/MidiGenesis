// MG-1035 (R8F25-AC02/AC03): native writer of the E07 recorded entry inputs. It writes the 26 files of the E07
// recorded folder (25 recorded files and manifest.json) from e07_fixture_data.inc, byte for byte, into a fresh folder
// that the unchanged E07 test reads with `--recorded <folder>`. The bytes are those of tests/r6/e07/recorded.tar.gz
// (repack commit 906c105f8); research.r8_e07_native compares every written file with the tracked manifest's sha256.
//
//   mg_core_tests r8_e07_fixture <out-dir> [--mutant lost-note] [--fault-after N]
//
// --mutant lost-note: the reply of the lost-reported case (call-0004, blob 35caa15358867af0.json) reports its lost LEAD
//   note as unreported; the blob's new sha256 replaces the old one in the case file and the manifest, and the case
//   file's new sha256 replaces its old one in the manifest, so every hash check passes and only the hand-written
//   behaviour checks can catch it.
// --fault-after N: planted write fault after N files (exit 1, the folder removed).
// Output: `r8_e07_fixture: OK <n> files <variant>`; failures `r8_e07_fixture: FAILED <reason>` (exit 1); usage exit 2.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "files.h"

namespace fs = std::filesystem;

namespace {

struct Row {
    const char* path;
    std::size_t size;
    const char* bytes;
};

const Row kRows[] = {
#include "e07_fixture_data.inc"
};

constexpr const char* kLostBlob = "blobs/35caa15358867af0.json";
constexpr const char* kLostCase = "cases/lost-reported.json";

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
    return s;
}

int usage() {
    std::cout << "r8_e07_fixture: usage r8_e07_fixture <out-dir> [--mutant lost-note] [--fault-after N]\n";
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(r8_e07_fixture, int argc, char** argv) {
    if (argc < 2) return usage();
    const fs::path out = argv[1];
    std::string mutant;
    long faultAfter = -1;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--mutant" && i + 1 < argc) mutant = argv[++i];
        else if (a == "--fault-after" && i + 1 < argc) faultAfter = std::strtol(argv[++i], nullptr, 10);
        else return usage();
    }
    if (!mutant.empty() && mutant != "lost-note") return usage();

    std::vector<std::pair<std::string, std::string>> files;
    for (const Row& r : kRows) files.emplace_back(r.path, std::string(r.bytes, r.size));

    if (mutant == "lost-note") {
        const std::string item = "{\n    \"count\": 1,\n    \"kind\": \"notes\",\n    \"track\": \"LEAD\"\n   }";
        auto find = [&](const std::string& p) -> std::string& {
            for (auto& f : files)
                if (f.first == p) return f.second;
            throw std::runtime_error("no file " + p);
        };
        std::string& blob = find(kLostBlob);
        const std::string oldBlobSha = mgh::sha256Hex(blob);
        const std::string reported = "\"reported\": [\n   " + item + "\n  ],";
        const std::string unreported = "\"unreported\": [],";
        if (blob.find(reported) == std::string::npos || blob.find(unreported) == std::string::npos) {
            std::cout << "r8_e07_fixture: FAILED lost-note mutant: reply text not found\n";
            return 1;
        }
        blob = replaceAll(blob, reported, "\"reported\": [],");
        blob = replaceAll(blob, unreported, "\"unreported\": [\n   " + item + "\n  ],");
        const std::string newBlobSha = mgh::sha256Hex(blob);
        std::string& manifest = find("manifest.json");
        manifest = replaceAll(manifest, oldBlobSha, newBlobSha);
        // every case file that names the blob (lost-reported and recorded-corpus) gets the new hash, and the manifest
        // the case file's new hash
        int cases = 0;
        for (auto& [rel, bytes] : files) {
            if (rel.rfind("cases/", 0) != 0 || bytes.find(oldBlobSha) == std::string::npos) continue;
            const std::string oldCaseSha = mgh::sha256Hex(bytes);
            bytes = replaceAll(bytes, oldBlobSha, newBlobSha);
            manifest = replaceAll(manifest, oldCaseSha, mgh::sha256Hex(bytes));
            ++cases;
        }
        if (cases == 0 || find(kLostCase).find(newBlobSha) == std::string::npos) {
            std::cout << "r8_e07_fixture: FAILED lost-note mutant: case file not updated\n";
            return 1;
        }
    }

    std::error_code ec;
    fs::remove_all(out, ec);
    long written = 0;
    try {
        for (const auto& [rel, bytes] : files) {
            if (faultAfter >= 0 && written == faultAfter) throw std::runtime_error("planted fault after " +
                                                                                   std::to_string(written) + " files");
            mgh::writeBytes(out / rel, bytes);
            ++written;
        }
    } catch (const std::exception& e) {
        fs::remove_all(out, ec);
        std::cout << "r8_e07_fixture: FAILED " << e.what() << " (folder removed)\n";
        return 1;
    }
    std::cout << "r8_e07_fixture: OK " << written << " files " << (mutant.empty() ? "base" : mutant) << "\n";
    return 0;
}
