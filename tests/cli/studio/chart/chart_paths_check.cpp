// MG-3572 FR-012, MG-3574 FR-010 and FR-011: the paths of `studio chart parity`, `chart manifest` and `chart corpus`, through
// the command itself. A path that names the sealed folder is refused with exit 7 before anything is read: as an argument, as
// --out or --status, and as a file a manifest lists. An existing --out stays as it is without --overwrite.
// The sealed name is put together here and never spelled; nothing with that name is created, and the refusal compares the text of
// the path. Every other file is made in the work folder (argument 1). Qt-free, in process, offline.
// Prints "chart_paths_check: OK" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace st = mg::studio;
namespace fs = std::filesystem;
using mg::Json;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("chart_paths_check: FAIL %s\n", what.c_str());
}

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
void put(const fs::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary);
    f << text;
}

struct Run {
    int code = -1;
    std::string error, text;
};
Run studio(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    st::Host host;
    host.program = "chart_paths_check";
    std::ostringstream out, err;
    std::istringstream in;
    Run r;
    r.code = st::run(args, host, out, err, in, st::builtinRegistry());
    r.text = out.str() + err.str();
    auto j = Json::parse(out.str());
    if (j.ok()) r.error = j.value()["error"]["code"].asString();
    return r;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_paths_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("chart_paths_check: FAIL no work folder\n");
        return 1;
    }
    const fs::path work = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "delivered");
    fs::create_directories(work / "replies");
    const auto at = [&](const std::string& name) { return mg::pathToUtf8(work / mg::pathFromUtf8(name)); };
    const std::string sealed = at(std::string("made-up/out/") + "r6-" + "hold" + "out/song.txt");  // does not exist

    const std::string head = "id\tdialect\traw_reply\teffective_source\tdelivered_midi\n";
    const auto row = [&](const std::string& reply, const std::string& source, const std::string& midi) {
        return head + "funk-001\tfunk\t" + reply + "\t" + source + "\t" + midi + "\n";
    };
    const std::string gone = at("not-there.txt");
    put(work / "plain.tsv", row(gone, gone, gone));
    put(work / "reply.tsv", row(sealed, gone, gone));
    put(work / "source.tsv", row(gone, sealed, gone));
    put(work / "midi.tsv", row(gone, gone, sealed));

    const std::string out = at("table.tsv");
    const auto refused = [&](const std::string& what, std::vector<std::string> args) {
        const Run r = studio(std::move(args));
        expect(r.code == 7 && r.error == "studio.refused.chart.holdout_path", what + ": exit " + std::to_string(r.code) + " " + r.error);
        expect(!fs::exists(work / "table.tsv"), what + ": a table was written");
    };
    // The argument itself and --out: refused although the file is not there (an unreadable manifest would be exit 3).
    refused("parity, manifest", {"chart", "parity", sealed, "--out", out});
    refused("parity, --out", {"chart", "parity", at("plain.tsv"), "--out", sealed});
    refused("corpus, manifest", {"chart", "corpus", sealed, "--out", out});
    refused("corpus, second manifest", {"chart", "corpus", at("plain.tsv"), sealed, "--out", out});
    refused("corpus, --out", {"chart", "corpus", at("plain.tsv"), "--out", sealed});
    refused("manifest, delivered folder", {"chart", "manifest", "funk", sealed, at("replies"), "--out", out});
    refused("manifest, replies folder", {"chart", "manifest", "funk", at("delivered"), sealed, "--out", out});
    refused("manifest, --out", {"chart", "manifest", "funk", at("delivered"), at("replies"), "--out", sealed});
    refused("manifest, --status", {"chart", "manifest", "funk", at("delivered"), at("replies"), "--out", out, "--status", sealed});
    // A file that a manifest lists, in each of the three columns.
    for (const char* column : {"reply", "source", "midi"})
        for (const char* command : {"parity", "corpus"})
            refused(std::string(command) + ", listed " + column, {"chart", command, at(std::string(column) + ".tsv"), "--out", out});

    // Control: the same manifest without the sealed name runs and names the missing file; an unreadable manifest is exit 3.
    Run r = studio({"chart", "parity", at("plain.tsv"), "--out", out});
    expect(r.code == 0 && slurp(work / "table.tsv").find("missing_file:") != std::string::npos, "parity control: exit " + std::to_string(r.code) + " " + r.text);
    expect(studio({"chart", "parity", gone, "--out", at("other.tsv")}).code == 3, "an unreadable manifest is exit 3");

    // An existing --out keeps its bytes without --overwrite, for all three commands; with it the table is replaced.
    const std::string mine = "a file of the person\n";
    put(work / "table.tsv", mine);
    const std::vector<std::vector<std::string>> writers = {{"chart", "parity", at("plain.tsv"), "--out", out},
                                                           {"chart", "corpus", at("plain.tsv"), "--out", out},
                                                           {"chart", "manifest", "funk", at("delivered"), at("replies"), "--out", out}};
    for (const auto& w : writers) {
        r = studio(w);
        expect(r.code != 0 && r.error == "studio.output.exists", w[1] + " over an existing file: exit " + std::to_string(r.code) + " " + r.error);
        expect(slurp(work / "table.tsv") == mine, w[1] + " changed the existing file");
    }
    auto over = writers[0];
    over.push_back("--overwrite");
    r = studio(over);
    expect(r.code == 0 && slurp(work / "table.tsv") != mine, "--overwrite replaces it: exit " + std::to_string(r.code) + " " + r.error);

    if (g_failures) {
        std::printf("chart_paths_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("chart_paths_check: OK\n");
    return 0;
}
