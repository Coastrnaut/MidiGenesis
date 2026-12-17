// MG-3571: MG Chart expansion. The fixtures must rebuild to the delivered files' SHA-256 (tests/fixtures/chart/
// expected.tsv). Written and compiled; run deferred to the one full test run (BUILD-1000). Argument: the fixture folder.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/midi/smf.h"

using namespace mg::chart;

#define CE_CHECK(x) do { if (!(x)) { std::printf("chart_expand_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::map<std::string, std::string> expectedHashes(const std::string& dir) {
    std::map<std::string, std::string> out;
    std::istringstream in(slurp(dir + "/expected.tsv"));
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto a = line.find('\t'), b = line.rfind('\t');
        if (a != std::string::npos && b != a) out[line.substr(0, a)] = line.substr(b + 1);
    }
    return out;
}

// Note-ons with a loudness above 0 in a file without running status (as the writer makes them).
int noteOns(const std::vector<std::uint8_t>& f) {
    int count = 0;
    std::size_t p = 14;
    while (p + 8 <= f.size()) {
        const std::size_t len = (std::size_t(f[p + 4]) << 24) | (std::size_t(f[p + 5]) << 16) | (std::size_t(f[p + 6]) << 8) | f[p + 7];
        std::size_t i = p + 8;
        const std::size_t stop = i + len;
        while (i < stop) {
            while (f[i] & 0x80) ++i;  // delta
            ++i;
            const std::uint8_t st = f[i];
            if (st == 0xFF) {
                i += 2;
                std::size_t n = 0;
                while (f[i] & 0x80) n = (n << 7) | (f[i++] & 0x7F);
                n = (n << 7) | f[i++];
                i += n;
            } else if ((st & 0xF0) == 0xC0 || (st & 0xF0) == 0xD0) {
                i += 2;
            } else {
                if ((st & 0xF0) == 0x90 && f[i + 2] > 0) ++count;
                i += 3;
            }
        }
        p = stop;
    }
    return count;
}

const std::string kFunkHead = "SONG \"T\"\nTEMPO 100\nMETRE 4/4\nSWING 58\n";

}  // namespace

MG_TEST_MAIN_ARGS(chart_expand_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_expand_check: FAIL no fixture folder\n");
        return 1;
    }
    const std::string dir = argv[1];
    const auto want = expectedHashes(dir);
    CE_CHECK(want.size() == 2);
    CE_CHECK(std::string(kTimingRules) == "mgchart-timing/1");

    // US1: byte-exact rebuilds of the two delivered songs
    // The delivered songs were written by this model; its id comes from the run's records, never from the product (MG-172).
    ExpandOptions writtenBy;
    writtenBy.model = "claude-opus-5-5";
    writtenBy.legacyKeylessSmf = true;
    auto ind = compileChart(slurp(dir + "/industrial-035.mgchart"), Dialect::Industrial, writtenBy);
    CE_CHECK(ind.ok());
    CE_CHECK(mg::sha256Hex(ind.value().smf) == want.at("industrial-035.mgchart"));
    CE_CHECK(ind.value().song.lanes.size() == 26);
    CE_CHECK(ind.value().song.timingRules == "mgchart-timing/1");
    auto fk = compileChart(slurp(dir + "/funk-002.mgchart"), Dialect::Funk, writtenBy);  // build date 2026-12-13 by default
    {  // the credit names the planted model and the date; without a model it names none
        CE_CHECK(ind.value().song.credit == "Composed by Claude, model claude-opus-5-5, 2026-12-12");
        CE_CHECK(fk.value().song.credit == "Composed by Claude, model claude-opus-5-5, 2026-12-13");
        ExpandOptions other;
        other.model = "planted-model-7";
        other.buildDate = "2026-12-14";
        CE_CHECK(compileChart(slurp(dir + "/funk-002.mgchart"), Dialect::Funk, other).value().song.credit == "Composed by Claude, model planted-model-7, 2026-12-14");
        CE_CHECK(compileChart(slurp(dir + "/industrial-035.mgchart"), Dialect::Industrial).value().song.credit == "Composed by Claude, 2026-12-12");
        CE_CHECK(creditModel("xx Composed by Claude, model planted-model-7, 2026-12-14 yy") == "planted-model-7");
        CE_CHECK(creditDateOf("xx Composed by Claude, model planted-model-7, 2026-12-14 yy") == "2026-12-14");
        {  // a label with ':' or blanks is written so that it reads back
            ExpandOptions odd;
            odd.model = "local:qwen 27b";
            const auto c = compileChart(slurp(dir + "/industrial-035.mgchart"), Dialect::Industrial, odd).value().song.credit;
            CE_CHECK(c == "Composed by Claude, model local-qwen-27b, 2026-12-12" && creditModel(c) == "local-qwen-27b" && creditDateOf(c) == "2026-12-12");
        }
        CE_CHECK(creditModel("Composed by Claude, 2026-12-14").empty() && creditDateOf("Composed by Claude, 2026-12-14") == "2026-12-14");
    }
    CE_CHECK(fk.ok());
    CE_CHECK(mg::sha256Hex(fk.value().smf) == want.at("funk-002.mgchart"));
    CE_CHECK(fk.value().song.lanes.size() == 27);

    // Same seven pitch classes, different tonic. The engine needs both the
    // standard two-sharp signature and the exact mode to recover E Dorian.
    {
        auto text = slurp(dir + "/funk-002.mgchart");
        const std::string key = "KEY A B C# D E F# G";
        const auto at = text.find(key);
        CE_CHECK(at != std::string::npos);
        text.replace(at, key.size(), "KEY E F# G A B C# D");
        auto built = compileChart(text, Dialect::Funk);
        CE_CHECK(built.ok());
        const mg::KeySignature expected{4, "dorian"};
        const auto& out = built.value();
        const auto score = toComposition(out.song, out.doc);
        CE_CHECK(score.keyDeclared && score.key == expected && out.doc.scale == fk.value().doc.scale);
        auto smf = mg::midi::readSmf(out.smf);
        CE_CHECK(smf.ok());
        int signatures = 0, modes = 0;
        for (const auto& event : smf.value().tracks.front().events) {
            if (event.tick != 0 || !event.isMeta()) continue;
            if (event.metaType == 0x59 && event.data == std::vector<std::uint8_t>({2, 1})) ++signatures;
            if (event.metaType == 1 && std::string(event.data.begin(), event.data.end()) == "mg:key E dorian") ++modes;
        }
        CE_CHECK(signatures == 1 && modes == 1);
        mg::midi::ImportReport report;
        auto back = mg::midi::smfToComposition(smf.value(), report);
        CE_CHECK(back.ok() && back.value().keyDeclared && back.value().key == expected);
        // Relative major and minor share a signature. Retain the tonic and mode on import.
        for (bool minor : {false, true}) {
            auto standard = text;
            standard.replace(at, key.size(), minor ? "KEY B C# D E F# G A" : "KEY D E F# G A B C#");
            auto compiled = compileChart(standard, Dialect::Funk);
            CE_CHECK(compiled.ok());
            auto file = mg::midi::readSmf(compiled.value().smf);
            CE_CHECK(file.ok());
            mg::midi::ImportReport roundTrip;
            auto restored = mg::midi::smfToComposition(file.value(), roundTrip);
            const mg::KeySignature wantKey{minor ? 11 : 2, minor ? "minor" : "major"};
            CE_CHECK(restored.ok() && restored.value().keyDeclared && restored.value().key == wantKey);
        }
        CE_CHECK(!readChart("KEY C D E F F# A B\n", Dialect::Funk).declaredKey);
        CE_CHECK(!readChart("KEY E F# G A B C# D\nKEY C D E F F# A B\n", Dialect::Funk).declaredKey);
        CE_CHECK(!readChart("KEY E F# typo A B C# D\n", Dialect::Funk).declaredKey);
    }

    // US1: SEED changes the lanes with looseness only in timing (KICK has none, BASS 3 ticks)
    {
        const std::string body = "PAT k KICK\nkick X...X...X...X...\nPAT b BASS\nS E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2 E2\n"
                                 "SECTION A bars=2\n1-2 k, b\nEND OF SONG\n";
        auto s7 = compileChart("SONG \"T\"\nTEMPO 120\nSEED 7\n" + body, Dialect::Industrial);
        auto s8 = compileChart("SONG \"T\"\nTEMPO 120\nSEED 8\n" + body, Dialect::Industrial);
        CE_CHECK(s7.ok() && s8.ok());
        const auto& k7 = s7.value().song.lanes[0].notes;
        const auto& k8 = s8.value().song.lanes[0].notes;
        CE_CHECK(k7.size() == 8 && k8.size() == 8);
        for (std::size_t i = 0; i < k7.size(); ++i) CE_CHECK(k7[i].start == k8[i].start);
        const auto& b7 = s7.value().song.lanes[8].notes;
        const auto& b8 = s8.value().song.lanes[8].notes;
        CE_CHECK(b7.size() == 32 && b8.size() == 32);
        bool differs = false;
        for (std::size_t i = 0; i < b7.size(); ++i) differs = differs || b7[i].start != b8[i].start;
        CE_CHECK(differs);
    }

    // US2: SWING 58 moves the second sixteenth to tick 139; metre=6/8 and unit=4/3 stay straight
    {
        auto sw = compileChart(kFunkHead + "PAT d KIT\nkick .X..............\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Funk);
        CE_CHECK(sw.ok() && sw.value().song.lanes[0].notes.size() == 1 && sw.value().song.lanes[0].notes[0].start == 139);
        auto st = compileChart(kFunkHead + "PAT d KIT metre=6/8\nkick .X..........\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Funk);
        CE_CHECK(st.ok() && st.value().song.lanes[0].notes.size() == 1 && st.value().song.lanes[0].notes[0].start == 120);
        auto tr = compileChart(kFunkHead + "PAT d KIT unit=4/3\nkick .X..........\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Funk);
        CE_CHECK(tr.ok() && tr.value().song.lanes[0].notes.size() == 1 && tr.value().song.lanes[0].notes[0].start == 160);
        auto late = compileChart(kFunkHead + "PAT d KIT late=10\nkick X...............\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Funk);
        CE_CHECK(late.ok() && late.value().song.lanes[0].notes[0].start == 12);
    }

    // Edge cases: a non-drum pitch in a KIT pattern; a song without notes
    {
        auto bad = compileChart("SONG \"T\"\nPAT d KIT\nN 1:1:C1,C#9:100\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Industrial);
        CE_CHECK(!bad.ok() && bad.error().code == "chart.expand.unknown_drum_pitch");
        auto none = compileChart("SONG \"T\"\nSECTION A bars=1\nEND OF SONG\n", Dialect::Industrial);
        CE_CHECK(none.ok() && !none.value().song.written && none.value().smf.empty());
    }

    // US3: one editable score; notes equal the file's note-ons; a pattern placed twice carries two occurrence IDs
    {
        const auto& out = ind.value();
        const mg::Composition c = toComposition(out.song, out.doc);
        CE_CHECK(c.tracks.size() == 26 && c.tracks[0].name == "01 Kick");
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {  // lanes declared through core/lanes.h (MG-3580..3584)
            CE_CHECK(mg::laneIdUsable(c, i));
            CE_CHECK(c.tracks[i].sourceChannel == c.tracks[i].channel);
        }
        CE_CHECK(mg::findLane(c, "01 Kick").ok() && mg::findLane(c, "01 Kick").value() == 0);
        std::size_t notes = 0;
        std::map<std::string, std::set<std::string>> usesOf;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) {
                ++notes;
                const auto at = n.motifId.find('@');
                if (at != std::string::npos) usesOf[n.motifId.substr(0, at)].insert(n.motifId.substr(at + 1));
            }
        CE_CHECK(static_cast<int>(notes) == noteOns(out.smf));
        bool shared = false;
        for (const auto& [ev, uses] : usesOf) shared = shared || uses.size() >= 2;
        CE_CHECK(shared);
        CE_CHECK(!mg::hasErrors(mg::validateComposition(c)));
    }

    std::printf("chart_expand_check: OK\n");
    return 0;
}
