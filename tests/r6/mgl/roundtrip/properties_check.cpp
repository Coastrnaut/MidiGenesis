// MG-734 (R6-168) core.r6_mgl_roundtrip_properties: the five round-trip properties (P1 idempotent format, P2 AST
// round-trip, P3 SMF sha256 round-trip, P4 text -> JSON -> text, P5 patch/format commute) hold on the 24 R6-004 songs,
// every `mgl examples` plan and 5,000 MG-726 generated valid sentences; every skip carries a reason; a non-loading input
// counts as invalid; two runs give the same report. A property failure passes only when its shrunk counterexample is
// recorded in tests/r6/mgl/roundtrip/counterexamples/recorded-product.json (product fixes are separate scoped bugs); a
// recorded entry that no longer fails is reported stale.
//   mg_core_tests r6_mgl_roundtrip_properties ROOT [--write]
// mg_core only (Qt-free), offline; writes only with --write (the recorded counterexamples).
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <set>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/roundtrip_check.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kRecorded = "tests/r6/mgl/roundtrip/counterexamples/recorded-product.json";
std::string key(const std::string& set, const std::string& property, const std::string& sha) { return set + " " + property + " " + sha; }
std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_roundtrip_properties, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_roundtrip_properties ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const bool write = argc > 2 && std::strcmp(argv[2], "--write") == 0;
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    const auto t0 = std::chrono::steady_clock::now();

    std::vector<RoundtripInput> songs;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(root / "tests/fixtures/r6/main/songs"))
        if (e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) songs.push_back({"songs", readFile(f)});
    if (songs.size() != 24) fail("expected 24 R6-004 songs, found " + std::to_string(songs.size()));
    const std::vector<RoundtripInput> examples = exampleInputs();
    if (examples.empty()) fail("no model examples");
    const RoundtripOptions options;
    const std::vector<RoundtripInput> generated = generatedInputs(options);
    if (generated.size() != options.fuzzSentences) fail("expected 5000 generated sentences, got " + std::to_string(generated.size()));

    std::vector<RoundtripInput> all = songs;
    all.insert(all.end(), examples.begin(), examples.end());
    all.insert(all.end(), generated.begin(), generated.end());
    all.push_back({"invalid_probe", "MGL 1\nTRACK {\n"});  // does not load: counted invalid, no property scored
    const RoundtripReport rep = runRoundtripSuite(all, options);

    for (const auto& s : rep.sets) {
        if (s.name == "invalid_probe") {
            if (s.invalid != 1) fail("the non-loading probe is not counted invalid");
            for (const auto& p : s.properties)
                if (p.checked + p.skipped != 0) fail("a property was scored on the non-loading probe");
            continue;
        }
        if (s.invalid != 0) fail(s.name + ": " + std::to_string(s.invalid) + " input(s) do not load");
        for (int p = 0; p < kRoundtripProperties; ++p) {
            const PropertyCount& c = s.properties[static_cast<std::size_t>(p)];
            const std::string tag = s.name + " P" + std::to_string(p + 1);
            if (c.checked + c.skipped != s.documents - s.invalid) fail(tag + ": checked + skipped != valid documents");
            if (c.held + c.failed != c.checked) fail(tag + ": held + failed != checked");
            std::size_t reasons = 0;
            for (const auto& [k, v] : c.skipReasons) {
                if (k.empty()) fail(tag + ": a skip without a reason");
                reasons += v;
            }
            if (reasons != c.skipped) fail(tag + ": skip reasons do not add up");
            if (p != 2 && p != 4 && c.skipped != 0) fail(tag + ": P1, P2 and P4 apply to every valid document");
        }
    }
    // Every failure must be recorded; every recorded entry must still fail.
    mg::Json recorded = mg::Json::object();
    recorded["schema"] = mg::Json("midigenesis.mgl.roundtrip.recorded.v1");
    recorded["note"] = mg::Json("Product round-trip failures found by MG-734, one shrunk counterexample per failing input and property; the "
                                "product fixes are separate scoped bugs. Regenerate with mg_core_tests r6_mgl_roundtrip_properties <repo> --write.");
    mg::JsonArray entries;
    for (const auto& cx : rep.counterexamples) entries.push_back(cx.json());
    recorded["counterexamples"] = mg::Json(std::move(entries));
    const std::string recordedText = recorded.dump(2) + "\n";
    if (write) {
        std::ofstream(root / kRecorded, std::ios::binary) << recordedText;
        std::printf("r6_mgl_roundtrip_properties: wrote %s (%zu counterexamples)\n", kRecorded, rep.counterexamples.size());
    }
    const std::string committedText = readFile(root / kRecorded);
    std::set<std::string> known;
    const auto committed = mg::Json::parse(committedText);
    if (!committed.ok()) fail(std::string("missing or unreadable ") + kRecorded + ": regenerate with --write");
    else
        for (const auto& e : committed.value()["counterexamples"].asArray())
            known.insert(key(e["set"].asString(), e["property"].asString(), e["input_sha256"].asString()));
    std::set<std::string> found;
    for (const auto& cx : rep.counterexamples) {
        const std::string k = key(cx.set, "P" + std::to_string(cx.property), cx.inputSha256);
        found.insert(k);
        if (!known.count(k)) fail("unrecorded counterexample " + k + ": " + cx.reason + "\n" + cx.text);
    }
    for (const auto& k : known)
        if (!found.count(k)) fail("stale recorded counterexample (no longer fails): " + k);
    if (committed.ok() && committedText != recordedText) fail(std::string("stale ") + kRecorded + ": regenerate with --write");
    std::size_t failedTotal = 0;
    for (const auto& s : rep.sets)
        for (const auto& p : s.properties) failedTotal += p.failed;
    if (rep.sets.size() != 4) fail("expected 4 input sets in the report");

    // Determinism (SC-004): sentences generated again from the same seed, and the whole report over them, are identical.
    std::vector<RoundtripInput> again = songs;
    again.insert(again.end(), examples.begin(), examples.end());
    const std::vector<RoundtripInput> regenerated = generatedInputs(options);
    again.insert(again.end(), regenerated.begin(), regenerated.end());
    again.push_back(all.back());
    if (runRoundtripSuite(again, options).json().dump(2) != rep.json().dump(2)) fail("two runs with the same seed give different reports");

    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s\n", rep.json().dump(2).c_str());
    if (failures) {
        std::fprintf(stderr, "r6_mgl_roundtrip_properties: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_roundtrip_properties: OK songs %zu examples %zu generated %zu; %zu property failures, all recorded (%zu "
                "counterexamples), 0 unrecorded (%.1f s)\n",
                songs.size(), examples.size(), generated.size(), failedTotal, rep.counterexamples.size(), secs);
    return 0;
}
