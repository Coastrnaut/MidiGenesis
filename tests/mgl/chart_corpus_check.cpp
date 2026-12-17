// MG-3574: corpus manifest from delivered song folders and the corpus run with the raw first pass, on a temporary corpus
// made from the two fixtures. Written and compiled; run deferred to the one full test run (BUILD-1000). Argument: the
// fixture folder (tests/fixtures/chart). Writes only under the system temp folder.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_corpus.h"

namespace fs = std::filesystem;
using namespace mg::chart;

#define CC_CHECK(x) do { if (!(x)) { std::printf("chart_corpus_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

void put(const fs::path& p, const std::string& bytes) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary);
    f << bytes;
}

std::string bytesOf(const std::vector<std::uint8_t>& v) { return std::string(v.begin(), v.end()); }

std::string name(const std::string& path) { return mg::pathToUtf8(mg::pathFromUtf8(path).filename()); }
std::string parentName(const std::string& path) { return mg::pathToUtf8(mg::pathFromUtf8(path).parent_path().filename()); }

}  // namespace

MG_TEST_MAIN_ARGS(chart_corpus_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_corpus_check: FAIL no fixture folder\n");
        return 1;
    }
    const fs::path fix = mg::pathFromUtf8(argv[1]);
    const std::string ind = slurp(fix / "industrial-035.mgchart"), funk = slurp(fix / "funk-002.mgchart");
    ExpandOptions writtenBy;  // a planted writer: the build date is found after it in the credit line
    writtenBy.legacyKeylessSmf = true;
    writtenBy.model = "planted-model-7";
    auto indBuilt = compileChart(ind, Dialect::Industrial, writtenBy);
    auto funkBuilt = compileChart(funk, Dialect::Funk, writtenBy);
    CC_CHECK(indBuilt.ok() && funkBuilt.ok());
    const std::string indMid = bytesOf(indBuilt.value().smf), funkMid = bytesOf(funkBuilt.value().smf);
    const std::string broken = "SONG \"T\"\nPAT d KIT\nN 1:1:C1,C#9:100\nSECTION A bars=1\n1 d\nEND OF SONG\n";

    const auto tmp = fs::temp_directory_path() / ("mg-chart-corpus-" + mg::sha256Hex(std::string(argv[1])).substr(0, 12));
    std::error_code ec;
    fs::remove_all(tmp, ec);
    const fs::path del = tmp / "delivered", rep = tmp / "replies";
    put(del / "035 A" / "A - 26 tracks.mid", indMid);  // reply used as it came
    put(del / "035 A" / "source.txt", ind);
    put(rep / "035" / "reply.txt", ind);
    put(del / "002 B" / "B - 26 tracks.mid", indMid);  // two-digit reply folder; reply differs only by a comment line
    put(del / "002 B" / "source.txt", ind);
    put(rep / "02" / "reply.txt", ind + "\n# a remark the factory took out\n");
    put(del / "007 C" / "C - version 2.mid", indMid);  // later version; raw reply kept beside it and does not build
    put(del / "007 C" / "source - version 2.txt", ind);
    put(del / "007 C" / "reply-original.txt", broken);
    put(del / "009 E" / "E - 26 tracks.mid", funkMid);  // delivered file of another song
    put(del / "009 E" / "source.txt", ind);
    put(del / "010 D" / "notes.txt", "no MIDI here");    // skipped
    put(del / "Old song" / "x.mid", indMid);             // not a numbered folder: ignored
    fs::create_directories(rep, ec);

    // US1: the manifest
    CC_CHECK(scanCorpus("jazz", mg::pathToUtf8(del), mg::pathToUtf8(rep)).error().code == "chart.corpus.dialect");
    CC_CHECK(scanCorpus("industrial", mg::pathToUtf8(tmp / "none"), mg::pathToUtf8(rep)).error().code == "chart.corpus.folder");
    auto scan = scanCorpus("industrial", mg::pathToUtf8(del), mg::pathToUtf8(rep));
    CC_CHECK(scan.ok());
    const auto& rows = scan.value().rows;
    CC_CHECK(rows.size() == 4);
    CC_CHECK(rows[0].row.id == "industrial-002" && rows[1].row.id == "industrial-007" && rows[2].row.id == "industrial-009" &&
             rows[3].row.id == "industrial-035");
    CC_CHECK(rows[0].rawFrom == "replies" && parentName(rows[0].row.rawReply) == "02");
    CC_CHECK(rows[1].rawFrom == "reply-original" && name(rows[1].row.effectiveSource) == "source - version 2.txt");
    CC_CHECK(rows[2].rawFrom == "source" && rows[2].row.rawReply == rows[2].row.effectiveSource);
    CC_CHECK(rows[3].rawFrom == "replies" && parentName(rows[3].row.rawReply) == "035");
    CC_CHECK(rows[3].row.buildDate.empty());
    CC_CHECK(scan.value().skipped.size() == 1 && scan.value().skipped[0].folder == "010 D" && scan.value().skipped[0].reason == "no MIDI file");
    // the same tree gives the same manifest
    CC_CHECK(manifestText(scanCorpus("industrial", mg::pathToUtf8(del), mg::pathToUtf8(rep)).value()) == manifestText(scan.value()));

    {  // funk: the build date comes from the delivered credit line, and only through fillBuildDates
        const fs::path fdel = tmp / "fdelivered";
        put(fdel / "002 Hinge" / "Hinge - 27 tracks.mid", funkMid);
        put(fdel / "002 Hinge" / "source.txt", funk);
        auto fs1 = scanCorpus("funk", mg::pathToUtf8(fdel), mg::pathToUtf8(rep));
        CC_CHECK(fs1.ok() && fs1.value().rows.size() == 1 && fs1.value().rows[0].row.buildDate.empty());
        CC_CHECK(fillBuildDates(fs1.value()).ok());
        CC_CHECK(fs1.value().rows[0].row.buildDate == "2026-12-13" && fs1.value().rows[0].buildDateFrom == "delivered");
        // the factory's own record wins when given (M3): the date of the row's time column, source "status"
        put(tmp / "status.tsv", "number\ttitle\tstate\ttime\n002\tHinge\tdelivered\t2026-12-12 23:59\n");
        CC_CHECK(fillBuildDates(fs1.value(), mg::pathToUtf8(tmp / "status.tsv")).ok());
        CC_CHECK(fs1.value().rows[0].row.buildDate == "2026-12-12" && fs1.value().rows[0].buildDateFrom == "status");
        CC_CHECK(manifestText(fs1.value()).find("\t2026-12-12\tstatus\n") != std::string::npos);
        put(tmp / "status-other.tsv", "number\ttime\n009\t2026-12-01 10:00\n");  // not listed: back to the delivered file
        CC_CHECK(fillBuildDates(fs1.value(), mg::pathToUtf8(tmp / "status-other.tsv")).ok());
        CC_CHECK(fs1.value().rows[0].buildDateFrom == "delivered");
        put(tmp / "status-bad.tsv", "number\ttitle\n002\tHinge\n");
        CC_CHECK(fillBuildDates(fs1.value(), mg::pathToUtf8(tmp / "status-bad.tsv")).error().code == "chart.corpus.status");
    }

    // the manifest round trip keeps raw_from
    const fs::path manifest = tmp / "industrial.tsv";
    put(manifest, manifestText(scan.value()));
    auto back = readCorpusManifest(mg::pathToUtf8(manifest));
    CC_CHECK(back.ok() && back.value().size() == 4 && back.value()[1].rawFrom == "reply-original");

    // US2: the corpus run
    const auto run = runCorpus(back.value());
    CC_CHECK(run.rows.size() == 4);
    CC_CHECK(run.rows[0].parity.match && run.rows[0].rawFirstPass == "yes");   // 002: raw differs, same music
    CC_CHECK(run.rows[1].parity.match && run.rows[1].rawFirstPass == "stopped" &&
             run.rows[1].rawFirstPassCause == "build_stopped:chart.expand.unknown_drum_pitch");
    CC_CHECK(!run.rows[2].parity.match && run.rows[2].parity.cause == "canonical_differs" && run.rows[2].rawFirstPass == "no");
    CC_CHECK(run.rows[3].parity.match && run.rows[3].rawFirstPass == "yes");   // 035: reply used as it came
    CC_CHECK(run.industrial.songs == 4 && run.industrial.matched == 3 && run.industrial.mismatched == 1 && run.industrial.failed == 0);
    CC_CHECK(run.industrial.rawFirstPassYes == 2 && run.funk.songs == 0 && run.all.songs == 4);
    CC_CHECK(run.all.matched + run.all.mismatched + run.all.failed == run.all.songs);
    CC_CHECK(run.rows[0].buildDateFrom == "none" && run.industrial.dateFromNone == 4 && run.all.dateFromStatus == 0);
    CC_CHECK(corpusTableText(run).find("\tbuild_date_from\n") != std::string::npos);
    CC_CHECK(!corpusAllMatched(run));
    {
        const std::string table = corpusTableText(run);
        CC_CHECK(table.rfind(std::string(kParityHeader) + "\traw_from\traw_first_pass\traw_first_pass_cause\tbuild_date_from\n", 0) == 0);
        std::size_t lines = 0;
        for (char c : table) lines += c == '\n';
        CC_CHECK(lines == 5);
    }
    CC_CHECK(!corpusAllMatched(runCorpus({})));  // nothing proven: never a match

    fs::remove_all(tmp, ec);
    std::printf("chart_corpus_check: OK\n");
    return 0;
}
