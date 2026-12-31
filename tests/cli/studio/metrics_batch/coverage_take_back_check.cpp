// MG-2998 backlog.mg_2998.fr004_take_back: `studio metrics batch --coverage` when a file cannot be written after both places were
// found free. cli.metrics_batch B11 stops at that earlier check; here the save itself fails (the test fault of platform::saveAtomic).
//   1. two new files, the table's save fails: the report was there when the table was to be saved, and is taken back;
//   2. the report's own save fails: the table is never begun;
//   3. --overwrite over an older pair, the table's save fails: the older table keeps its bytes, the newer report stays and its
//      table_sha256 is not that table's.
// With `one_file`, backlog.mg_2998.fr004_one_file: --coverage and --out that are one file (another letter case where the disk ignores it, "./",
// a hard link, a linked folder) are refused with exit 2 before anything is written, also with --overwrite; where the disk tells
// the two cases apart, both files are written. A report over the list or over a song is refused as well.
// Usage: coverage_take_back_check <song.mid> <work dir> [one_file]. Qt-free, in process, offline. Prints "coverage_take_back_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "studio_core.h"

namespace fs = std::filesystem;
namespace pl = mg::platform;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("coverage_take_back_check: FAIL %s\n", what.c_str());
}

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// One save fails at `step`; the fault ends with the object.
struct FailingSave {
    FailingSave(const char* name, pl::SaveStep step) { pl::setSaveFaultForTest(step, name); }
    ~FailingSave() { pl::setSaveFaultForTest(pl::SaveStep::None, {}); }
};

struct Run {
    int code = -1;
    std::string error, text;
};
Run batch(const fs::path& work, bool overwrite, const fs::path& table = "table.tsv", const fs::path& cov = "cov.tsv") {
    const auto at = [&](const fs::path& name) { return mg::pathToUtf8(work / name); };
    std::vector<std::string> args = {"studio", "metrics", "batch", "--list", at("list.tsv"), "--all", "--out", at(table), "--coverage", at(cov), "--json"};
    if (overwrite) args.push_back("--overwrite");
    mg::studio::Host host;
    host.program = "coverage_take_back_check";
    std::ostringstream out, err;
    std::istringstream in;
    Run r;
    r.code = mg::studio::run(args, host, out, err, in, mg::studio::builtinRegistry());
    r.text = out.str() + err.str();
    auto j = mg::Json::parse(out.str());
    if (j.ok()) r.error = j.value()["error"]["code"].asString();
    return r;
}

std::size_t filesIn(const fs::path& dir) {
    return static_cast<std::size_t>(std::distance(fs::directory_iterator(dir), fs::directory_iterator()));
}

// The work folder holds song.mid and list.tsv.
void oneFile(const fs::path& work) {
    const std::string sentence = "--coverage and --out name the same file; give two files";
    const std::string list = slurp(work / "list.tsv"), song = slurp(work / "song.mid");
    std::error_code ec;
    const auto refused = [&](const std::string& what, const fs::path& table, const fs::path& cov) {
        for (const bool overwrite : {false, true}) {
            const std::size_t before = filesIn(work);
            const Run r = batch(work, overwrite, table, cov);
            expect(r.code == 2 && r.error == "studio.usage.metrics_batch" && r.text.find(sentence) != std::string::npos,
                   what + (overwrite ? " with --overwrite" : "") + ": exit " + std::to_string(r.code) + ", want 2 and the sentence for one file: " + r.text);
            expect(filesIn(work) == before, what + ": no file came or went");
        }
    };
    // What the disk does with letter case, asked with a file and not with the check of the product.
    std::ofstream(work / "probe", std::ios::binary) << "x";
    const bool ignoresCase = fs::exists(work / "PROBE", ec);
    fs::remove(work / "probe", ec);
    std::printf("the disk %s letter case\n", ignoresCase ? "ignores" : "tells apart");
    if (ignoresCase) {
        refused("another letter case", "COV.tsv", "cov.tsv");
    } else {
        const Run r = batch(work, false, "COV.tsv", "cov.tsv");
        expect(r.code == 0 && fs::exists(work / "COV.tsv") && fs::exists(work / "cov.tsv"), "two files that differ in letter case are both written: " + r.text);
        expect(slurp(work / "cov.tsv").rfind("# mg.metrics_batch.coverage/1", 0) == 0 && slurp(work / "COV.tsv") != slurp(work / "cov.tsv"), "each holds its own text");
        fs::remove(work / "COV.tsv", ec);
        fs::remove(work / "cov.tsv", ec);
    }
    refused("./ before the name", "cov.tsv", fs::path(".") / "cov.tsv");
    refused("the same name", "cov.tsv", "cov.tsv");

    // One existing file with two names.
    std::ofstream(work / "table.tsv", std::ios::binary) << "an older table\n";
    fs::create_hard_link(work / "table.tsv", work / "linked.tsv", ec);
    expect(!ec, "a hard link can be made: " + ec.message());
    refused("a hard link", "table.tsv", "linked.tsv");
    if (ignoresCase) refused("another letter case of an existing file", "table.tsv", "Table.tsv");
    expect(slurp(work / "table.tsv") == "an older table\n", "the older table keeps its bytes");
    fs::remove(work / "linked.tsv", ec);
    fs::remove(work / "table.tsv", ec);

    // A folder reached by a link: the two files don't exist yet.
    fs::create_directories(work / "real");
    fs::create_directory_symlink(work / "real", work / "link", ec);
    if (ec) {
        std::printf("no folder link can be made here, that case is left out: %s\n", ec.message().c_str());
    } else {
        refused("a linked folder", fs::path("real") / "cov.tsv", fs::path("link") / "cov.tsv");
        fs::remove(work / "link", ec);
    }

    // The report over a file that the command reads (Invocation::keepInputs).
    fs::create_hard_link(work / "song.mid", work / "take.tsv", ec);
    std::vector<std::string> targets = {"list.tsv", "song.mid", "take.tsv"};
    if (ignoresCase) targets.push_back("LIST.tsv");
    for (const std::string& target : targets) {
        const Run r = batch(work, true, "table.tsv", target);
        expect(r.code == 2 && r.error == "studio.usage.output_is_input", "--coverage " + target + ": exit " + std::to_string(r.code) + ", want 2: " + r.text);
        expect(!fs::exists(work / "table.tsv"), "--coverage " + target + ": no table is written");
    }
    expect(slurp(work / "list.tsv") == list && slurp(work / "song.mid") == song, "the list and the song keep their bytes");
}

}  // namespace

MG_TEST_MAIN_ARGS(coverage_take_back_check, int argc, char** argv) {
    const bool oneFileMode = argc == 4 && std::string(argv[3]) == "one_file";
    if (argc != 3 && !oneFileMode) {
        std::printf("usage: coverage_take_back_check SONG.mid WORK [one_file]\n");
        return 2;
    }
    const fs::path work = mg::pathFromUtf8(argv[2]), table = work / "table.tsv", cov = work / "cov.tsv";
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    fs::copy_file(mg::pathFromUtf8(argv[1]), work / "song.mid", ec);
    std::ofstream(work / "list.tsv", std::ios::binary) << "song.mid\n";
    const std::size_t inputs = filesIn(work);
    expect(inputs == 2, "the song and the list are in the work folder");

    if (oneFileMode) {
        oneFile(work);
        if (g_failures == 0) std::printf("coverage_take_back_check: OK one_file\n");
        return g_failures ? 1 : 0;
    }

    for (const pl::SaveStep step : {pl::SaveStep::Write, pl::SaveStep::Replace}) {
        bool begun = false, reportThere = false;
        const FailingSave fault("table.tsv", step);
        pl::setBeforeSaveForTest("table.tsv", [&] {
            begun = true;
            reportThere = fs::exists(cov);
        });
        const Run r = batch(work, false);
        expect(begun && reportThere, "1: the report was written before the table's save: " + r.text);
        expect(r.code == 3 && r.error == "studio.io.output", "1: exit " + std::to_string(r.code) + ", want 3 and studio.io.output: " + r.text);
        expect(!fs::exists(cov) && !fs::exists(table), "1: neither file is left");
        expect(filesIn(work) == inputs, "1: no other file is left");
    }
    {
        bool begun = false;
        const FailingSave fault("cov.tsv", pl::SaveStep::Write);
        pl::setBeforeSaveForTest("table.tsv", [&] { begun = true; });
        const Run r = batch(work, false);
        expect(r.code == 3 && !begun, "2: exit " + std::to_string(r.code) + ", want 3 and no save of the table: " + r.text);
        expect(filesIn(work) == inputs, "2: no file is left");
        pl::setBeforeSaveForTest({}, nullptr);
    }
    const Run good = batch(work, false);
    expect(good.code == 0 && fs::exists(cov) && fs::exists(table), "without a fault both files are written: " + good.text);
    std::ofstream(table, std::ios::binary) << "an older table\n";
    std::ofstream(cov, std::ios::binary) << "an older report\n";
    {
        const FailingSave fault("table.tsv", pl::SaveStep::Replace);
        const Run r = batch(work, true);
        expect(r.code == 3, "3: exit " + std::to_string(r.code) + ", want 3: " + r.text);
        expect(slurp(table) == "an older table\n", "3: the older table keeps its bytes");
        const std::string report = slurp(cov);
        expect(report.find("# table_sha256 ") != std::string::npos, "3: the newer report stays: " + report.substr(0, 200));
        expect(report.find("# table_sha256 " + mg::sha256Hex("an older table\n")) == std::string::npos, "3: the report doesn't claim the older table");
    }
    if (g_failures) {
        std::printf("coverage_take_back_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("coverage_take_back_check: OK\n");
    return 0;
}
