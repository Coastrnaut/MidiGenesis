// MG-879 (RP-178 F3-09) SMF plausibility warnings (Qt-free): values at each limit give no warning and one step beyond
// gives exactly one named warning with track, tick and value; the imported song keeps the values exactly as before;
// every tracked .mid in the repository (outside the planted set) gives none; the planted files under
// tests/fixtures/r6/smf_plausibility equal the bytes built here.
//   mg_core_tests r6_smf_plausibility_check <repo root>          check
//   mg_core_tests r6_smf_plausibility_check write <dir>           write the four planted files
#include "mg_test_main.h"
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::midi;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr int kBar = 4 * 480;  // 4/4 at 480 PPQ

RawEvent metaEvent(Tick tick, std::uint8_t type, std::vector<std::uint8_t> data) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
RawEvent chanEvent(Tick tick, std::uint8_t status, std::uint8_t a, std::uint8_t b) {
    RawEvent e;
    e.tick = tick;
    e.status = status;
    e.data = {a, b};
    return e;
}
RawEvent tempo(Tick tick, std::uint32_t us) {
    return metaEvent(tick, 0x51, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)});
}
RawEvent meter(Tick tick, std::uint8_t num, std::uint8_t exp) { return metaEvent(tick, 0x58, {num, exp, 24, 8}); }

// Conductor track with `metas` plus End Of Track at `end`; one piano note on track 2.
SmfFile song(std::vector<RawEvent> metas, Tick end = kBar) {
    SmfFile f;
    f.format = 1;
    f.division = 480;
    RawTrack t0;
    t0.events = std::move(metas);
    t0.events.push_back(metaEvent(end, 0x2F, {}));
    RawTrack t1;
    t1.events.push_back(chanEvent(0, 0x90, 60, 90));
    t1.events.push_back(chanEvent(480, 0x80, 60, 64));
    t1.events.push_back(metaEvent(480, 0x2F, {}));
    f.tracks.push_back(std::move(t0));
    f.tracks.push_back(std::move(t1));
    return f;
}

struct Imported {
    ImportReport rep;
    Composition c;
    int plausibility = 0;
};
Imported import(const SmfFile& f) {
    Imported r;
    auto c = smfToComposition(f, r.rep);
    if (c.ok()) r.c = c.value();
    for (const auto& w : r.rep.warnings) r.plausibility += isPlausibilityWarning(w.code) ? 1 : 0;
    return r;
}
int count(const Imported& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.rep.warnings) n += w.code == code ? 1 : 0;
    return n;
}

struct Planted {
    const char* name;
    const char* code;
    SmfFile file;
};
std::vector<Planted> planted() {
    return {{"tempo_1us.mid", "import.tempo_out_of_range", song({tempo(0, 1)})},
            {"meter_num0.mid", "import.meter_zero_numerator", song({meter(0, 0, 2)})},
            {"meter_den9.mid", "import.meter_denominator_out_of_range", song({meter(0, 5, 9)})},
            {"too_long.mid", "import.too_long", song({}, Tick(2000) * kBar + 1)}};
}

std::vector<std::uint8_t> readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in), {});
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_smf_plausibility_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "write") {
        fs::create_directories(argv[2]);
        for (const auto& p : planted()) {
            const auto bytes = writeSmf(p.file);
            std::ofstream out(fs::path(argv[2]) / p.name, std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
        std::printf("r6_smf_plausibility_check: wrote 4 files\n");
        return 0;
    }
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_smf_plausibility_check <repo root> | write <dir>\n");
        return 2;
    }
    const fs::path root(argv[1]);

    // Limits: at the limit no warning, one step beyond exactly one.
    check(import(song({tempo(0, 60000)})).plausibility == 0, "1000 BPM is plausible");
    check(import(song({tempo(0, 6000000)})).plausibility == 0, "10 BPM is plausible");
    check(count(import(song({tempo(0, 59999)})), "import.tempo_out_of_range") == 1, "above 1000 BPM warns once");
    check(count(import(song({tempo(0, 6000001)})), "import.tempo_out_of_range") == 1, "below 10 BPM warns once");
    check(count(import(song({tempo(0, 0)})), "import.tempo_out_of_range") == 0, "zero tempo keeps only import.bad_tempo");
    check(import(song({meter(0, 1, 6)})).plausibility == 0, "1/64 is plausible");
    check(count(import(song({meter(0, 3, 7)})), "import.meter_denominator_out_of_range") == 1, "exponent 7 warns once");
    check(count(import(song({meter(0, 0, 2)})), "import.meter_zero_numerator") == 1, "numerator 0 warns once");
    check(import(song({}, Tick(1024) * kBar)).plausibility == 0, "1024 bars ending on the next bar line is plausible");
    check(count(import(song({}, Tick(1024) * kBar + 1)), "import.too_long") == 1, "1025 bars warns once");
    check(import(song({tempo(0, 500000), meter(0, 4, 2)})).plausibility == 0, "an ordinary song gives none");

    // Several values: one warning each, each with its own location and value.
    {
        auto r = import(song({tempo(0, 1), tempo(kBar, 2)}, 2 * kBar));
        check(count(r, "import.tempo_out_of_range") == 2, "two bad tempos give two warnings");
        bool located = false;
        for (const auto& w : r.rep.warnings)
            if (w.code == "import.tempo_out_of_range" && w.tick == kBar && w.track == 0 && w.value.rfind("2 us/quarter", 0) == 0) located = true;
        check(located, "second tempo warning names track 0, its tick and its value");
        auto both = import(song({meter(0, 0, 9)}));
        check(count(both, "import.meter_zero_numerator") == 1 && count(both, "import.meter_denominator_out_of_range") == 1,
              "numerator 0 with exponent 9 gives both warnings");
    }

    // Content unchanged: the values are kept (tempo) or replaced exactly as before (meter clamping).
    {
        auto r = import(song({tempo(0, 1)}));
        check(!r.c.timeMap.tempos().empty() && r.c.timeMap.tempos()[0].microsPerQuarter == 1u, "tempo 1 us kept as written");
        auto m = import(song({meter(0, 5, 9)}));
        check(!m.c.timeMap.meters().empty() && m.c.timeMap.meters()[0].numerator == 5 && m.c.timeMap.meters()[0].denominator == 64,
              "denominator exponent 9 imported as 64 as before");
        auto z = import(song({meter(0, 0, 2)}));
        check(!z.c.timeMap.meters().empty() && z.c.timeMap.meters()[0].numerator == 1, "numerator 0 imported as 1 as before");
        const ImportWarning w{"import.too_long", "song longer than 1024 bars", -1, 99, "1025 bars"};
        check(describeImportWarning(w) == "import.too_long at end tick 99: value 1025 bars; song longer than 1024 bars", "describe without a track");
        const ImportWarning t{"import.tempo_out_of_range", "m", 0, 0, "1 us/quarter (6e+07 BPM)"};
        check(describeImportWarning(t) == "import.tempo_out_of_range at track 1 tick 0: value 1 us/quarter (6e+07 BPM); m", "describe with a track");
    }

    // Planted files: committed bytes equal the bytes built here, and each gives exactly its one warning.
    const fs::path plantedDir = root / "tests" / "fixtures" / "r6" / "smf_plausibility";
    for (const auto& p : planted()) {
        const auto want = writeSmf(p.file);
        check(readAll(plantedDir / p.name) == want, std::string("planted file matches: ") + p.name);
        auto r = import(p.file);
        check(r.plausibility == 1 && count(r, p.code) == 1, std::string("planted file gives exactly one ") + p.code);
    }

    // Every tracked-style .mid of the repository outside the planted set: no plausibility warning.
    int scanned = 0, unreadable = 0;
    for (const char* top : {"docs", "tests", "examples", "assets"}) {
        std::error_code ec;
        if (!fs::is_directory(root / top, ec)) continue;
        for (auto it = fs::recursive_directory_iterator(root / top, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            auto ext = it->path().extension().string();
            for (auto& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (ext != ".mid" && ext != ".midi") continue;
            if (it->path().parent_path() == plantedDir) continue;
            auto bytes = readFileBytes(it->path().string());
            auto smf = bytes.ok() ? readSmf(bytes.value()) : Result<SmfFile>::fail("io", "unreadable");
            if (!smf.ok()) {
                ++unreadable;  // corrupt fixtures are refused by the reader before any plausibility check
                continue;
            }
            ++scanned;
            auto r = import(smf.value());
            for (const auto& w : r.rep.warnings)
                if (isPlausibilityWarning(w.code)) check(false, it->path().string() + ": " + describeImportWarning(w));
        }
    }
    check(scanned > 0, "repository MIDI files were found");

    if (failures) {
        std::printf("r6_smf_plausibility_check: FAILED (%d)\n", failures);
        return 1;
    }
    std::printf("r6_smf_plausibility_check: OK (limits, planted 4, repository files %d, unreadable %d)\n", scanned, unreadable);
    return 0;
}
