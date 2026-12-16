// MG-734 (R6-168) core.r6_mgl_roundtrip_shrink: a planted formatter bug (test hook only: REGISTER dropped on reformat)
// is found over the 24 plan item 004 songs as a P2 failure and shrunk to a 1-minimal document with exactly one track, which
// keeps its REGISTER; re-checking the shrunk document still fails P2; every single removal from it makes P2 hold or the
// document not load; the product formatter gives no counterexample on the same songs; the committed sample equals the
// generated one.
//   mg_core_tests r6_mgl_roundtrip_shrink ROOT [--write]
// mg_core only (Qt-free), offline; writes only with --write (the sample counterexample).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/roundtrip_check.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kSample = "tests/r6/mgl/roundtrip/counterexamples/planted-dropped-register.json";
std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
// The planted bug: every track loses its REGISTER before the product formatter prints the document.
mg::mgl::FormatResult droppedRegister(const mg::mgl::Document& d) {
    mg::mgl::Document copy = d;
    for (auto& t : copy.tracks) {
        t.registerLow.reset();
        t.registerHigh.reset();
    }
    return mg::mgl::formatText(copy);
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_roundtrip_shrink, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_roundtrip_shrink ROOT [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const bool write = argc > 2 && std::strcmp(argv[2], "--write") == 0;
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };

    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(root / "tests/fixtures/r6/main/songs"))
        if (e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<RoundtripInput> songs;
    for (const auto& f : files) songs.push_back({"songs", *readFile(f)});

    // The product formatter: no counterexample.
    RoundtripOptions product;
    const RoundtripReport clean = runRoundtripSuite(songs, product);
    if (clean.failures() != 0 || !clean.counterexamples.empty()) fail("the product formatter fails a property on the songs");

    // The planted formatter: P2 fails on the songs with REGISTER; the first one is shrunk.
    RoundtripOptions planted;
    planted.formatter = droppedRegister;
    planted.shrink = false;
    std::optional<RoundtripInput> victim;
    std::size_t p2Failures = 0;
    for (const auto& s : songs) {
        const DocumentResult r = checkDocument(s.text, planted, 2);
        if (r.outcome[1] == "failed") {
            ++p2Failures;
            if (!victim) victim = s;
        }
    }
    if (!victim) {
        fail("the planted dropped-REGISTER formatter is not found by P2");
    } else {
        const auto cx = shrinkCounterexample(victim->text, 2, "songs", planted);
        if (!cx) {
            fail("the failing song does not shrink");
        } else {
            const PlanLoad shrunk = loadPlanSource(cx->text);
            if (!shrunk.document) fail("the shrunk counterexample does not load");
            else {
                const Document& d = *shrunk.document;
                if (d.tracks.size() != 1) fail("the shrunk document has " + std::to_string(d.tracks.size()) + " tracks, expected exactly 1");
                else if (!d.tracks[0].registerLow && !d.tracks[0].registerHigh) fail("the shrunk track has no REGISTER");
                if (checkDocument(cx->text, planted, 2).outcome[1] != "failed") fail("the shrunk document no longer fails P2");
                const mg::Json j = toJson(d);
                std::size_t removals = 0;
                for (const mg::Json& cand : singleRemovals(j)) {
                    ++removals;
                    const DocumentResult r = checkDocument(cand.dump(2) + "\n", planted, 2);
                    if (r.loaded && r.outcome[1] == "failed") fail("not 1-minimal: a single removal still fails P2");
                }
                if (removals == 0) fail("no removal candidates on the shrunk document");
                if (cx->statementsAfter >= cx->statementsBefore) fail("shrinking removed no statement");
            }
            const std::string sample = cx->json().dump(2) + "\n";
            if (write) {
                fs::create_directories((root / kSample).parent_path());
                std::ofstream(root / kSample, std::ios::binary) << sample;
                std::printf("r6_mgl_roundtrip_shrink: wrote %s (%zu bytes)\n", kSample, sample.size());
            }
            const auto committed = readFile(root / kSample);
            if (!committed) fail(std::string("missing ") + kSample + ": regenerate with mg_core_tests r6_mgl_roundtrip_shrink <repo> --write");
            else if (*committed != sample) fail(std::string("stale ") + kSample + ": regenerate with mg_core_tests r6_mgl_roundtrip_shrink <repo> --write");
            std::printf("planted: P2 failures %zu/%zu songs; shrunk %zu -> %zu statements\n%s", p2Failures, songs.size(), cx->statementsBefore,
                        cx->statementsAfter, cx->text.c_str());
        }
    }
    if (failures) {
        std::fprintf(stderr, "r6_mgl_roundtrip_shrink: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_roundtrip_shrink: OK planted bug found on %zu songs and shrunk to one track; product formatter clean\n", p2Failures);
    return 0;
}
