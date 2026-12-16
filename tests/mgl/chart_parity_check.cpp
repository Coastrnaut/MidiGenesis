// MG-3572: canonical MIDI listing and MG Chart parity rows. Written and compiled; run deferred to the one full test
// run (BUILD-1000). Argument: the fixture folder (tests/fixtures/chart). Writes only under the system temp folder.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/mgl/chart_parity.h"

using namespace mg::chart;
namespace cn = mg::midi::canon;

#define CP_CHECK(x) do { if (!(x)) { std::printf("chart_parity_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
void spit(const std::filesystem::path& p, const std::string& data) {
    std::ofstream f(p, std::ios::binary);
    f << data;
}
std::string str(const std::vector<std::uint8_t>& v) { return std::string(v.begin(), v.end()); }

std::vector<std::uint8_t> smf(const std::vector<std::uint8_t>& track1) {
    std::vector<std::uint8_t> f = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 1, 0xE0};
    const std::vector<std::uint8_t> t0 = {0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20, 0, 0xFF, 0x2F, 0};
    for (const auto* t : {&t0, &track1}) {
        f.insert(f.end(), {'M', 'T', 'r', 'k', 0, 0, 0, static_cast<std::uint8_t>(t->size())});
        f.insert(f.end(), t->begin(), t->end());
    }
    return f;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_parity_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_parity_check: FAIL no fixture folder\n");
        return 1;
    }
    const std::filesystem::path dir = mg::pathFromUtf8(argv[1]);
    CP_CHECK(std::string(cn::kCanonRules) == "mid-canon/1");

    // US1: encoding differences keep the canonical hash; a loudness change does not
    {
        const auto plain = smf({0, 0xFF, 0x03, 1, 'B', 0, 0x90, 40, 100, 0x60, 0x80, 40, 0, 0, 0x90, 41, 90, 0x60, 0x80, 41, 0, 0, 0xFF, 0x2F, 0});
        const auto other = smf({0, 0xFF, 0x03, 1, 'B', 0, 0xFF, 0x01, 1, 'x', 0, 0x90, 40, 100, 0x60, 40, 0, 0, 41, 90, 0x60, 41, 0, 0x40, 0xFF, 0x2F, 0});
        const auto louder = smf({0, 0xFF, 0x03, 1, 'B', 0, 0x90, 40, 101, 0x60, 0x80, 40, 0, 0, 0x90, 41, 90, 0x60, 0x80, 41, 0, 0, 0xFF, 0x2F, 0});
        const auto a = cn::decodeCanonical(plain), b = cn::decodeCanonical(other), c = cn::decodeCanonical(louder);
        CP_CHECK(a.ok && b.ok && c.ok);
        CP_CHECK(a.tracks.size() == 2 && a.tracks[1].name == "\"B\"");
        CP_CHECK(a.sha256() == b.sha256() && cn::compareCanonical(a, b).empty());
        CP_CHECK(a.sha256() != c.sha256());
        CP_CHECK(cn::compareCanonical(a, c) == "track 1 event 0 tick 0: 0 on 0 40 100 | 0 on 0 40 101");
        CP_CHECK(!cn::decodeCanonical({'n', 'o', 't', ' ', 'm', 'i', 'd', 'i', 0, 0, 0, 0, 0, 0}).ok);
    }

    // SC-001: a fixture rebuild decodes to 27 tracks (conductor + 26 lanes) and equals itself re-decoded
    ExpandOptions writtenBy;  // a planted writer: the rebuild takes it from the delivered file's credit line
    writtenBy.model = "planted-model-7";
    writtenBy.legacyKeylessSmf = true;
    auto ind = compileChart(slurp(dir / "industrial-035.mgchart"), Dialect::Industrial, writtenBy);
    CP_CHECK(ind.ok());
    const auto canon = cn::decodeCanonical(ind.value().smf);
    CP_CHECK(canon.ok && canon.tracks.size() == 27);
    CP_CHECK(canon.sha256() == cn::decodeCanonical(ind.value().smf).sha256());

    // US2: a manifest run over the fixtures, a missing file and a source that stops the build
    const auto tmp = std::filesystem::temp_directory_path() / ("mg-chart-parity-" + mg::sha256Hex(std::string(argv[1])).substr(0, 12));
    std::error_code ec;
    std::filesystem::remove_all(tmp, ec);
    std::filesystem::create_directories(tmp);
    auto fk = compileChart(slurp(dir / "funk-002.mgchart"), Dialect::Funk, writtenBy);
    CP_CHECK(fk.ok());
    spit(tmp / "i.mgchart", slurp(dir / "industrial-035.mgchart"));
    spit(tmp / "f.mgchart", slurp(dir / "funk-002.mgchart"));
    spit(tmp / "i.mid", str(ind.value().smf));
    spit(tmp / "f.mid", str(fk.value().smf));
    spit(tmp / "bad.mgchart", "SONG \"T\"\nPAT d KIT\nN 1:1:C1,C#9:100\nSECTION A bars=1\n1 d\nEND OF SONG\n");
    spit(tmp / "manifest.tsv",
         "id\tdialect\traw_reply\teffective_source\tdelivered_midi\n"
         "035\tindustrial\ti.mgchart\ti.mgchart\ti.mid\n"
         "# a comment line\n"
         "002\tfunk\tf.mgchart\tf.mgchart\tf.mid\n"
         "900\tfunk\tf.mgchart\tf.mgchart\tnone.mid\n"
         "901\tindustrial\tbad.mgchart\tbad.mgchart\ti.mid\n");
    auto rows = readManifest(mg::pathToUtf8(tmp / "manifest.tsv"));
    CP_CHECK(rows.ok() && rows.value().size() == 4 && rows.value()[1].line == 4);
    CP_CHECK(!parityAllMatched(runParity({})));  // an empty manifest is never a match (M1)
    const auto run = runParity(rows.value());
    CP_CHECK(run.rows.size() == 4 && run.matched == 2 && run.mismatched == 0 && run.failed == 2);
    CP_CHECK(run.rows[0].match && run.rows[0].rawBytesEqual == "yes" && run.rows[0].rebuiltCanonicalSha256 == run.rows[0].deliveredCanonicalSha256);
    CP_CHECK(run.rows[2].cause == "missing_file:delivered_midi");
    CP_CHECK(run.rows[3].cause == "build_stopped:chart.expand.unknown_drum_pitch");
    const std::string table = tableText(run);
    CP_CHECK(table.rfind(std::string(kParityHeader) + "\n", 0) == 0);
    CP_CHECK(std::count(table.begin(), table.end(), '\n') == 5);

    spit(tmp / "bad-manifest.tsv", "id\tdialect\traw_reply\teffective_source\tdelivered_midi\n035\tjazz\ta\tb\tc\n");
    auto bad = readManifest(mg::pathToUtf8(tmp / "bad-manifest.tsv"));
    CP_CHECK(!bad.ok() && bad.error().code == "chart.parity.manifest" && bad.error().message.find("line 2") != std::string::npos);
    std::filesystem::remove_all(tmp, ec);

    std::printf("chart_parity_check: OK\n");
    return 0;
}
